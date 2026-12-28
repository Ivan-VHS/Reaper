"""Call-graph effect inference and capability policy for Reaper Core v2."""

from __future__ import annotations

from dataclasses import dataclass
from typing import Iterable

from ..parser import Node


EFFECTS = frozenset({
    "io", "mmio", "irq", "dma", "clock", "process", "network",
    "unsafe", "alloc", "panic",
})

BUILTIN_EFFECTS: dict[str, frozenset[str]] = {
    "say": frozenset({"io"}),
    "ask": frozenset({"io"}),
    "file_open": frozenset({"io"}),
    "file_read": frozenset({"io"}),
    "file_write": frozenset({"io"}),
    "file_close": frozenset({"io"}),
    "with_file": frozenset({"io"}),
    "read_json": frozenset({"io"}),
    "write_json": frozenset({"io"}),
    "app_run": frozenset({"process"}),
    "ffi_open": frozenset({"unsafe"}),
    "ffi_bind": frozenset({"unsafe"}),
    "ffi_close": frozenset({"unsafe"}),
    "pytyliki_open": frozenset({"unsafe"}),
    "heap_collect": frozenset({"alloc"}),
    "region_begin": frozenset({"alloc"}),
    "region_end": frozenset({"alloc"}),
    "range": frozenset({"alloc"}),
    "push": frozenset({"alloc"}),
    "map": frozenset({"alloc"}),
    "keep": frozenset({"alloc"}),
    "filter": frozenset({"alloc"}),
    "partition": frozenset({"alloc"}),
    "distribute": frozenset({"alloc"}),
    "proportional_split": frozenset({"alloc"}),
    "chunk": frozenset({"alloc"}),
    "take": frozenset({"alloc"}),
    "drop": frozenset({"alloc"}),
    "flatten": frozenset({"alloc"}),
    "reverse": frozenset({"alloc"}),
    "unique": frozenset({"alloc"}),
    "sorted": frozenset({"alloc"}),
    "sort_by": frozenset({"alloc"}),
    "split": frozenset({"alloc"}),
    "join": frozenset({"alloc"}),
    "replace": frozenset({"alloc"}),
    "trim": frozenset({"alloc"}),
    "lower": frozenset({"alloc"}),
    "upper": frozenset({"alloc"}),
    "maza_status": frozenset({"network"}),
    "maza_links": frozenset({"network"}),
    "maza_refresh": frozenset({"network"}),
    "maza_detach": frozenset({"network"}),
    "neko.pack": frozenset({"io"}),
    "neko.verify": frozenset({"io"}),
    "neko.inspect": frozenset({"io"}),
    "neko.unpack": frozenset({"io"}),
}


@dataclass(frozen=True, slots=True)
class EffectDiagnostic:
    code: str
    message: str
    line: int
    column: int
    severity: str = "error"

    def as_dict(self) -> dict[str, object]:
        return {
            "code": self.code,
            "message": self.message,
            "line": self.line,
            "column": self.column,
            "severity": self.severity,
        }


@dataclass(frozen=True, slots=True)
class EffectReport:
    module_effects: frozenset[str]
    function_effects: dict[str, frozenset[str]]
    call_graph: dict[str, tuple[str, ...]]
    diagnostics: tuple[EffectDiagnostic, ...]
    node_effects: dict[int, frozenset[str]]

    @property
    def ok(self) -> bool:
        return not any(item.severity == "error" for item in self.diagnostics)

    def as_dict(self) -> dict[str, object]:
        return {
            "module": sorted(self.module_effects),
            "functions": {
                name: sorted(effects)
                for name, effects in sorted(self.function_effects.items())
            },
            "call_graph": {
                name: list(callees)
                for name, callees in sorted(self.call_graph.items())
            },
            "diagnostics": [item.as_dict() for item in self.diagnostics],
        }


