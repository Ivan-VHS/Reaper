"""Semantic multi-level extensions and neurofunction bundle synthesis for Reaper.

The extension marker selects a build role; source remains ordinary Reaper syntax.
Neural stages are declared with comments such as:

    # @neuro function=normalize stage=1 input=Number output=Number

Cascade links and compute merge policy use:

    # @link normalize -> stabilize
    # @merge sum

Each named stage must be an exported, single-argument ``craft`` function. The
builder emits a regular Reaper module that imports those modules under isolated
aliases and calls their exports in a deterministic order.
"""
from __future__ import annotations

import hashlib
import json
import os
import re
import shlex
import tempfile
from dataclasses import asdict, dataclass, field
from pathlib import Path
from typing import Any, Iterable

from .ir import lower, verify
from .parser import Node, parse
from .runtime import Interpreter
from .neko import (
    NekoError as _NekoError,
    compose_extension_codes as _neko_compose_extension_codes,
    extract_rpr_code as _neko_extract_rpr_code,
    normalize_pair as _neko_normalize_pair,
)

DEFAULT_NEURO_THRESHOLD = 0.60
MAX_MODULE_BYTES = 2_000_000
KNOWN_PARTS = frozenset({"ne", "ka", "cp"})
ACTIVATION_NAMES = frozenset({"relu", "tanh", "sigmoid", "gelu", "softmax", "leaky_relu"})
NEURO_SYMBOLS = frozenset({
    "neuro", "neurofunction", "axon", "synapse", "weight", "weights",
    "bias", "activation", "threshold", "feedback", "neuron", "tensor",
    "вес", "веса", "активация", "нейро", "нейрон", "синапс", "порог",
})


class ExtensionError(ValueError):
    """An extension name, module contract, or composition graph is invalid."""


@dataclass(frozen=True, slots=True)
class ParsedExtensionName:
    path: Path
    base_name: str
    is_rpr: bool
    parts: tuple[str, ...] = ()
    composite: str | None = None

    @property
    def has_neuro(self) -> bool:
        return "ne" in self.parts

    @property
    def has_cascade(self) -> bool:
        return "ka" in self.parts

    @property
    def has_compose(self) -> bool:
        return "cp" in self.parts


@dataclass(frozen=True, slots=True)
class NeuroDeclaration:
    name: str
    module_path: str
    function_name: str
    stage: int
    input_type: str = "Any"
    output_type: str = "Any"
    metadata: tuple[tuple[str, str], ...] = ()
    neuro_score: float = 0.0


@dataclass(frozen=True, slots=True)
class ExtensionDiagnostic:
    code: str
    severity: str
    message: str
    path: str | None = None


@dataclass(frozen=True, slots=True)
class BundleArtifact:
    target_path: str
    extension: str
    mode: str
    entry_function: str
    source_files: tuple[str, ...]
    stages: tuple[NeuroDeclaration, ...]
    links: tuple[tuple[str, str], ...]
    merge_policy: str
    diagnostics: tuple[ExtensionDiagnostic, ...]
    generated_source: str
    source_digest: str

    def report(self) -> dict[str, Any]:
        return {
            "target": self.target_path,
            "extension": "." + self.extension,
            "mode": self.mode,
            "entry_function": self.entry_function,
            "source_files": list(self.source_files),
            "neuro_units": [asdict(item) for item in self.stages],
            "links": [list(item) for item in self.links],
            "merge_policy": self.merge_policy,
            "diagnostics": [asdict(item) for item in self.diagnostics],
            "source_digest": self.source_digest,
        }


@dataclass(slots=True)
class _ParsedModule:
    path: Path
    name: ParsedExtensionName
    source: str
    tree: Node
    exported_functions: dict[str, Node]
    directives: list[tuple[str, str]]
    score: float
    diagnostics: list[ExtensionDiagnostic] = field(default_factory=list)


def parse_extension_filename(path: str | Path) -> ParsedExtensionName:
    """Parse semantic Reaper role tags through the shared NEKO code parser."""
    source_path = Path(path)
    if source_path.suffix.casefold() != ".rpr":
        return ParsedExtensionName(source_path, source_path.stem, False)

    stem = source_path.stem
    composite = _neko_extract_rpr_code(source_path)
    if composite is None:
        return ParsedExtensionName(source_path, stem, True)

    parts = tuple(composite[index:index + 2] for index in range(0, len(composite), 2))
    base_name = stem.rpartition(".")[0]
    if len(parts) == 1 and parts[0] in KNOWN_PARTS:
        return ParsedExtensionName(source_path, base_name, True, parts)
    if len(parts) == 2 and all(part in KNOWN_PARTS for part in parts):
        return ParsedExtensionName(source_path, base_name, True, parts, composite)
    # NEKO recognizes the generic code chain; this module assigns meaning only
    # to its registered semantic roles.
    return ParsedExtensionName(source_path, stem, True)


