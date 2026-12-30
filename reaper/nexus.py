"""Reaper Nexus: deterministic, non-executing project inventory and graph artifact."""

from __future__ import annotations

import argparse
import hashlib
import json
import os
from pathlib import Path
import sys
import tempfile
from typing import Any, Iterable

from .platform_v2.environment import Workspace
from .project_cli import (
    _DEFAULT_LIMITS,
    _ProjectModuleLoader,
    _read_manifest,
    check_project,
)
from .syntax_profiles import supported_source_extensions


REPORT_SCHEMA = "reaper.nexus-report.v1"
GRAPH_SCHEMA = "reaper.nexus-module-graph.v1"
MANIFEST_NAME = "reaper.project.json"
MAX_MANIFEST_BYTES = 256 * 1024
MAX_SOURCE_FILES = 5000
MAX_INVENTORY_FILE_BYTES = 2_000_000
MAX_INVENTORY_TOTAL_BYTES = 64_000_000
IGNORED_DIRS = frozenset({
    ".git", ".hg", ".svn", ".venv", "venv", "__pycache__", ".pytest_cache",
    ".mypy_cache", ".ruff_cache", ".tox", "node_modules", "build", "dist",
    "target", ".reaper", ".idea", ".vscode",
})


class NexusError(RuntimeError):
    """A Reaper Nexus workspace or artifact error."""


def _inside(path: Path, root: Path) -> bool:
    try:
        path.relative_to(root)
    except ValueError:
        return False
    return True


def _sha256_bytes(value: bytes) -> str:
    return hashlib.sha256(value).hexdigest()


def _canonical_json(value: Any) -> bytes:
    return json.dumps(
        value, ensure_ascii=False, sort_keys=True, separators=(",", ":")
    ).encode("utf-8")


