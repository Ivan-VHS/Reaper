"""Conservative ownership analysis for Reaper's currently executable resource API subset."""
from __future__ import annotations

from dataclasses import dataclass
from typing import Literal

from .parser import Node
from .source_profile import SourceSpan, span_for_node

State = Literal["live", "moved", "released", "unknown"]
PRODUCERS = {
    "file_open": "File",
    "ffi_open": "Library",
    "pytyliki_open": "Bridge",
    "region_begin": "Region",
}
BORROW_BUILTINS = {"file_read", "file_write", "ffi_bind"}
CONSUME_BUILTINS = {
    "file_close": "File",
    "ffi_close": "Library",
    "region_end": "Region",
}


@dataclass(frozen=True, slots=True)
class OwnershipDiagnostic:
    code: str
    message: str
    span: SourceSpan
    severity: str = "error"
    details: dict[str, object] | None = None


@dataclass(frozen=True, slots=True)
class OwnerFact:
    kind: str
    state: State


class OwnershipChecker:
    """Analyze linear transitions of known resources without inventing new syntax.

    Supported source forms include make/vary declarations from file_open,
    ffi_open, pytyliki_open or region_begin; file_read/file_write/ffi_bind
    are non-consuming uses; file_close/ffi_close/region_end consume owners.
    """

    def __init__(self, filename: str = "<memory>") -> None:
        self.filename = filename
        self.diagnostics: list[OwnershipDiagnostic] = []

    def check(self, tree: Node) -> tuple[OwnershipDiagnostic, ...]:
        self.diagnostics.clear()
        self._block(tree, {}, report_leaks=True)
        return tuple(self.diagnostics)

    def _block(
        self,
        block: Node,
        incoming: dict[str, OwnerFact],
        *,
        report_leaks: bool = False,
    ) -> dict[str, OwnerFact]:
        state = dict(incoming)
        local_owners: set[str] = set()
        for statement in block.children or []:
            kind = statement.kind
            children = statement.children or []
            if kind == "function":
                if children:
                    self._block(children[0], {}, report_leaks=True)
                continue
            if kind in {"declare", "register"} and children:
                name = statement.value[0] if kind == "declare" else statement.value
                producer = self._producer(children[0])
                if producer is not None:
                    old = state.get(name)
                    if old is not None and old.state == "live":
                        self._report(statement, "RPR-O0005",
                                     f"'{name}' is overwritten while it still owns a {old.kind}")
                    state[name] = OwnerFact(producer, "live")
                    local_owners.add(name)
                elif children[0].kind == "name" and children[0].value in state:
                    source = children[0].value
                    fact = state[source]
                    if fact.state == "live":
                        self._report(statement, "RPR-O0002",
                                     f"resource owner '{source}' cannot be copied into '{name}'; move it instead")
                        state[name] = OwnerFact(fact.kind, "unknown")
                else:
                    self._expression(children[0], state)
                continue
            if kind == "change" and children:
                target, source_node = statement.value, children[0]
                if source_node.kind == "name" and source_node.value in state:
                    source = source_node.value
                    fact = state[source]
                    if fact.state != "live":
                        self._use_error(statement, source, fact)
                    else:
                        target_fact = state.get(target)
                        if target_fact is not None and target_fact.state == "live" and target != source:
                            self._report(statement, "RPR-O0005",
                                         f"'{target}' must be released before receiving moved owner '{source}'")
                        state[source] = OwnerFact(fact.kind, "moved")
                        state[target] = OwnerFact(fact.kind, "live")
                        local_owners.add(target)
                else:
                    self._expression(source_node, state)
                continue
            if kind == "when" and len(children) >= 2:
                self._expression(children[0], state)
                before = dict(state)
                then_state = self._block(children[1], before)
                else_state = self._block(children[2], before) if len(children) >= 3 else before
                state = self._merge(statement, before, then_state, else_state)
                continue
            if kind in {"while", "each"} and len(children) >= 2:
                self._expression(children[0], state)
                before = dict(state)
                body_state = self._block(children[1], before)
                if body_state != before:
                    self._report(statement, "RPR-O0008",
                                 "loop changes resource ownership across iterations; move or release it outside the loop")
                    state = self._merge(statement, before, body_state, before)
                continue
            if kind == "yield" and children:
                value = children[0]
                if value.kind == "name" and value.value in state:
                    fact = state[value.value]
                    if fact.state != "live":
                        self._use_error(statement, value.value, fact)
                    else:
                        state[value.value] = OwnerFact(fact.kind, "moved")
                else:
                    self._expression(value, state)
                continue
            if kind in {"emit", "expression"} and children:
                self._expression(children[0], state)
                continue
            if kind == "export" and children:
                exported = children[0]
                if exported.kind == "function" and exported.children:
                    self._block(exported.children[0], {}, report_leaks=True)
                elif exported.kind in {"declare", "register"}:
                    state = self._block(
                        Node("block", statement.token, children=[exported]),
                        state,
                    )
                else:
                    self._expression(exported, state)
                continue
            if kind == "block":
                nested = self._block(statement, state)
                state = self._merge(statement, state, nested, state)
                continue
            for child in children:
                self._expression(child, state)

        if report_leaks:
            for name in sorted(local_owners):
                fact = state.get(name)
                if fact is not None and fact.state == "live":
                    self._report(
                        block, "RPR-O0001",
                        f"owned {fact.kind} resource '{name}' leaves its scope without an explicit release or transfer",
                        severity="warning",
                        details={"resource": name, "resource_kind": fact.kind},
                    )
        return state

    def _merge(self, node, before, left, right):
        merged = dict(before)
        for name in sorted(set(left) | set(right)):
            lfact, rfact = left.get(name), right.get(name)
            if lfact == rfact:
                if lfact is not None:
                    merged[name] = lfact
                continue
            base = before.get(name)
            if lfact != base or rfact != base:
                reference = lfact or rfact or base
                kind = reference.kind if reference is not None else "resource"
                self._report(node, "RPR-O0007",
                             f"ownership of '{name}' differs across control-flow paths; release or transfer it consistently")
                merged[name] = OwnerFact(kind, "unknown")
        return merged

    def _producer(self, node: Node) -> str | None:
        children = node.children or []
        if node.kind == "call" and children and children[0].kind == "name":
            return PRODUCERS.get(children[0].value)
        return None

    def _expression(self, node: Node, state: dict[str, OwnerFact]) -> None:
        children = node.children or []
        if node.kind != "call":
            for child in children:
                self._expression(child, state)
            return
        if not children:
            return
        callee = children[0]
        args = children[1:]
        name = callee.value if callee.kind == "name" else None
        if name in CONSUME_BUILTINS:
            if not args or args[0].kind != "name":
                self._report(node, "RPR-O0006",
                             f"{name} requires a directly tracked owner in the supported static resource subset")
            else:
                owner = args[0].value
                fact = state.get(owner)
                expected = CONSUME_BUILTINS[name]
                if fact is None:
                    self._report(node, "RPR-O0006",
                                 f"{name} cannot prove that '{owner}' is an owned {expected} handle")
                elif fact.kind != expected:
                    self._report(node, "RPR-O0003",
                                 f"{name} expects {expected}, but '{owner}' owns {fact.kind}")
                elif fact.state != "live":
                    self._use_error(node, owner, fact)
                else:
                    state[owner] = OwnerFact(fact.kind, "released")
            for arg in args[1:]:
                self._expression(arg, state)
            return
        if name in BORROW_BUILTINS:
            if args and args[0].kind == "name":
                owner = args[0].value
                fact = state.get(owner)
                if fact is not None and fact.state != "live":
                    self._use_error(node, owner, fact)
            elif args:
                self._expression(args[0], state)
            for arg in args[1:]:
                self._expression(arg, state)
            return
        for argument in args:
            if argument.kind == "name" and argument.value in state:
                fact = state[argument.value]
                if fact.state == "live":
                    self._report(
                        node, "RPR-O0006",
                        f"resource owner '{argument.value}' escapes through unverified call '{name or '<dynamic>'}'",
                    )
            else:
                self._expression(argument, state)

    def _use_error(self, node, name: str, fact: OwnerFact) -> None:
        if fact.state == "moved":
            message = f"resource owner '{name}' is used after move"
        elif fact.state == "released":
            message = f"resource owner '{name}' is used after release"
        else:
            message = f"resource owner '{name}' has an ambiguous ownership state"
        self._report(node, "RPR-O0004", message)

    def _report(self, node, code, message, *, severity="error", details=None) -> None:
        self.diagnostics.append(OwnershipDiagnostic(
            code, message, span_for_node(node, self.filename), severity, details
        ))


def check_ownership(tree: Node, filename: str = "<memory>") -> tuple[OwnershipDiagnostic, ...]:
    return OwnershipChecker(filename).check(tree)