def compose_extension(first: str, second: str) -> str:
    """Compose two semantic roles using NEKO, then enforce this module's role set."""
    try:
        left = _neko_normalize_pair(first.strip().lstrip("."))
        right = _neko_normalize_pair(second.strip().lstrip("."))
    except (AttributeError, _NekoError) as error:
        raise ExtensionError(str(error)) from error
    if left not in KNOWN_PARTS or right not in KNOWN_PARTS:
        raise ExtensionError(
            f"expected registered semantic roles from {sorted(KNOWN_PARTS)}, "
            f"got {first!r} and {second!r}"
        )
    try:
        return _neko_compose_extension_codes(left, right)
    except _NekoError as error:
        raise ExtensionError(str(error)) from error


def _walk(node: Node) -> Iterable[Node]:
    yield node
    for child in node.children or []:
        yield from _walk(child)


def _subtree_ids(node: Node) -> set[int]:
    return {id(item) for item in _walk(node)}


def _extract_directives(source: str) -> list[tuple[str, str]]:
    found: list[tuple[str, str]] = []
    for line in source.splitlines():
        match = re.match(r"^\s*#\s*@(?P<name>neuro|link|merge)\b(?P<body>.*)$", line, re.I)
        if match:
            found.append((match.group("name").casefold(), match.group("body").strip()))
    return found


def _exported_functions(tree: Node) -> dict[str, Node]:
    exported: dict[str, Node] = {}
    for statement in tree.children or []:
        if statement.kind != "export" or not statement.children:
            continue
        declaration = statement.children[0]
        if declaration.kind != "function":
            continue
        name, _parameters = declaration.value
        if name in exported:
            raise ExtensionError(f"duplicate exported function {name!r}")
        exported[name] = declaration
    return exported


def _neuro_score(tree: Node, directives: list[tuple[str, str]]) -> float:
    nodes = list(_walk(tree))
    total = max(1, len(nodes))
    marked: set[int] = set()
    explicit_names: set[str] = set()

    for kind, body in directives:
        if kind != "neuro":
            continue
        attributes = _parse_attributes(body)
        function_name = attributes.get("function") or attributes.get("name")
        if function_name:
            explicit_names.add(function_name)

    for node in nodes:
        if node.kind == "function":
            name = str(node.value[0]).casefold()
            if name in explicit_names or any(
                marker in name for marker in ("neuro", "neuron", "axon", "synapse")
            ):
                marked.update(_subtree_ids(node))
        elif node.kind == "call" and node.children:
            callee = node.children[0]
            if callee.kind == "name" and str(callee.value).casefold() in ACTIVATION_NAMES:
                marked.update(_subtree_ids(node))
        elif node.kind == "declare":
            declared_name = str(node.value[0]).casefold()
            if declared_name in NEURO_SYMBOLS:
                marked.update(_subtree_ids(node))
        elif node.kind == "name" and str(node.value).casefold() in NEURO_SYMBOLS:
            marked.add(id(node))

    # Explicit annotations contribute only the annotated function's AST body;
    # the file suffix itself never makes a source file pass classification.
    return round(min(1.0, len(marked) / total), 4)


def _parse_attributes(body: str) -> dict[str, str]:
    try:
        words = shlex.split(body)
    except ValueError as error:
        raise ExtensionError(f"invalid extension directive: {error}") from error
    attributes: dict[str, str] = {}
    for word in words:
        if "=" not in word:
            raise ExtensionError(f"expected key=value in extension directive, got {word!r}")
        key, value = word.split("=", 1)
        normalized_key = key.casefold()
        if not normalized_key or not value:
            raise ExtensionError(f"empty key or value in extension directive: {word!r}")
        if normalized_key in attributes:
            raise ExtensionError(f"duplicate directive attribute {normalized_key!r}")
        attributes[normalized_key] = value
    return attributes