def _strict_json(raw: bytes, label: str) -> dict[str, Any]:
    if len(raw) > MAX_MANIFEST_BYTES:
        raise NexusError(f"{label} exceeds the {MAX_MANIFEST_BYTES}-byte limit")
    try:
        text = raw.decode("utf-8")
    except UnicodeError as error:
        raise NexusError(f"{label} is not valid UTF-8: {error}") from error

    def unique_pairs(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
        result: dict[str, Any] = {}
        for key, value in pairs:
            if key in result:
                raise ValueError(f"duplicate JSON key: {key}")
            result[key] = value
        return result

    try:
        value = json.loads(text, object_pairs_hook=unique_pairs)
    except (json.JSONDecodeError, ValueError) as error:
        raise NexusError(f"{label} is not valid JSON: {error}") from error
    if not isinstance(value, dict):
        raise NexusError(f"{label} root must be a JSON object")
    return value


def _relative_module_path(filename: str, root: Path, stdlib: Path) -> str:
    path = Path(filename).resolve()
    if _inside(path, root):
        return path.relative_to(root).as_posix()
    if _inside(path, stdlib):
        return "reaper-stdlib/" + path.relative_to(stdlib).as_posix()
    raise NexusError(f"module escapes the project and packaged standard library: {path}")


def _inventory_sources(root: Path) -> tuple[list[dict[str, Any]], list[str], bool]:
    extensions = {item.casefold() for item in supported_source_extensions()}
    records: list[dict[str, Any]] = []
    warnings: list[str] = []
    truncated = False
    total_bytes = 0

    for current, directories, filenames in os.walk(root, topdown=True, followlinks=False):
        current_path = Path(current)
        directories[:] = sorted(
            name for name in directories
            if name not in IGNORED_DIRS and not (current_path / name).is_symlink()
        )
        for name in sorted(filenames):
            candidate = current_path / name
            if candidate.suffix.casefold() not in extensions:
                continue
            try:
                metadata = candidate.lstat()
                if candidate.is_symlink() or not candidate.is_file():
                    warnings.append(f"Skipped non-regular source path: {candidate.relative_to(root).as_posix()}")
                    continue
                resolved = candidate.resolve(strict=True)
                if not _inside(resolved, root) or metadata.st_size > MAX_INVENTORY_FILE_BYTES:
                    warnings.append(f"Skipped source outside inventory limits: {candidate.relative_to(root).as_posix()}")
                    continue
                if total_bytes + metadata.st_size > MAX_INVENTORY_TOTAL_BYTES:
                    truncated = True
                    warnings.append(
                        f"Source inventory capped at {MAX_INVENTORY_TOTAL_BYTES} total bytes"
                    )
                    return records, warnings, truncated
                if len(records) >= MAX_SOURCE_FILES:
                    truncated = True
                    warnings.append(f"Source inventory capped at {MAX_SOURCE_FILES} files")
                    return records, warnings, truncated
                digest = hashlib.sha256()
                with resolved.open("rb") as stream:
                    for chunk in iter(lambda: stream.read(64 * 1024), b""):
                        digest.update(chunk)
                records.append({
                    "path": resolved.relative_to(root).as_posix(),
                    "extension": resolved.suffix.casefold(),
                    "size_bytes": metadata.st_size,
                    "sha256": digest.hexdigest(),
                })
                total_bytes += metadata.st_size
            except OSError as error:
                warnings.append(
                    f"Could not inventory {candidate.relative_to(root).as_posix()}: {error}"
                )

    records.sort(key=lambda item: item["path"])
    return records, warnings, truncated


def _scan_import_graph(
    root: Path,
    entrypoints: Iterable[Path],
    *,
    limits: dict[str, int] | None = None,
) -> tuple[list[dict[str, Any]], list[dict[str, str]], list[str]]:
    selected_limits = dict(_DEFAULT_LIMITS)
    if limits:
        selected_limits.update(limits)
    stdlib = (Path(__file__).resolve().parent / "stdlib").resolve()
    allowed_roots = (root, stdlib)
    budget_state: dict[str, Any] = {"paths": set(), "total_source_bytes": 0}
    modules: dict[str, dict[str, Any]] = {}
    errors: list[str] = []

    for entrypoint in entrypoints:
        loader = _ProjectModuleLoader(
            allowed_roots,
            max_depth=selected_limits["max_import_depth"],
            max_source_bytes=selected_limits["max_source_bytes"],
            max_modules=selected_limits["max_modules"],
            max_total_source_bytes=selected_limits["max_total_source_bytes"],
            budget_state=budget_state,
        )
        try:
            contract = loader.scan_contracts(str(entrypoint))
        except Exception as error:
            try:
                label = entrypoint.relative_to(root).as_posix()
            except ValueError:
                label = entrypoint.name
            errors.append(f"{label}: {type(error).__name__}: {error}")
            continue

        for filename, record in contract["modules"].items():
            relative = _relative_module_path(filename, root, stdlib)
            imports = sorted({
                _relative_module_path(item, root, stdlib)
                for item in record.get("imports", [])
            })
            modules[relative] = {
                "path": relative,
                "source_sha256": record.get("source_sha256"),
                "size_bytes": Path(filename).stat().st_size,
                "imports": imports,
                "exports": record.get("exports", []),
                "local_effects": record.get("local_effects", []),
                "diagnostics": record.get("diagnostics", []),
                "ok": bool(record.get("ok", False)),
            }
            for diagnostic in record.get("diagnostics", []):
                if diagnostic.get("severity") == "error":
                    errors.append(
                        f"{relative}:{diagnostic.get('line', 1)}:"
                        f"{diagnostic.get('column', 1)}: "
                        f"{diagnostic.get('message', 'static analysis failed')}"
                    )

    ordered_modules = [modules[key] for key in sorted(modules)]
    edges = [
        {"from": item["path"], "to": imported}
        for item in ordered_modules
        for imported in item["imports"]
    ]
    edges.sort(key=lambda item: (item["from"], item["to"]))
    if budget_state["total_source_bytes"] > selected_limits["max_total_source_bytes"]:
        errors.append("project source closure exceeds the configured byte limit")
    return ordered_modules, edges, errors


def _portable_value(value: Any, root: Path) -> Any:
    """Replace workspace-specific absolute paths so snapshots can move intact."""
    roots = {str(root), root.as_posix()}

    def clean_text(text: str) -> str:
        for prefix in sorted(roots, key=len, reverse=True):
            text = text.replace(prefix, "<workspace>")
        return text

    if isinstance(value, str):
        return clean_text(value)
    if isinstance(value, list):
        return [_portable_value(item, root) for item in value]
    if isinstance(value, tuple):
        return [_portable_value(item, root) for item in value]
    if isinstance(value, dict):
        return {
            clean_text(key) if isinstance(key, str) else key: _portable_value(item, root)
            for key, item in value.items()
        }
    return value


def _diagnostic(
    message: str,
    *,
    code: str = "RPR-NEXUS-0001",
    severity: str = "error",
) -> dict[str, str]:
    return {"code": code, "severity": severity, "message": message}


def build_nexus_report(target: str | Path = ".") -> dict[str, Any]:
    """Create a deterministic metadata snapshot. No Reaper program is executed."""
    requested = Path(target).expanduser()
    try:
        if requested.is_symlink():
            raise NexusError("workspace or source path must not be a symbolic link")
        requested = requested.resolve(strict=True)
    except OSError as error:
        raise NexusError(f"cannot resolve workspace: {error}") from error

    explicit_source = requested.is_file() and requested.suffix.casefold() in supported_source_extensions()
    explicit_manifest = requested.is_file() and requested.suffix.casefold() == ".json"
    selected_limits = dict(_DEFAULT_LIMITS)

    if explicit_source:
        root = requested.parent.resolve(strict=True)
        selected_manifest: Path | None = None
        selected_entries = [requested]
        project_name = requested.stem
        manifest_schema = "single-source"
        manifest_valid = True
        analysis: dict[str, Any] = {"mode": "existing-module-analyzer"}
        entry_status = "not-run"
        entry_errors: list[str] = []
    else:
        if not requested.is_dir() and not explicit_manifest:
            raise NexusError("input must be a workspace directory, a supported source file, or a project manifest")
        selected_manifest = requested if explicit_manifest else requested / MANIFEST_NAME
        root = selected_manifest.parent.resolve(strict=True) if explicit_manifest else requested.resolve(strict=True)
        if not root.is_dir():
            raise NexusError("workspace root must be a directory")

        selected_entries: list[Path] = []
        project_name = root.name
        manifest_schema = "not-configured"
        manifest_valid = False
        analysis = {}
        entry_status = "not-configured"
        entry_errors: list[str] = []

        if selected_manifest.is_symlink():
            manifest_schema = "invalid"
            entry_status = "failed"
            entry_errors.append("project manifest must not be a symbolic link")
        elif selected_manifest.is_file():
            try:
                manifest_size = selected_manifest.stat().st_size
                if manifest_size > MAX_MANIFEST_BYTES:
                    raise NexusError(
                        f"{selected_manifest.name} exceeds the {MAX_MANIFEST_BYTES}-byte limit"
                    )
                raw_manifest = selected_manifest.read_bytes()
                manifest_document = _strict_json(raw_manifest, selected_manifest.name)
                manifest_schema = str(manifest_document.get("schema", ""))
                project_name = str(manifest_document.get("name") or root.name)

                if manifest_schema == "reaper.project/v1":
                    checked = check_project(selected_manifest)
                    _, normalized = _read_manifest(selected_manifest)
                    manifest_valid = True
                    selected_entries = [
                        Path(item).resolve()
                        for item in normalized["_resolved_entrypoints"]
                    ]
                    analysis = checked
                    entry_status = "passed" if checked.get("ok") else "failed"
                    entry_errors.extend(checked.get("errors", []))
                    selected_limits = normalized["_resolved_limits"]
                elif manifest_schema == "reaper.project.v2":
                    if len(raw_manifest) > 64 * 1024:
                        raise NexusError("reaper.project.json exceeds the 65536-byte platform limit")
                    workspace = Workspace.open(root)
                    manifest_valid = True
                    project_name = workspace.config.name
                    selected_entries = [workspace.entry_path]
                    try:
                        compilation = workspace.check()
                        analysis = compilation.as_dict(include_ast=False)
                        entry_status = "passed" if compilation.ok else "failed"
                        entry_errors.extend(
                            item.get("message", "compiler diagnostic")
                            for item in compilation.diagnostics
                            if item.get("severity") == "error"
                        )
                    except (OSError, UnicodeError, ValueError, RuntimeError) as error:
                        entry_status = "failed"
                        entry_errors.append(f"{type(error).__name__}: {error}")
                else:
                    raise NexusError(
                        "unsupported project manifest schema: "
                        + (manifest_schema or "<missing>")
                    )
            except (OSError, UnicodeError, ValueError, RuntimeError) as error:
                entry_status = "failed"
                entry_errors.append(f"{type(error).__name__}: {error}")
        else:
            main_source = root / "main.rpr"
            if main_source.is_file() and not main_source.is_symlink():
                try:
                    workspace = Workspace.open(root)
                    selected_entries = [workspace.entry_path]
                    project_name = workspace.config.name
                    compilation = workspace.check()
                    analysis = compilation.as_dict(include_ast=False)
                    entry_status = "passed" if compilation.ok else "failed"
                    entry_errors.extend(
                        item.get("message", "compiler diagnostic")
                        for item in compilation.diagnostics
                        if item.get("severity") == "error"
                    )
                    manifest_schema = "implicit-main-entry"
                except (OSError, UnicodeError, ValueError, RuntimeError) as error:
                    entry_status = "failed"
                    entry_errors.append(f"{type(error).__name__}: {error}")

    sources, inventory_warnings, inventory_truncated = _inventory_sources(root)
    modules, edges, graph_errors = _scan_import_graph(
        root,
        selected_entries,
        limits=selected_limits,
    ) if selected_entries else ([], [], [])
    if manifest_schema == "single-source":
        entry_status = "failed" if graph_errors else "passed"

    analysis = _portable_value(analysis, root)
    entry_errors = [_portable_value(item, root) for item in entry_errors]
    graph_errors = [_portable_value(item, root) for item in graph_errors]
    modules = _portable_value(modules, root)

    diagnostics = [
        _diagnostic(message, code="RPR-NEXUS-1001")
        for message in entry_errors
    ]
    diagnostics.extend(
        _diagnostic(message, code="RPR-NEXUS-1002")
        for message in graph_errors
    )
    warnings = [
        _diagnostic(message, code="RPR-NEXUS-2001", severity="warning")
        for message in inventory_warnings
    ]

    if entry_status == "failed" or graph_errors:
        status = "issues"
    elif not selected_entries:
        status = "indexed"
    else:
        status = "ready"

    manifest_info = None
    if (
        selected_manifest is not None
        and selected_manifest.is_file()
        and not selected_manifest.is_symlink()
    ):
        try:
            manifest_size = selected_manifest.stat().st_size
            manifest_info = {
                "path": selected_manifest.resolve().relative_to(root).as_posix(),
                "schema": manifest_schema,
                "size_bytes": manifest_size,
            }
            if manifest_size <= MAX_MANIFEST_BYTES:
                manifest_info["sha256"] = _sha256_bytes(selected_manifest.read_bytes())
        except (OSError, ValueError):
            manifest_info = {"path": selected_manifest.name, "schema": manifest_schema}

    graph_document = {
        "schema": GRAPH_SCHEMA,
        "entrypoints": [
            path.relative_to(root).as_posix()
            for path in selected_entries
        ],
        "modules": modules,
        "edges": edges,
    }
    graph_sha256 = _sha256_bytes(_canonical_json(graph_document))
    summary = {
        "sources": len(sources),
        "rpr_sources": sum(1 for item in sources if item["extension"] == ".rpr"),
        "entrypoints": len(selected_entries),
        "modules": len(modules),
        "edges": len(edges),
        "diagnostics": len(diagnostics),
        "warnings": len(warnings),
        "source_bytes": sum(item["size_bytes"] for item in sources),
    }

    report: dict[str, Any] = {
        "schema": REPORT_SCHEMA,
        "status": status,
        "ok": status in {"ready", "indexed"},
        "execution_performed": False,
        "project": {
            "name": project_name,
            "root_name": root.name,
            "manifest": manifest_info,
            "entrypoints": graph_document["entrypoints"],
        },
        "summary": summary,
        "checks": {
            "manifest": "valid" if manifest_valid else (
                "not-configured"
                if selected_manifest is not None and not selected_manifest.exists()
                else "invalid"
            ),
            "compiler": entry_status,
            "module_graph": "passed" if selected_entries and not graph_errors else (
                "failed" if graph_errors else "not-run"
            ),
            "inventory": "truncated" if inventory_truncated else "complete",
        },
        "analysis": analysis,
        "modules": modules,
        "edges": edges,
        "sources": sources,
        "diagnostics": diagnostics,
        "warnings": warnings,
        "provenance": {
            "graph_sha256": graph_sha256,
            "snapshot_sha256": "",
            "source_hash_algorithm": "SHA-256",
        },
    }
    digest_input = dict(report)
    digest_input["provenance"] = dict(report["provenance"])
    digest_input["provenance"]["snapshot_sha256"] = ""
    report["provenance"]["snapshot_sha256"] = _sha256_bytes(_canonical_json(digest_input))
    return report


def _safe_embedded_json(value: Any) -> str:
    return (
        json.dumps(value, ensure_ascii=False, separators=(",", ":"))
        .replace("&", "\\u0026")
        .replace("<", "\\u003c")
        .replace(">", "\\u003e")
        .replace("\u2028", "\\u2028")
        .replace("\u2029", "\\u2029")
    )


def render_dashboard(report: dict[str, Any]) -> str:
    payload = _safe_embedded_json(report)
    template = r"""<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="color-scheme" content="dark">
<title>Reaper Nexus — Project Workbench</title>
<style>
:root{color-scheme:dark;--bg:#090909;--panel:#141414;--line:#303030;--text:#f4f4f1;--muted:#999990;--yellow:#f4cb42;--green:#7bd7a1;--red:#ff817c;--mono:ui-monospace,SFMono-Regular,Consolas,monospace}
*{box-sizing:border-box}body{margin:0;background:radial-gradient(ellipse at 15% -10%,#242016 0,transparent 34%),var(--bg);color:var(--text);font:14px/1.5 Inter,Segoe UI,Arial,sans-serif}
.shell{max-width:1500px;margin:0 auto;padding:28px 30px 56px}.top{display:flex;align-items:center;justify-content:space-between;gap:20px;border-bottom:1px solid var(--line);padding-bottom:20px}.brand{display:flex;align-items:center;gap:12px}.mark{width:38px;height:38px;border-radius:11px;background:var(--yellow);color:#111;display:grid;place-items:center;font-weight:900;font-size:18px}.eyebrow{font:11px var(--mono);letter-spacing:.18em;color:var(--yellow);text-transform:uppercase}.brand h1{margin:2px 0 0;font-size:22px;letter-spacing:.02em}.status{border:1px solid var(--line);border-radius:999px;padding:7px 12px;font:11px var(--mono);text-transform:uppercase;letter-spacing:.08em}.status.ready{color:var(--green);border-color:#315d45}.status.issues{color:var(--red);border-color:#693d3b}.status.indexed{color:var(--yellow);border-color:#64521e}
.hero{padding:28px 0 18px;display:flex;justify-content:space-between;align-items:flex-end;gap:20px}.hero h2{font-size:clamp(27px,4vw,46px);letter-spacing:-.04em;line-height:1.08;margin:4px 0 8px}.hero p{color:var(--muted);margin:0;max-width:720px}.hash{font:11px var(--mono);color:var(--muted);text-align:right;overflow-wrap:anywhere;max-width:310px}
.stats{display:grid;grid-template-columns:repeat(5,minmax(0,1fr));gap:10px;margin:12px 0 24px}.stat,.panel{background:linear-gradient(145deg,#181818,#111);border:1px solid var(--line);border-radius:15px}.stat{padding:15px 17px}.stat strong{font-size:29px;display:block;font-variant-numeric:tabular-nums}.stat span{color:var(--muted);font:10px var(--mono);letter-spacing:.09em;text-transform:uppercase}
.grid{display:grid;grid-template-columns:minmax(0,1.55fr) minmax(280px,.8fr);gap:14px}.panel{padding:18px;min-width:0}.panel h3{margin:0 0 14px;font-size:13px;letter-spacing:.12em;text-transform:uppercase}.panel h3:before{content:"";display:inline-block;width:6px;height:6px;background:var(--yellow);border-radius:50%;margin:0 9px 2px 0}
.graph-wrap{overflow:auto;border:1px solid #292929;background:#0c0c0c;border-radius:10px;min-height:260px}.graph{display:block;min-width:100%;font-family:var(--mono)}.edge{fill:none;stroke:#68604a;stroke-width:1.5;opacity:.72}.node{cursor:pointer}.node rect{fill:#1b1b1b;stroke:#514a35;stroke-width:1.2;rx:9}.node.pass rect{stroke:#3b684d}.node.fail rect{stroke:#8a4542}.node text{fill:#f4f4f1;font-size:12px}.node .sub{fill:#a7a49a;font-size:10px}.node.selected rect{stroke:var(--yellow);stroke-width:2.5}.empty{padding:35px 12px;color:var(--muted);text-align:center}
.pipeline{display:grid;gap:9px}.stage{display:flex;align-items:center;justify-content:space-between;gap:10px;padding:10px 11px;background:#101010;border:1px solid #292929;border-radius:9px}.stage .name{font-size:12px}.stage .state{font:10px var(--mono);color:var(--muted);text-transform:uppercase}.state.pass{color:var(--green)}.state.fail{color:var(--red)}.state.warn{color:var(--yellow)}
.detail{margin-top:12px;padding:12px;border-radius:10px;background:#0d0d0d;border:1px solid #2b2b2b;min-height:110px}.detail h4{margin:0 0 6px;font:12px var(--mono);color:var(--yellow);overflow-wrap:anywhere}.detail p{margin:4px 0;color:#c1c1b9;font-size:12px;overflow-wrap:anywhere}
.search{width:100%;background:#0d0d0d;border:1px solid var(--line);color:var(--text);border-radius:8px;padding:10px 12px;font:12px var(--mono);outline:none;margin-bottom:10px}.search:focus{border-color:var(--yellow)}.list{display:grid;gap:7px;max-height:390px;overflow:auto}.item{display:flex;align-items:center;justify-content:space-between;gap:10px;padding:9px 10px;background:#101010;border:1px solid #282828;border-radius:8px;text-align:left;color:var(--text);cursor:pointer}.item:hover,.item:focus{border-color:var(--yellow);outline:none}.item code{font:11px var(--mono);overflow-wrap:anywhere}.item small{white-space:nowrap;color:var(--muted);font:10px var(--mono)}
.wide{grid-column:1/-1}.diagnostic{padding:9px 11px;border-left:2px solid var(--red);background:#171010;border-radius:5px;margin:7px 0;font-size:12px}.diagnostic.warning{border-color:var(--yellow);background:#17150e}.diagnostic code{font:10px var(--mono);color:var(--yellow);margin-right:8px}.footer{margin-top:18px;padding-top:14px;border-top:1px solid var(--line);display:flex;justify-content:space-between;gap:12px;color:var(--muted);font:10px var(--mono);flex-wrap:wrap}
@media(max-width:900px){.grid{grid-template-columns:1fr}.stats{grid-template-columns:repeat(3,1fr)}.hero{display:block}.hash{text-align:left;max-width:none;margin-top:12px}.wide{grid-column:auto}}
@media(max-width:560px){.shell{padding:18px 14px 38px}.top{align-items:flex-start}.status{font-size:9px}.stats{grid-template-columns:repeat(2,1fr)}.stat strong{font-size:24px}}
</style>
</head>
<body>
<div class="shell">
<header class="top">
 <div class="brand"><div class="mark">R</div><div><div class="eyebrow">REAPER DEVELOPER SYSTEM</div><h1>NEXUS / PROJECT WORKBENCH</h1></div></div>
 <div id="status" class="status">Loading</div>
</header>
<section class="hero">
 <div><div class="eyebrow">UNIFIED PROJECT SNAPSHOT</div><h2 id="project-name">Reaper Project</h2><p>One connected view of source files, imports, static analysis and project integrity. Source programs are inspected, never executed.</p></div>
 <div class="hash" id="snapshot-hash"></div>
</section>
<section class="stats" id="stats"></section>
<div class="grid">
 <section class="panel"><h3>Module topology</h3><div class="graph-wrap"><svg id="graph" class="graph" role="img" aria-label="Reaper module dependency graph"></svg></div><div class="detail" id="module-details"><p>Select a module to inspect imports, exports and diagnostics.</p></div></section>
 <section class="panel"><h3>Pipeline integrity</h3><div id="pipeline" class="pipeline"></div></section>
 <section class="panel"><h3>Module registry</h3><input id="module-search" class="search" type="search" placeholder="Filter modules…"><div id="module-list" class="list"></div></section>
 <section class="panel"><h3>Source inventory</h3><input id="source-search" class="search" type="search" placeholder="Filter source files…"><div id="source-list" class="list"></div></section>
 <section class="panel wide"><h3>Diagnostics & warnings</h3><div id="diagnostics"></div></section>
</div>
<footer class="footer"><span>REAPER NEXUS · LOCAL OFFLINE ARTIFACT</span><span id="footer-meta"></span></footer>
</div>
<script id="nexus-data" type="application/json">__NEXUS_DATA__</script>
<script>
(function(){
"use strict";
const data=JSON.parse(document.getElementById("nexus-data").textContent);
const $=id=>document.getElementById(id);
const status=$("status");
status.textContent=data.status;status.className="status "+data.status;
$("project-name").textContent=(data.project&&data.project.name)||"Reaper Project";
$("snapshot-hash").textContent="SNAPSHOT SHA-256  "+data.provenance.snapshot_sha256;
$("footer-meta").textContent="GRAPH "+data.provenance.graph_sha256.slice(0,16)+"…  /  "+(data.execution_performed?"EXECUTED":"NON-EXECUTING");
const summary=data.summary||{};
[["Sources",summary.sources||0],[".RPR files",summary.rpr_sources||0],["Entry points",summary.entrypoints||0],["Modules",summary.modules||0],["Connections",summary.edges||0]].forEach(pair=>{
 const card=document.createElement("div");card.className="stat";
 const number=document.createElement("strong");number.textContent=String(pair[1]);
 const label=document.createElement("span");label.textContent=pair[0];
 card.append(number,label);$("stats").append(card);
});
[
 ["Project manifest",data.checks.manifest],
 ["Compiler analysis",data.checks.compiler],
 ["Import graph",data.checks.module_graph],
 ["Source inventory",data.checks.inventory],
 ["Execution policy","not-run"]
].forEach(pair=>{
 const row=document.createElement("div");row.className="stage";
 const name=document.createElement("span");name.className="name";name.textContent=pair[0];
 const state=document.createElement("span");state.className="state "+(pair[1]==="passed"||pair[1]==="valid"||pair[1]==="complete"?"pass":pair[1]==="failed"||pair[1]==="invalid"?"fail":"warn");
 state.textContent=String(pair[1]||"unknown").replaceAll("-"," ");
 row.append(name,state);$("pipeline").append(row);
});
const modules=data.modules||[],edges=data.edges||[];
function renderDetail(item){
 const box=$("module-details");box.replaceChildren();
 const title=document.createElement("h4");title.textContent=item.path;box.append(title);
 const metadata=document.createElement("p");metadata.textContent="SHA-256 "+(item.source_sha256||"unavailable")+" · "+(item.size_bytes||0)+" bytes";box.append(metadata);
 const imports=document.createElement("p");imports.textContent="Imports: "+((item.imports||[]).join(", ")||"none");box.append(imports);
 const exports=(item.exports||[]).map(x=>x.name+" · "+x.kind);
 const exp=document.createElement("p");exp.textContent="Exports: "+(exports.join(", ")||"none");box.append(exp);
 (item.diagnostics||[]).forEach(d=>{const line=document.createElement("p");line.textContent=(d.code||"diagnostic")+" — "+(d.message||"");box.append(line);});
}
function drawGraph(){
 const svg=$("graph");svg.replaceChildren();
 if(!modules.length){const empty=document.createElement("div");empty.className="empty";empty.textContent="No module graph is configured yet. Add a project entry point to connect source modules.";svg.parentElement.append(empty);return;}
 const columns=3,nodeW=260,nodeH=68,gapX=32,gapY=25,margin=22;
 const rowCount=Math.ceil(modules.length/columns);
 const width=margin*2+columns*nodeW+(columns-1)*gapX;
 const height=margin*2+rowCount*nodeH+(rowCount-1)*gapY;
 svg.setAttribute("viewBox","0 0 "+width+" "+height);svg.setAttribute("width",String(width));svg.setAttribute("height",String(height));
 const positions=new Map();
 modules.forEach((item,i)=>positions.set(item.path,{x:margin+(i%columns)*(nodeW+gapX),y:margin+Math.floor(i/columns)*(nodeH+gapY)}));
 edges.forEach(edge=>{
  const a=positions.get(edge.from),b=positions.get(edge.to);if(!a||!b)return;
  const path=document.createElementNS("http://www.w3.org/2000/svg","path");
  const startX=a.x+nodeW,startY=a.y+nodeH/2,endX=b.x,endY=b.y+nodeH/2;
  const bend=Math.max(25,Math.abs(endX-startX)/2);
  path.setAttribute("d","M "+startX+" "+startY+" C "+(startX+bend)+" "+startY+", "+(endX-bend)+" "+endY+", "+endX+" "+endY);
  path.setAttribute("class","edge");svg.append(path);
 });
 modules.forEach(item=>{
  const pos=positions.get(item.path),group=document.createElementNS("http://www.w3.org/2000/svg","g");
  group.setAttribute("class","node "+(item.ok?"pass":"fail"));group.setAttribute("tabindex","0");group.setAttribute("role","button");
  const rect=document.createElementNS("http://www.w3.org/2000/svg","rect");
  rect.setAttribute("x",pos.x);rect.setAttribute("y",pos.y);rect.setAttribute("width",nodeW);rect.setAttribute("height",nodeH);
  const name=document.createElementNS("http://www.w3.org/2000/svg","text");
  name.setAttribute("x",pos.x+12);name.setAttribute("y",pos.y+27);name.textContent=item.path.length>34?item.path.slice(0,31)+"…":item.path;
  const meta=document.createElementNS("http://www.w3.org/2000/svg","text");
  meta.setAttribute("class","sub");meta.setAttribute("x",pos.x+12);meta.setAttribute("y",pos.y+48);
  meta.textContent=(item.ok?"CHECKED":"ISSUES")+" · "+(item.imports||[]).length+" IMPORT(S)";
  group.append(rect,name,meta);
  const choose=()=>{svg.querySelectorAll(".node").forEach(node=>node.classList.remove("selected"));group.classList.add("selected");renderDetail(item);};
  group.addEventListener("click",choose);group.addEventListener("keydown",event=>{if(event.key==="Enter"||event.key===" "){event.preventDefault();choose();}});
  svg.append(group);
 });
}
function renderList(containerId,items,searchId,labelField,detail){
 const container=$(containerId),input=$(searchId);
 function draw(){
  container.replaceChildren();
  const query=input.value.trim().toLowerCase();
  const filtered=items.filter(item=>(item[labelField]||"").toLowerCase().includes(query));
  if(!filtered.length){const empty=document.createElement("div");empty.className="empty";empty.textContent="No matching files";container.append(empty);return;}
  filtered.forEach(item=>{
   const button=document.createElement("button");button.className="item";button.type="button";
   const code=document.createElement("code");code.textContent=item[labelField];
   const small=document.createElement("small");small.textContent=item.size_bytes+" B";
   button.append(code,small);button.addEventListener("click",()=>detail(item));container.append(button);
  });
 }
 input.addEventListener("input",draw);draw();
}
drawGraph();
renderList("module-list",modules,"module-search","path",renderDetail);
renderList("source-list",data.sources||[],"source-search","path",item=>{
 const box=$("module-details");box.replaceChildren();
 const title=document.createElement("h4");title.textContent=item.path;box.append(title);
 const p=document.createElement("p");p.textContent="SHA-256 "+item.sha256+" · "+item.size_bytes+" bytes";box.append(p);
});
const diagnosticBox=$("diagnostics");
const allDiagnostics=(data.diagnostics||[]).concat((data.warnings||[]).map(item=>Object.assign({warning:true},item)));
if(!allDiagnostics.length){const p=document.createElement("p");p.className="empty";p.textContent="No diagnostics or inventory warnings.";diagnosticBox.append(p);}
allDiagnostics.forEach(item=>{
 const row=document.createElement("div");row.className="diagnostic"+(item.warning||item.severity==="warning"?" warning":"");
 const code=document.createElement("code");code.textContent=item.code||"NOTICE";
 const message=document.createElement("span");message.textContent=item.message||"";
 row.append(code,message);diagnosticBox.append(row);
});
})();
</script>
</body>
</html>
"""
    return template.replace("__NEXUS_DATA__", payload)


def _atomic_write(path: Path, content: bytes) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary_name = None
    try:
        with tempfile.NamedTemporaryFile(
            mode="wb",
            prefix="." + path.name + ".",
            suffix=".tmp",
            dir=path.parent,
            delete=False,
        ) as stream:
            temporary_name = stream.name
            stream.write(content)
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary_name, path)
    except OSError:
        if temporary_name:
            try:
                Path(temporary_name).unlink(missing_ok=True)
            except OSError:
                pass
        raise