def analyze_effects(
    tree: Node,
    allowed_effects: Iterable[str] | None = None,
) -> EffectReport:
    """Infer direct and transitive effects without executing host operations."""
    functions = {
        statement.value[0]: statement
        for statement in (tree.children or [])
        if statement.kind == "function" and isinstance(statement.value, tuple)
    }
    direct: dict[str, set[str]] = {name: set() for name in functions}
    calls: dict[str, set[str]] = {name: set() for name in functions}
    module_direct: set[str] = set()
    module_calls: set[str] = set()
    diagnostics: list[EffectDiagnostic] = []

    def add_effect(owner: str | None, effect: str) -> None:
        (module_direct if owner is None else direct[owner]).add(effect)

    def add_call(owner: str | None, callee: str) -> None:
        (module_calls if owner is None else calls[owner]).add(callee)

    def invoked_name(node: Node) -> str | None:
        def callable_name(target: Node) -> str | None:
            if target.kind == "name":
                return target.value
            if target.kind == "member":
                children = target.children or []
                if children and children[0].kind == "name":
                    return f"{children[0].value}.{target.value}"
            return None

        if node.kind == "call":
            children = node.children or []
            return callable_name(children[0]) if children else None
        if node.kind == "binary" and node.value == "::":
            children = node.children or []
            if len(children) < 2:
                return None
            target = children[1]
            if target.kind in {"name", "member"}:
                return callable_name(target)
            if target.kind == "call":
                target_children = target.children or []
                return callable_name(target_children[0]) if target_children else None
        return None

    def scan(node: Node, owner: str | None) -> None:
        if node.kind == "function":
            return
        if node.kind == "emit":
            add_effect(owner, "io")
        elif node.kind == "throw":
            add_effect(owner, "panic")
        elif node.kind == "list":
            add_effect(owner, "alloc")
        elif node.kind == "binary" and node.value == "++":
            add_effect(owner, "alloc")
        callee = invoked_name(node)
        if callee in BUILTIN_EFFECTS:
            for effect in BUILTIN_EFFECTS[callee]:
                add_effect(owner, effect)
        elif callee in functions:
            add_call(owner, callee)
        for child in node.children or []:
            scan(child, owner)

    for name, declaration in functions.items():
        for child in declaration.children or []:
            scan(child, name)
    for statement in tree.children or []:
        if statement.kind != "function":
            scan(statement, None)

    inferred = {name: set(effects) for name, effects in direct.items()}
    changed = True
    rounds = 0
    while changed and rounds <= len(functions) + 1:
        changed = False
        rounds += 1
        for name in sorted(functions):
            combined = set(direct[name])
            for callee in calls[name]:
                combined.update(inferred.get(callee, ()))
            if combined != inferred[name]:
                inferred[name] = combined
                changed = True

    def report(node: Node, code: str, message: str) -> None:
        token = node.token
        diagnostics.append(EffectDiagnostic(
            code, message,
            int(getattr(token, "line", 1)),
            int(getattr(token, "column", 1)),
        ))

    for name, declaration in functions.items():
        declared = (declaration.metadata or {}).get("effects")
        if declared is None:
            continue
        declared_set = set(declared)
        for unknown in sorted(declared_set - EFFECTS):
            report(declaration, "RPR-EFF0001", f"unknown effect '{unknown}'")
        for missing in sorted(inferred[name] - declared_set):
            report(
                declaration,
                "RPR-EFF0003",
                f"function '{name}' performs undeclared effect '{missing}'",
            )

    module_effects = set(module_direct)
    for callee in module_calls:
        module_effects.update(inferred.get(callee, ()))

    if allowed_effects is not None:
        allowed = set(allowed_effects)
        for unknown in sorted(allowed - EFFECTS):
            diagnostics.append(EffectDiagnostic(
                "RPR-EFF0001", f"unknown allowed effect '{unknown}'", 1, 1
            ))
        for denied in sorted(module_effects - allowed):
            diagnostics.append(EffectDiagnostic(
                "RPR-EFF0004",
                f"module requires effect '{denied}' which is not granted by the environment",
                1, 1,
            ))

    node_effects: dict[int, frozenset[str]] = {}

    def annotate(node: Node) -> set[str]:
        if node.kind == "function":
            name = node.value[0]
            result = set(inferred.get(name, ()))
            for child in node.children or []:
                result.update(annotate(child))
        else:
            result: set[str] = set()
            if node.kind == "emit":
                result.add("io")
            elif node.kind == "throw":
                result.add("panic")
            elif node.kind == "list":
                result.add("alloc")
            elif node.kind == "binary" and node.value == "++":
                result.add("alloc")
            elif node.kind == "call":
                children = node.children or []
                if children and children[0].kind == "name":
                    callee = children[0].value
                    result.update(BUILTIN_EFFECTS.get(callee, ()))
                    result.update(inferred.get(callee, ()))
            elif node.kind == "binary" and node.value == "::":
                children = node.children or []
                if len(children) > 1:
                    target = children[1]
                    callee = target.value if target.kind == "name" else None
                    if target.kind == "call":
                        target_children = target.children or []
                        if target_children and target_children[0].kind == "name":
                            callee = target_children[0].value
                    if callee is not None:
                        result.update(BUILTIN_EFFECTS.get(callee, ()))
                        result.update(inferred.get(callee, ()))
            for child in node.children or []:
                result.update(annotate(child))
        node_effects[id(node)] = frozenset(result)
        return result

    annotate(tree)
    node_effects[id(tree)] = frozenset(module_effects)
    return EffectReport(
        frozenset(module_effects),
        {name: frozenset(values) for name, values in inferred.items()},
        {name: tuple(sorted(values)) for name, values in calls.items()},
        tuple(diagnostics),
        node_effects,
    )