def _read_module(path: Path) -> _ParsedModule:
    metadata = parse_extension_filename(path)
    if not metadata.is_rpr:
        raise ExtensionError(f"not a Reaper .rpr source file: {path}")
    try:
        raw = path.read_bytes()
    except OSError as error:
        raise ExtensionError(f"cannot read {path}: {error}") from error
    if len(raw) > MAX_MODULE_BYTES:
        raise ExtensionError(f"module exceeds {MAX_MODULE_BYTES} bytes: {path}")
    try:
        source = raw.decode("utf-8")
    except UnicodeError as error:
        raise ExtensionError(f"module is not valid UTF-8: {path}") from error
    try:
        tree = parse(source, str(path.resolve()))
        # Canonical lowering validates the real language constructs and keeps
        # source/module boundaries. No guessed neuro-specific grammar is used.
        verify(lower(tree, str(path.resolve())))
    except Exception as error:
        raise ExtensionError(f"Reaper parse/IR validation failed for {path}: {error}") from error
    directives = _extract_directives(source)
    return _ParsedModule(
        path.resolve(), metadata, source, tree, _exported_functions(tree),
        directives, _neuro_score(tree, directives),
    )


def analyze_module(path: str | Path, threshold: float = DEFAULT_NEURO_THRESHOLD) -> dict[str, Any]:
    if not 0.0 <= threshold <= 1.0:
        raise ValueError("threshold must be between 0 and 1")
    module = _read_module(Path(path))
    declarations = []
    for kind, body in module.directives:
        if kind == "neuro":
            declarations.append(_parse_attributes(body))
    tagged = module.name.has_neuro
    return {
        "path": str(module.path),
        "base_name": module.name.base_name,
        "extension_parts": list(module.name.parts),
        "composite_extension": module.name.composite,
        "neuro_score": module.score,
        "threshold": threshold,
        "is_neuro_dominant": module.score >= threshold,
        "has_neuro_extension": tagged,
        "exported_functions": sorted(module.exported_functions),
        "neuro_declarations": declarations,
        "diagnostics": [
            asdict(ExtensionDiagnostic(
                "W_NE_LOW_DENSITY", "warning",
                f"{module.path.name} is tagged as neuro but its AST score is below {threshold:.2f}",
                str(module.path),
            ))
        ] if tagged and module.score < threshold else [],
    }


def _parse_neuro_declarations(module: _ParsedModule, threshold: float) -> list[NeuroDeclaration]:
    declarations: list[NeuroDeclaration] = []
    for kind, body in module.directives:
        if kind != "neuro":
            continue
        attrs = _parse_attributes(body)
        function_name = attrs.get("function") or attrs.get("name")
        if not function_name:
            raise ExtensionError(
                f"{module.path}: @neuro needs function=<exported-craft-name>"
            )
        if function_name not in module.exported_functions:
            raise ExtensionError(
                f"{module.path}: @neuro references {function_name!r}, which is not an exported craft function"
            )
        function = module.exported_functions[function_name]
        if len(function.value[1]) != 1:
            raise ExtensionError(
                f"{module.path}: neuro stage {function_name!r} must accept exactly one argument"
            )
        try:
            stage = int(attrs.get("stage", str(len(declarations) + 1)))
        except ValueError as error:
            raise ExtensionError(f"{module.path}: stage must be an integer") from error
        if stage < 0:
            raise ExtensionError(f"{module.path}: stage cannot be negative")
        declarations.append(NeuroDeclaration(
            name=function_name,
            module_path=str(module.path),
            function_name=function_name,
            stage=stage,
            input_type=attrs.get("input", "Any"),
            output_type=attrs.get("output", "Any"),
            metadata=tuple(sorted((key, value) for key, value in attrs.items()
                                  if key not in {"function", "name", "stage", "input", "output"})),
            neuro_score=module.score,
        ))

    if declarations:
        return declarations

    if not module.name.has_neuro and module.score < threshold:
        return []
    if len(module.exported_functions) != 1:
        raise ExtensionError(
            f"{module.path}: automatic neuro classification requires exactly one exported craft; "
            "add # @neuro function=<name> for explicit mapping"
        )
    function_name, function = next(iter(module.exported_functions.items()))
    if len(function.value[1]) != 1:
        raise ExtensionError(
            f"{module.path}: neuro function {function_name!r} must accept exactly one argument"
        )
    return [NeuroDeclaration(
        name=function_name,
        module_path=str(module.path),
        function_name=function_name,
        stage=0,
        neuro_score=module.score,
    )]


