"""Read-only Reaper Loom workspace fabric.

Loom composes existing Reaper authorities; it does not create a second parser,
runtime, module loader, file registry, or project checker.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import sys
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

SCHEMA = "reaper.loom.workspace.v1"
VERSION = "0.1.0"
IGNORED = {
    ".git", ".hg", ".svn", ".venv", "venv", "node_modules", "__pycache__",
    ".pytest_cache", ".mypy_cache", ".ruff_cache", ".tox", "build", "dist",
    "coverage", "htmlcov", ".cache", "site-packages",
}

LAYERS: tuple[dict[str, Any], ...] = (
    {"id": "frontend", "title": "Language front-end", "tier": "language",
     "anchors": ["reaper/lexer.py", "reaper/parser.py", "reaper/syntax_profiles.py", "language"],
     "description": "Canonical lexing, parsing, source spans and syntax profiles.",
     "contracts": ["UTF-8 source", "tokens and spans", "syntax profiles"]},
    {"id": "semantic", "title": "Semantic core", "tier": "language",
     "anchors": ["reaper/typecheck.py", "reaper/semantic_ir.py", "reaper/ir.py", "schemas"],
     "description": "Type checking, semantic IR, structural verification and schemas.",
     "contracts": ["static analysis", "semantic IR", "versioned schemas"]},
    {"id": "compiler", "title": "Compiler and backends", "tier": "toolchain",
     "anchors": ["reaper/compiler.py", "reaper/native_compiler.py", "src/compiler_frontend.c", "src/compiler_ir.c", "src/codegen_x86_64.c", "src/codegen_dak_dabi64.c"],
     "description": "Reference compiler and separately qualified native backend paths.",
     "contracts": ["typed lowering", "backend capability gates", "native artifacts"]},
    {"id": "runtime", "title": "Runtime and VM", "tier": "execution",
     "anchors": ["reaper/runtime.py", "reaper/vm.py", "runtime", "stdlib"],
     "description": "Reference runtime, bytecode VM and shared runtime libraries.",
     "contracts": ["reference semantics", "bytecode execution", "resource limits"]},
    {"id": "selfhost", "title": "Self-hosting", "tier": "toolchain",
     "anchors": ["selfhost/compiler.rpr", "selfhost/lexer.rpr", "selfhost/program_parser.rpr", "selfhost/ir_core.rpr"],
     "description": "Reaper-authored compiler and frontend stages with bootstrap boundaries.",
     "contracts": ["compiler stages", "bootstrap profile", "conformance"]},
    {"id": "native", "title": "Native C17 core", "tier": "execution",
     "anchors": ["CMakeLists.txt", "include/reaper", "src", "modules"],
     "description": "Native implementation, public headers and CMake ownership graph.",
     "contracts": ["native module ownership", "public ABI headers", "CMake targets"]},
    {"id": "studio", "title": "Studio and language services", "tier": "experience",
     "anchors": ["reaper/desktop.py", "reaper/lsp.py", "reaper/dap.py", "studio", "reaper/cli.py"],
     "description": "CLI, editor, language server, debugger and developer workflows.",
     "contracts": ["CLI", "LSP", "DAP", "desktop Studio"]},
    {"id": "verification", "title": "Tests and conformance", "tier": "assurance",
     "anchors": ["tests", "conformance", ".github/workflows/ci.yml"],
     "description": "Evidence across language, runtime, compiler and native boundaries.",
     "contracts": ["unit tests", "conformance corpus", "CI workflows"]},
    {"id": "knowledge", "title": "Docs, schemas and knowledge", "tier": "governance",
     "anchors": ["docs", ".knowledge", "schemas", "ecosystem"],
     "description": "Architecture ownership, schemas, repository knowledge and federation.",
     "contracts": ["architecture authority", "machine-readable schemas", "knowledge graph"]},
)

EDGES: tuple[dict[str, str], ...] = (
    {"from": "frontend", "to": "semantic", "label": "source to semantic model", "kind": "language-contract"},
    {"from": "semantic", "to": "compiler", "label": "typed semantics to IR", "kind": "compiler-contract"},
    {"from": "compiler", "to": "runtime", "label": "bytecode and executable targets", "kind": "execution-contract"},
    {"from": "compiler", "to": "native", "label": "bounded native backend boundary", "kind": "backend-boundary"},
    {"from": "selfhost", "to": "frontend", "label": "bootstrap frontend stages", "kind": "bootstrap-contract"},
    {"from": "selfhost", "to": "compiler", "label": "Reaper-authored compiler stages", "kind": "bootstrap-contract"},
    {"from": "runtime", "to": "studio", "label": "execution and diagnostics surfaces", "kind": "developer-surface"},
    {"from": "frontend", "to": "studio", "label": "source intelligence and language services", "kind": "developer-surface"},
    {"from": "verification", "to": "frontend", "label": "syntax and source-span evidence", "kind": "verification"},
    {"from": "verification", "to": "compiler", "label": "IR and backend evidence", "kind": "verification"},
    {"from": "verification", "to": "runtime", "label": "runtime and VM evidence", "kind": "verification"},
    {"from": "knowledge", "to": "frontend", "label": "grammar and source contracts", "kind": "governance"},
    {"from": "knowledge", "to": "compiler", "label": "architecture and backend contracts", "kind": "governance"},
    {"from": "knowledge", "to": "studio", "label": "workspace and product contracts", "kind": "governance"},
)


def _sha256_json(value: Any) -> str:
    raw = json.dumps(value, ensure_ascii=False, sort_keys=True, separators=(",", ":")).encode("utf-8")
    return hashlib.sha256(raw).hexdigest()


def _root(value: str | Path) -> Path:
    path = Path(value).expanduser()
    if path.is_symlink():
        raise ValueError("workspace root must not be a symbolic link")
    try:
        resolved = path.resolve(strict=True)
    except OSError as error:
        raise ValueError(f"cannot resolve workspace root: {error}") from error
    if not resolved.is_dir():
        raise ValueError(f"workspace root is not a directory: {resolved}")
    return resolved


def _walk(root: Path, limit: int) -> list[Path]:
    if type(limit) is not int or not 1 <= limit <= 1_000_000:
        raise ValueError("max_files must be between 1 and 1000000")
    found: list[Path] = []
    for current, directories, filenames in os.walk(root, followlinks=False):
        parent = Path(current)
        directories[:] = sorted(
            name for name in directories
            if name not in IGNORED and not name.startswith(".cache")
            and not (parent / name).is_symlink()
        )
        for filename in sorted(filenames):
            path = parent / filename
            if path.is_symlink() or not path.is_file():
                continue
            found.append(path)
            if len(found) > limit:
                raise ValueError(f"workspace exceeds the {limit}-file scan limit")
    return sorted(found, key=lambda item: item.relative_to(root).as_posix().casefold())


def _exists(root: Path, relative: str) -> bool:
    path = root / relative
    return not path.is_symlink() and (path.is_file() or path.is_dir())


def _under(path: Path, root: Path) -> bool:
    try:
        path.relative_to(root)
        return True
    except ValueError:
        return False


def scan_workspace(root: str | Path = ".", *, max_files: int = 100_000,
                   include_toolchain: bool = True) -> dict[str, Any]:
    """Inventory source/artifact metadata and project documented system layers."""
    workspace = _root(root)
    from .file_formats import file_format

    files = _walk(workspace, max_files)
    inventory: list[dict[str, Any]] = []
    suffixes: dict[str, int] = {}
    families: dict[str, int] = {}
    kinds: dict[str, int] = {}
    source_count = {".rpr": 0, ".ka": 0}
    total_bytes = 0

    for path in files:
        relative = path.relative_to(workspace).as_posix()
        try:
            size = path.stat().st_size
        except OSError:
            continue
        info = file_format(relative)
        suffix = path.suffix.casefold()
        if suffix in source_count:
            source_count[suffix] += 1
        suffix_key = suffix or "[no extension]"
        family = str(info.get("family", "unknown"))
        kind = str(info.get("kind", "unknown"))
        suffixes[suffix_key] = suffixes.get(suffix_key, 0) + 1
        families[family] = families.get(family, 0) + 1
        kinds[kind] = kinds.get(kind, 0) + 1
        total_bytes += size
        inventory.append({
            "path": relative, "name": path.name, "extension": suffix,
            "format_id": str(info.get("format_id", "unknown")),
            "family": family, "kind": kind, "backend": str(info.get("backend", "none")),
            "generated": bool(info.get("generated", False)),
            "secret": bool(info.get("secret", False)), "size_bytes": size,
        })

    layers = []
    for layer in LAYERS:
        present = [anchor for anchor in layer["anchors"] if _exists(workspace, anchor)]
        owned = [
            item for item in inventory
            if any(item["path"] == anchor or item["path"].startswith(anchor.rstrip("/") + "/")
                   for anchor in layer["anchors"])
        ]
        layers.append({
            **layer,
            "status": "ready" if len(present) == len(layer["anchors"]) else ("partial" if present else "missing"),
            "present_anchors": present,
            "missing_anchors": [anchor for anchor in layer["anchors"] if anchor not in present],
            "file_count": len(owned),
            "source_count": sum(item["extension"] in {".rpr", ".ka"} for item in owned),
            "size_bytes": sum(item["size_bytes"] for item in owned),
        })

    project = None
    manifest = workspace / "reaper.project.json"
    if manifest.is_file() and not manifest.is_symlink():
        try:
            value = json.loads(manifest.read_text(encoding="utf-8"))
            if isinstance(value, dict) and value.get("schema") == "reaper.project/v1":
                from .project_cli import check_project
                checked = check_project(manifest)
                project = {
                    "schema": checked["schema"], "name": checked["project"], "ok": checked["ok"],
                    "module_count": checked["module_count"], "effect_closure": checked["effect_closure"],
                    "errors": checked["errors"], "graph_sha256": checked["graph_sha256"],
                }
            else:
                project = {"ok": None, "note": "Manifest present; schema is not reaper.project/v1."}
        except Exception as error:
            project = {"ok": False, "error": f"{type(error).__name__}: {error}"}

    toolchain = None
    if include_toolchain:
        try:
            from .toolchain_inventory import discover_toolchain
            toolchain = discover_toolchain()
        except Exception as error:
            toolchain = {"error": f"{type(error).__name__}: {error}"}

    summary = {
        "file_count": len(inventory), "total_bytes": total_bytes,
        "reaper_source_count": source_count[".rpr"], "ukrainian_source_count": source_count[".ka"],
        "layer_count": len(layers),
        "ready_layers": sum(layer["status"] == "ready" for layer in layers),
        "partial_layers": sum(layer["status"] == "partial" for layer in layers),
        "missing_layers": sum(layer["status"] == "missing" for layer in layers),
    }
    architecture = {
        "layers": [{key: layer[key] for key in (
            "id", "status", "present_anchors", "missing_anchors", "file_count", "source_count"
        )} for layer in layers],
        "edges": list(EDGES),
    }
    report = {
        "schema": SCHEMA, "version": VERSION,
        "generated_at": datetime.now(timezone.utc).isoformat(timespec="seconds").replace("+00:00", "Z"),
        "workspace": {"name": workspace.name, "root": str(workspace)},
        "summary": summary,
        "counts": {"suffixes": dict(sorted(suffixes.items())),
                   "families": dict(sorted(families.items())), "kinds": dict(sorted(kinds.items()))},
        "layers": layers, "edges": list(EDGES), "project": project, "toolchain": toolchain,
        "inventory": inventory, "architecture_sha256": _sha256_json(architecture),
    }
    report["workspace_sha256"] = _sha256_json({
        "schema": report["schema"], "workspace": report["workspace"], "summary": summary,
        "architecture_sha256": report["architecture_sha256"],
        "files": [(item["path"], item["size_bytes"], item["format_id"]) for item in inventory],
    })
    return report


class _WorkspaceLoader:
    """Apply a workspace root boundary around the canonical ModuleLoader."""
    def __init__(self, root: Path) -> None:
        from .modules import ModuleLoader
        self.root = root.resolve()
        self.stdlib = (Path(__file__).resolve().parent / "stdlib").resolve()
        self.loader = ModuleLoader(None)
        self.loader.resolve = self.resolve  # route canonical resolution through our boundary

    def resolve(self, specifier: str, importer: str) -> Path:
        target = self.loader.__class__.resolve(self.loader, specifier, importer).resolve()
        if not (_under(target, self.root) or _under(target, self.stdlib)):
            raise ValueError(f"import escapes workspace and packaged Reaper standard library: {specifier!r}")
        return target


def analyze_module_graph(entry: str | Path, *, root: str | Path | None = None,
                         syntax: str | None = None) -> dict[str, Any]:
    """Parse and statically analyse a Reaper module closure; never execute it."""
    entry_path = Path(entry).expanduser().resolve(strict=True)
    if not entry_path.is_file() or entry_path.suffix.casefold() not in {".rpr", ".ka"}:
        raise ValueError("entry must be an existing Reaper source file (.rpr or .ka)")
    workspace = _root(root) if root is not None else entry_path.parent.resolve()
    if not _under(entry_path, workspace):
        raise ValueError("entry source must be inside the selected workspace root")

    loader = _WorkspaceLoader(workspace)
    contract = loader.loader.scan_contracts(str(entry_path), syntax=syntax)
    modules = []
    edges = []
    names: dict[str, str] = {}
    for filename, item in sorted(contract["modules"].items()):
        path = Path(filename).resolve()
        if _under(path, workspace):
            relative = path.relative_to(workspace).as_posix()
        elif _under(path, loader.stdlib):
            relative = "reaper-stdlib/" + path.relative_to(loader.stdlib).as_posix()
        else:
            raise ValueError(f"module path is outside the allowed roots: {path}")
        names[filename] = relative
        modules.append({
            "path": relative, "sha256": item["source_sha256"], "imports": [],
            "exports": item["exports"], "effects": item["local_effects"],
            "ok": item["ok"], "diagnostics": item["diagnostics"],
        })
    for filename, item in sorted(contract["modules"].items()):
        source = names[filename]
        for imported in item["imports"]:
            target = names.get(imported)
            if target is None:
                target_path = Path(imported).resolve()
                if _under(target_path, loader.stdlib):
                    target = "reaper-stdlib/" + target_path.relative_to(loader.stdlib).as_posix()
                else:
                    raise ValueError(f"unresolved module identity: {imported}")
            edges.append({"from": source, "to": target, "label": "imports"})
    for module in modules:
        module["imports"] = sorted(edge["to"] for edge in edges if edge["from"] == module["path"])
    return {
        "schema": "reaper.loom.module-graph.v1",
        "entry": entry_path.relative_to(workspace).as_posix(),
        "module_count": len(modules), "effect_closure": contract["effect_closure"],
        "graph_sha256": contract["graph_sha256"],
        "ok": all(module["ok"] and not any(
            item.get("severity") == "error" for item in module["diagnostics"]
        ) for module in modules),
        "modules": modules, "edges": edges,
    }


def doctor_workspace(root: str | Path = ".", *, max_files: int = 100_000) -> dict[str, Any]:
    """Check documented integration anchors and parse canonical examples."""
    workspace = _root(root)
    inventory = scan_workspace(workspace, max_files=max_files, include_toolchain=True)
    required = {
        "package metadata": "pyproject.toml", "CLI": "reaper/cli.py",
        "lexer": "reaper/lexer.py", "parser": "reaper/parser.py",
        "reference runtime": "reaper/runtime.py", "module loader": "reaper/modules.py",
        "compiler": "reaper/compiler.py", "native sources": "src",
        "public ABI": "include/reaper", "self-host source": "selfhost",
        "standard library": "stdlib", "Studio": "reaper/desktop.py",
        "tests": "tests", "examples": "examples", "architecture": "docs/ARCHITECTURE.md",
        "CI workflow": ".github/workflows/ci.yml",
    }
    checks = []
    for label, relative in required.items():
        present = _exists(workspace, relative)
        checks.append({
            "id": "anchor:" + relative, "title": label,
            "status": "pass" if present else "missing",
            "detail": relative if present else f"Missing integration anchor: {relative}",
        })
    for relative in ("examples/hello.rpr", "examples/flow.rpr"):
        sample = workspace / relative
        if not sample.is_file() or sample.is_symlink():
            checks.append({"id": "source:" + relative, "title": relative,
                           "status": "missing", "detail": "Canonical example is absent."})
            continue
        try:
            graph = analyze_module_graph(sample, root=workspace)
            checks.append({
                "id": "source:" + relative, "title": relative,
                "status": "pass" if graph["ok"] else "failed",
                "detail": f"Parsed and statically analysed {graph['module_count']} module(s).",
            })
        except Exception as error:
            checks.append({"id": "source:" + relative, "title": relative,
                           "status": "failed", "detail": f"{type(error).__name__}: {error}"})
    try:
        from .file_formats import file_format
        rpr = file_format("example.rpr").get("format_id")
        ka = file_format("example.ka").get("format_id")
        ok = rpr == "reaper.source" and ka == "reaper.source-ukrainian"
        checks.append({
            "id": "formats:source-suffixes", "title": "Canonical .rpr and .ka registry",
            "status": "pass" if ok else "failed",
            "detail": f".rpr → {rpr}; .ka → {ka}",
        })
    except Exception as error:
        checks.append({"id": "formats:source-suffixes", "title": "Canonical source registry",
                       "status": "failed", "detail": f"{type(error).__name__}: {error}"})
    project = inventory.get("project")
    checks.append({
        "id": "project:manifest", "title": "Multi-file project contract",
        "status": "info" if project is None or project.get("ok") is None else ("pass" if project.get("ok") else "failed"),
        "detail": "No root project manifest." if project is None else (
            "Checked through reaper.project_cli." if project.get("ok") is not None else project.get("note", "Manifest schema is not recognised.")
        ),
    })
    counts = {state: sum(item["status"] == state for item in checks)
              for state in ("pass", "failed", "missing", "info")}
    return {
        "schema": "reaper.loom.doctor.v1", "workspace": inventory["workspace"],
        "ok": counts["failed"] == 0 and counts["missing"] == 0,
        "summary": {"check_count": len(checks), **counts},
        "checks": checks, "workspace_sha256": inventory["workspace_sha256"],
    }


def _write(value: dict[str, Any], destination: Path | None) -> None:
    raw = json.dumps(value, ensure_ascii=False, sort_keys=True, indent=2, allow_nan=False) + "\n"
    if destination is None:
        sys.stdout.write(raw)
    else:
        destination.parent.mkdir(parents=True, exist_ok=True)
        destination.write_text(raw, encoding="utf-8", newline="\n")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="reaper loom",
        description="Read-only architecture, source and evidence view for a Reaper workspace.",
    )
    commands = parser.add_subparsers(dest="action", required=True)
    scan = commands.add_parser("scan", help="inventory the workspace and document its system fabric")
    scan.add_argument("root", nargs="?", default=".")
    scan.add_argument("--max-files", type=int, default=100_000)
    scan.add_argument("--no-toolchain", action="store_true")
    scan.add_argument("--output", "-o", type=Path)
    doctor = commands.add_parser("doctor", help="check integration anchors and canonical examples")
    doctor.add_argument("root", nargs="?", default=".")
    doctor.add_argument("--max-files", type=int, default=100_000)
    doctor.add_argument("--output", "-o", type=Path)
    graph = commands.add_parser("graph", help="analyse a .rpr/.ka import graph without execution")
    graph.add_argument("entry")
    graph.add_argument("--root", type=Path)
    graph.add_argument("--syntax")
    graph.add_argument("--output", "-o", type=Path)
    args = parser.parse_args(argv)
    try:
        if args.action == "scan":
            result = scan_workspace(args.root, max_files=args.max_files,
                                    include_toolchain=not args.no_toolchain)
            _write(result, args.output)
            return 0
        if args.action == "doctor":
            result = doctor_workspace(args.root, max_files=args.max_files)
            _write(result, args.output)
            return 0 if result["ok"] else 1
        result = analyze_module_graph(args.entry, root=args.root, syntax=args.syntax)
        _write(result, args.output)
        return 0 if result["ok"] else 1
    except (OSError, UnicodeError, ValueError, RuntimeError) as error:
        print(f"reaper loom: {type(error).__name__}: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