def write_artifacts(report: dict[str, Any], output_dir: str | Path) -> dict[str, str]:
    output = Path(output_dir).expanduser()
    if output.exists() and output.is_symlink():
        raise NexusError("artifact output directory must not be a symbolic link")
    output.mkdir(parents=True, exist_ok=True)
    graph = {
        "schema": GRAPH_SCHEMA,
        "entrypoints": report["project"]["entrypoints"],
        "modules": report["modules"],
        "edges": report["edges"],
        "graph_sha256": report["provenance"]["graph_sha256"],
    }
    report_path = output / "reaper-nexus.json"
    graph_path = output / "module-graph.json"
    html_path = output / "index.html"
    _atomic_write(report_path, (json.dumps(report, ensure_ascii=False, sort_keys=True, indent=2) + "\n").encode("utf-8"))
    _atomic_write(graph_path, (json.dumps(graph, ensure_ascii=False, sort_keys=True, indent=2) + "\n").encode("utf-8"))
    _atomic_write(html_path, render_dashboard(report).encode("utf-8"))
    return {
        "report": str(report_path.resolve()),
        "graph": str(graph_path.resolve()),
        "dashboard": str(html_path.resolve()),
    }


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="reaper nexus",
        description="Assemble a deterministic, non-executing Reaper project snapshot and offline dashboard.",
    )
    parser.add_argument(
        "target", nargs="?", type=Path, default=Path("."),
        help="workspace directory, supported source file, or project manifest",
    )
    parser.add_argument(
        "--out", type=Path,
        help="artifact directory (default: <workspace>/build/reaper-nexus)",
    )
    parser.add_argument("--json", action="store_true", help="print the complete report as JSON")
    return parser