def _parse_links(modules: list[_ParsedModule]) -> tuple[list[tuple[str, str]], str]:
    links: list[tuple[str, str]] = []
    merge_policy = "sum"
    merge_declared = False
    for module in modules:
        for kind, body in module.directives:
            if kind == "link":
                match = re.fullmatch(r"([\w]+)\s*->\s*([\w]+)", body)
                if not match:
                    raise ExtensionError(
                        f"{module.path}: @link syntax is '# @link source_name -> target_name'"
                    )
                links.append((match.group(1), match.group(2)))
            elif kind == "merge":
                if merge_declared:
                    raise ExtensionError("only one @merge policy may be declared in a composite bundle")
                attrs = _parse_attributes(body) if "=" in body else {"policy": body}
                merge_policy = attrs.get("policy", "sum").casefold()
                merge_declared = True
    if merge_policy not in {"sum", "mean", "last"}:
        raise ExtensionError(f"unsupported @merge policy {merge_policy!r}; use sum, mean or last")
    if len(set(links)) != len(links):
        raise ExtensionError("duplicate @link edge")
    return links, merge_policy


def _order_cascade(
    stages: list[NeuroDeclaration], links: list[tuple[str, str]]
) -> list[NeuroDeclaration]:
    by_name = {stage.name: stage for stage in stages}
    if len(by_name) != len(stages):
        raise ExtensionError("neuro stage names must be unique across the bundle")
    if not links:
        return sorted(stages, key=lambda item: (item.stage, item.name, item.module_path))

    incoming = {name: 0 for name in by_name}
    outgoing = {name: 0 for name in by_name}
    adjacency = {name: [] for name in by_name}
    for source, target in links:
        if source not in by_name or target not in by_name:
            raise ExtensionError(f"@link references unknown neuro stage: {source!r} -> {target!r}")
        if source == target:
            raise ExtensionError(f"neuro cascade contains a self-cycle at {source!r}")
        adjacency[source].append(target)
        outgoing[source] += 1
        incoming[target] += 1
    if any(value > 1 for value in incoming.values()) or any(value > 1 for value in outgoing.values()):
        raise ExtensionError(
            "v1 .neka cascade is a single chain; use .necp for fan-out/fan-in composition"
        )

    root_count = sum(1 for degree in incoming.values() if degree == 0)
    ready = sorted(
        (name for name, degree in incoming.items() if degree == 0),
        key=lambda name: (by_name[name].stage, name),
    )
    ordered: list[NeuroDeclaration] = []
    while ready:
        name = ready.pop(0)
        ordered.append(by_name[name])
        for target in sorted(adjacency[name]):
            incoming[target] -= 1
            if incoming[target] == 0:
                ready.append(target)
                ready.sort(key=lambda item: (by_name[item].stage, item))
    if len(ordered) != len(stages):
        raise ExtensionError("neuro cascade contains a cycle; only explicit delayed state may form feedback")

    # A cascade is a connected single chain, not disconnected fragments.
    if root_count > 1:
        raise ExtensionError(".neka requires one connected cascade; add explicit @link edges")
    for left, right in zip(ordered, ordered[1:]):
        if left.output_type != "Any" and right.input_type != "Any" and left.output_type != right.input_type:
            raise ExtensionError(
                f"contract mismatch {left.name} ({left.output_type}) -> "
                f"{right.name} ({right.input_type})"
            )
    return ordered


def _module_alias(path: Path, root: Path) -> str:
    try:
        relative = path.relative_to(root).as_posix()
    except ValueError:
        relative = os.path.relpath(path, root).replace(os.sep, "/")
    digest = hashlib.sha256(relative.encode("utf-8")).hexdigest()[:10]
    return "__ext_" + digest


