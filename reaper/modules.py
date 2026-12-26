"""Deterministic multi-syntax module loading, export isolation, and dependency graphs."""
from __future__ import annotations

from pathlib import Path
from pathlib import PurePosixPath
from typing import Any

from .errors import ReaperRuntimeError
from .parser import Node, parse
from .syntax_profiles import supported_source_extensions
from .source import SourceMap


class ModuleError(ReaperRuntimeError):
    """A module could not be resolved, parsed, or loaded."""


class ModuleCycleError(ModuleError):
    """An import would create a dependency cycle."""


class ModuleLoader:
    def __init__(self, interpreter: Any, max_depth: int = 64, max_source_bytes: int = 2_000_000) -> None:
        self.interpreter = interpreter
        self.max_depth = max_depth
        self.max_source_bytes = max_source_bytes
        self.cache: dict[str, dict[str, Any]] = {}
        self.graph: dict[str, set[str]] = {}
        self.loading: list[str] = []

    @staticmethod
    def _canonical(path: Path) -> str:
        return str(path.resolve())

    def begin_root(self, filename: str) -> str | None:
        if filename.startswith("<") and filename.endswith(">"):
            return None
        root = self._canonical(Path(filename))
        self.graph.setdefault(root, set())
        if root not in self.loading:
            self.loading.append(root)
        return root

    def end_root(self, root: str | None) -> None:
        if root and self.loading and self.loading[-1] == root:
            self.loading.pop()

    def resolve(self, specifier: str, importer: str) -> Path:
        if not isinstance(specifier, str) or not specifier.strip():
            raise ModuleError("import path must be non-empty text")
        logical_path = PurePosixPath(specifier.replace("\\", "/"))
        if logical_path.parts and logical_path.parts[0] == "stdlib":
            # The stdlib namespace is reserved. Resolve it only from the
            # installed Reaper package so a project-local file cannot shadow
            # a trusted standard module.
            if logical_path.is_absolute() or ".." in logical_path.parts or len(logical_path.parts) < 2:
                raise ModuleError(f"invalid packaged standard-library path: {specifier!r}")
            package_root = (Path(__file__).resolve().parent / "stdlib").resolve()
            candidate = package_root.joinpath(*logical_path.parts[1:])
            try:
                packaged_target = candidate.resolve(strict=True)
            except OSError as error:
                raise ModuleError(f"standard-library module not found: {specifier}") from error
            if not packaged_target.is_relative_to(package_root) or not packaged_target.is_file():
                raise ModuleError(f"standard-library path escapes the package: {specifier}")
            target = packaged_target
        else:
            base = Path(importer).resolve().parent if not importer.startswith("<") else Path.cwd()
            target = (base / specifier).resolve()
        if target.suffix.casefold() not in supported_source_extensions():
            supported = ", ".join(sorted(supported_source_extensions()))
            raise ModuleError(f"unsupported Reaper module extension for {target}; expected one of: {supported}")
        return target

    def load(self, specifier: str, importer: str, *, reload: bool = False) -> dict[str, Any]:
        target = self.resolve(specifier, importer)
        target_name = self._canonical(target)
        importer_name = self._canonical(Path(importer)) if not importer.startswith("<") else importer
        self.graph.setdefault(importer_name, set()).add(target_name)
        if target_name in self.loading:
            start = self.loading.index(target_name)
            chain = self.loading[start:] + [target_name]
            raise ModuleCycleError("cyclic Reaper module import: " + " -> ".join(chain))
        if not reload and target_name in self.cache:
            return dict(self.cache[target_name])
        if len(self.loading) >= self.max_depth:
            raise ModuleError(f"module import depth limit ({self.max_depth}) exceeded")
        try:
            source_bytes = target.read_bytes()
        except OSError as error:
            raise ModuleError(f"cannot read module {target}: {error}") from error
        if len(source_bytes) > self.max_source_bytes:
            raise ModuleError(f"module source limit ({self.max_source_bytes} bytes) exceeded: {target}")
        try:
            source = source_bytes.decode("utf-8")
        except UnicodeError as error:
            raise ModuleError(f"module is not valid UTF-8: {target}") from error

        self.loading.append(target_name)
        previous_filename = self.interpreter.filename
        module_env = self.interpreter.globals.__class__(self.interpreter.globals)
        try:
            self.interpreter.filename = target_name
            tree = parse(source, target_name)
            source_buffer = getattr(tree, "source_buffer", None)
            if source_buffer is not None:
                if self.interpreter.source_map is None:
                    self.interpreter.source_map = SourceMap.from_buffers([source_buffer])
                else:
                    self.interpreter.source_map.add(source_buffer)
            self.interpreter._execute_block(tree, module_env, create_scope=False)
            missing = sorted(name for name in module_env.exports if name not in module_env.values)
            if missing:
                raise ModuleError(f"{target}: exported name(s) were not defined: {', '.join(missing)}")
            exports = {name: module_env.values[name].value for name in sorted(module_env.exports)}
            self.cache[target_name] = exports
            return dict(exports)
        finally:
            self.interpreter.filename = previous_filename
            if self.loading and self.loading[-1] == target_name:
                self.loading.pop()

    def graph_dict(self) -> dict[str, list[str]]:
        return {source: sorted(targets) for source, targets in sorted(self.graph.items())}

    def scan(self, entry: str, syntax: str | None = None) -> dict[str, list[str]]:
        """Parse imports recursively without executing any source."""
        self.graph.clear()
        self.loading.clear()
        root_path = Path(entry).resolve()
        root = self._canonical(root_path)
        self.graph[root] = set()
        visiting: list[str] = []

        def walk(path: Path) -> None:
            name = self._canonical(path)
            if name in visiting:
                cycle = visiting[visiting.index(name):] + [name]
                raise ModuleCycleError("cyclic Reaper module import: " + " -> ".join(cycle))
            if name in self.graph and name != root and self.graph[name] == set():
                # A parsed leaf is already complete.
                pass
            if name in visiting:
                return
            if len(visiting) >= self.max_depth:
                raise ModuleError(f"module import depth limit ({self.max_depth}) exceeded")
            try:
                raw = path.read_bytes()
            except OSError as error:
                raise ModuleError(f"cannot read module {path}: {error}") from error
            if len(raw) > self.max_source_bytes:
                raise ModuleError(f"module source limit ({self.max_source_bytes} bytes) exceeded: {path}")
            source = raw.decode("utf-8")
            tree = parse(source, name, syntax=syntax if name == root else None)
            imports: list[str] = []

            def visit(node: Node) -> None:
                if node.kind in {"import", "maza"}:
                    imports.append(node.value[0])
                for child in node.children or []:
                    visit(child)

            visit(tree)
            visiting.append(name)
            self.graph.setdefault(name, set())
            try:
                for specifier in imports:
                    target = self.resolve(specifier, name)
                    target_name = self._canonical(target)
                    self.graph[name].add(target_name)
                    if target_name in visiting:
                        cycle = visiting[visiting.index(target_name):] + [target_name]
                        raise ModuleCycleError("cyclic .rpr import: " + " -> ".join(cycle))
                    if target_name not in self.graph:
                        walk(target)
            finally:
                visiting.pop()

        walk(root_path)
        return self.graph_dict()


    def scan_contracts(self, entry: str, syntax: str | None = None) -> dict[str, Any]:
        """Build a non-executing import/export/effect closure for a source graph.

        Every module is parsed independently; declared/inferred effects are
        aggregated conservatively across all functions in the imported module,
        not only the functions currently referenced by the entry module.
        This is an admission summary, not an authority grant.
        """
        graph = self.scan(entry, syntax)
        modules: dict[str, dict[str, Any]] = {}
        from .typecheck import TypeChecker

        for filename in sorted(graph):
            path = Path(filename)
            try:
                raw = path.read_bytes()
            except OSError as error:
                raise ModuleError(f"cannot read module contract {path}: {error}") from error
            if len(raw) > self.max_source_bytes:
                raise ModuleError(
                    f"module source limit ({self.max_source_bytes} bytes) exceeded: {path}"
                )
            try:
                source = raw.decode("utf-8")
            except UnicodeError as error:
                raise ModuleError(f"module is not valid UTF-8: {path}") from error
            tree = parse(source, filename, syntax=syntax if filename == self._canonical(Path(entry)) else None)
            checked = TypeChecker(filename).check(tree)
            summaries = {item.name: item for item in checked.function_effects}
            exports: list[dict[str, Any]] = []

            for statement in tree.children or []:
                if statement.kind != "export":
                    continue
                nested = (statement.children or [None])[0]
                if nested is None:
                    if isinstance(statement.value, str):
                        exports.append({"name": statement.value, "kind": "name"})
                    continue
                if nested.kind == "function":
                    name, parameters = nested.value
                    metadata = nested.metadata or {}
                    summary = summaries.get(name)
                    exports.append({
                        "name": name,
                        "kind": "function",
                        "parameters": list(parameters),
                        "parameter_types": list(metadata.get("parameter_types", ())),
                        "return_type": metadata.get("return_type"),
                        "declared_effects": (
                            list(summary.declared_effects)
                            if summary and summary.declared_effects is not None else None
                        ),
                        "inferred_effects": (
                            list(summary.inferred_effects) if summary else []
                        ),
                    })
                elif nested.kind == "declare":
                    exports.append({"name": nested.value[0], "kind": "value"})

            local_effects = sorted({
                effect
                for summary in checked.function_effects
                for effect in summary.inferred_effects
            })
            modules[filename] = {
                "source_sha256": hashlib.sha256(raw).hexdigest(),
                "imports": graph.get(filename, []),
                "exports": sorted(exports, key=lambda item: (item["name"], item["kind"])),
                "local_effects": local_effects,
                "diagnostics": [
                    item.as_dict() for item in checked.diagnostics
                ],
                "ok": checked.ok,
            }

        memo: dict[str, frozenset[str]] = {}

        def closure(filename: str) -> frozenset[str]:
            cached = memo.get(filename)
            if cached is not None:
                return cached
            module = modules.get(filename)
            if module is None:
                raise ModuleError(f"import graph references an unanalysed module: {filename}")
            effects = set(module["local_effects"])
            for imported in module["imports"]:
                effects.update(closure(imported))
            result = frozenset(effects)
            memo[filename] = result
            return result

        root = self._canonical(Path(entry))
        effect_closure = sorted(closure(root))
        canonical_graph = json.dumps(
            {
                "schema": "reaper.module-effect-graph.v1",
                "entry": root,
                "modules": modules,
                "effect_closure": effect_closure,
            },
            ensure_ascii=False,
            sort_keys=True,
            separators=(",", ":"),
        ).encode("utf-8")
        return {
            "schema": "reaper.module-effect-graph.v1",
            "entry": root,
            "modules": modules,
            "effect_closure": effect_closure,
            "graph_sha256": hashlib.sha256(canonical_graph).hexdigest(),
        }