def main(argv: list[str] | None = None) -> int:
    args = build_parser().parse_args(argv)
    try:
        report = build_nexus_report(args.target)
        root = args.target.resolve().parent if args.target.is_file() else args.target.resolve()
        output = args.out or (root / "build" / "reaper-nexus")
        artifacts = write_artifacts(report, output)
    except (NexusError, OSError, UnicodeError, ValueError, RuntimeError) as error:
        print(f"reaper nexus: {error}", file=sys.stderr)
        return 2

    if args.json:
        print(json.dumps(
            {"report": report, "artifacts": artifacts},
            ensure_ascii=False,
            sort_keys=True,
            indent=2,
        ))
    else:
        summary = report["summary"]
        print("Reaper Nexus — " + report["project"]["name"])
        print(
            f"Status: {report['status']} | "
            f"{summary['sources']} source file(s) | "
            f"{summary['modules']} module(s) | "
            f"{summary['edges']} connection(s)"
        )
        print("Execution: not performed")
        print("Dashboard: " + artifacts["dashboard"])
        print("Report:    " + artifacts["report"])
        print("Graph:     " + artifacts["graph"])
        for item in report["diagnostics"]:
            print("ERROR: " + item["message"], file=sys.stderr)
        for item in report["warnings"]:
            print("WARN: " + item["message"], file=sys.stderr)
    return 0 if report["ok"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