def _generate_source(
    target: Path,
    extension: str,
    stages: list[NeuroDeclaration],
    merge_policy: str,
) -> tuple[str, str]:
    root = target.parent.resolve()
    aliases: dict[str, str] = {}
    imports: list[str] = []
    for stage in stages:
        path = Path(stage.module_path)
        key = str(path)
        if key not in aliases:
            alias = _module_alias(path, root)
            aliases[key] = alias
            relative = os.path.relpath(path, root).replace(os.sep, "/")
            imports.append(f"import {json.dumps(relative, ensure_ascii=False)} as {alias}")

    parsed_target = parse_extension_filename(target)
    safe_base = re.sub(r"[^A-Za-z0-9_]", "_", parsed_target.base_name)
    if not safe_base or safe_base[0].isdigit():
        safe_base = "bundle_" + safe_base
    entry_function = f"{safe_base}_{extension}"

    lines = [
        "# Generated by Reaper multi-level extension synthesis v1.",
        f"# Composite extension: .{extension} = .{extension[:2]} + .{extension[2:]}",
        "# Source modules are imported in isolated namespaces; edit the source modules, not this file.",
    ]
    lines.extend(imports)
    lines.append("")
    lines.append(f"export craft {entry_function}(input) {{")
    if extension in {"neka", "kane"}:
        lines.append("    vary __ne_current := input")
        for stage in stages:
            alias = aliases[stage.module_path]
            lines.append(
                f"    change __ne_current := {alias}[{json.dumps(stage.function_name)}](__ne_current)"
            )
        lines.append("    yield __ne_current")
    elif extension == "necp":
        outputs: list[str] = []
        for index, stage in enumerate(stages):
            variable = f"__ne_branch_{index}"
            alias = aliases[stage.module_path]
            lines.append(
                f"    make {variable} := {alias}[{json.dumps(stage.function_name)}](input)"
            )
            outputs.append(variable)
        list_literal = "[" + ", ".join(outputs) + "]"
        if merge_policy == "sum":
            lines.append(f"    yield sum({list_literal})")
        elif merge_policy == "mean":
            lines.append(f"    yield sum({list_literal}) / size({list_literal})")
        else:
            lines.append(f"    yield {outputs[-1]}")
    else:
        raise ExtensionError(f"unsupported composite extension .{extension}")
    lines.append("}")
    source = "\n".join(lines) + "\n"
    try:
        tree = parse(source, str(target))
        verify(lower(tree, str(target)))
    except Exception as error:
        raise ExtensionError(f"generated bundle did not pass Reaper parser/IR validation: {error}") from error
    return entry_function, source


def build_bundle(
    target_path: str | Path,
    module_paths: Iterable[str | Path] | None = None,
    *,
    threshold: float = DEFAULT_NEURO_THRESHOLD,
    write: bool = True,
) -> BundleArtifact:
    """Build a valid Reaper source module that composes exported neuro stages."""
    if not 0.0 <= threshold <= 1.0:
        raise ValueError("threshold must be between 0 and 1")
    target = Path(target_path).resolve()
    parsed_target = parse_extension_filename(target)
    if not parsed_target.is_rpr or parsed_target.composite not in {"neka", "necp", "kane"}:
        raise ExtensionError("target must use one of the supported composite suffixes: .neka.rpr, .necp.rpr, .kane.rpr")
    extension = parsed_target.composite
    mode = "cascade" if extension in {"neka", "kane"} else "parallel-compose"

    if module_paths is None:
        paths = sorted(
            (path for path in target.parent.iterdir()
             if path.is_file() and path.suffix.casefold() == ".rpr" and path.resolve() != target),
            key=lambda path: path.name.casefold(),
        )
    else:
        paths = sorted(
            (Path(path).resolve() for path in module_paths if Path(path).resolve() != target),
            key=lambda path: str(path).casefold(),
        )

    modules: list[_ParsedModule] = []
    for path in paths:
        if path.suffix.casefold() != ".rpr":
            continue
        try:
            modules.append(_read_module(path))
        except ExtensionError:
            # Default discovery may encounter ordinary project .rpr files that
            # are outside the selected extension subsystem. Those can be
            # skipped, while tagged or directive-bearing sources fail closed.
            tagged = parse_extension_filename(path)
            try:
                has_directive = any(
                    re.match(r"^\s*#\s*@(neuro|link|merge)\b", line, re.I)
                    for line in path.read_text(encoding="utf-8").splitlines()
                )
            except (OSError, UnicodeError):
                has_directive = True
            if module_paths is not None or tagged.parts or has_directive:
                raise

    diagnostics: list[ExtensionDiagnostic] = []
    stages: list[NeuroDeclaration] = []
    orchestration: list[_ParsedModule] = []
    for module in modules:
        if module.name.has_cascade or module.name.has_compose:
            if (
                (mode == "cascade" and module.name.has_cascade)
                or (mode == "parallel-compose" and module.name.has_compose)
            ):
                orchestration.append(module)
            continue
        if module.name.has_neuro or module.score >= threshold:
            if module.name.has_neuro and module.score < threshold:
                diagnostics.append(ExtensionDiagnostic(
                    "W_NE_LOW_DENSITY", "warning",
                    f"{module.path.name} is tagged .ne but AST neuro score {module.score:.2f} is below {threshold:.2f}",
                    str(module.path),
                ))
            declarations = _parse_neuro_declarations(module, threshold)
            if not declarations:
                raise ExtensionError(
                    f"{module.path}: classified as neuro but contains no exported neuro stage; "
                    "declare '# @neuro function=<name>' above an exported craft"
                )
            stages.extend(declarations)

    if not stages:
        raise ExtensionError("no neuro modules found; add .ne.rpr sources or explicit @neuro declarations")
    if len({stage.name for stage in stages}) != len(stages):
        raise ExtensionError("neuro stage names must be unique across all selected modules")

    # Only the orchestration role paired with the output suffix participates:
    # .neka/.kane consume .ka links, while .necp consumes .cp merge policy.
    links, merge_policy = _parse_links(orchestration)
    if extension in {"neka", "kane"}:
        ordered_stages = _order_cascade(stages, links)
        for left, right in zip(ordered_stages, ordered_stages[1:]):
            if left.output_type != "Any" and right.input_type != "Any" and left.output_type != right.input_type:
                raise ExtensionError(
                    f"contract mismatch {left.name} ({left.output_type}) -> "
                    f"{right.name} ({right.input_type})"
                )
    else:
        if links:
            raise ExtensionError(".necp composes parallel branches; move # @link directives to a .neka cascade")
        ordered_stages = sorted(stages, key=lambda item: (item.stage, item.name, item.module_path))
        expected_input = ordered_stages[0].input_type
        for stage in ordered_stages[1:]:
            if expected_input != "Any" and stage.input_type != "Any" and expected_input != stage.input_type:
                raise ExtensionError(
                    f"parallel input contract mismatch: expected {expected_input}, got {stage.input_type} for {stage.name}"
                )

    if extension == "neka" and links:
        # The directed links are preserved in the bundle manifest and ordering.
        pass
    entry_function, generated_source = _generate_source(
        target, extension, ordered_stages, merge_policy
    )
    fingerprint = hashlib.sha256()
    fingerprint.update(generated_source.encode("utf-8"))
    input_paths = {stage.module_path for stage in ordered_stages}
    input_paths.update(str(module.path) for module in orchestration)
    for module in sorted(
        (item for item in modules if str(item.path) in input_paths),
        key=lambda item: str(item.path).casefold(),
    ):
        fingerprint.update(str(module.path).encode("utf-8"))
        fingerprint.update(b"\0")
        fingerprint.update(module.source.encode("utf-8"))
        fingerprint.update(b"\0")
    digest = fingerprint.hexdigest()
    source_files = tuple(dict.fromkeys(
        [stage.module_path for stage in ordered_stages] +
        [str(module.path) for module in orchestration]
    ))
    artifact = BundleArtifact(
        target_path=str(target), extension=extension, mode=mode,
        entry_function=entry_function, source_files=source_files,
        stages=tuple(ordered_stages), links=tuple(links), merge_policy=merge_policy,
        diagnostics=tuple(diagnostics), generated_source=generated_source,
        source_digest=digest,
    )

    if write:
        target.parent.mkdir(parents=True, exist_ok=True)
        temporary_name: str | None = None
        try:
            with tempfile.NamedTemporaryFile(
                "w", encoding="utf-8", newline="\n", dir=target.parent,
                prefix=target.name + ".", suffix=".tmp", delete=False,
            ) as temporary:
                temporary.write(generated_source)
                temporary.flush()
                os.fsync(temporary.fileno())
                temporary_name = temporary.name
            os.replace(temporary_name, target)
        except OSError:
            if temporary_name is not None:
                try:
                    os.unlink(temporary_name)
                except OSError:
                    pass
            raise
    return artifact


def execute_bundle(
    bundle_path: str | Path,
    input_value: Any,
    *,
    max_steps: int = 1_000_000,
) -> Any:
    """Execute the exported entry function of a previously synthesized bundle."""
    path = Path(bundle_path).resolve()
    source = path.read_text(encoding="utf-8")
    tree = parse(source, str(path))
    functions = _exported_functions(tree)
    if len(functions) != 1:
        raise ExtensionError(f"{path}: expected exactly one exported bundle entry function")
    function_name, function_node = next(iter(functions.items()))
    interpreter = Interpreter(output=lambda _message: None, max_steps=max_steps)
    interpreter.run(source, str(path))
    function_value = interpreter.globals.get(function_name)
    return interpreter._call(function_value, [input_value], function_node.token)
