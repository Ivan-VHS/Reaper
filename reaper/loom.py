"""Reaper Loom: deterministic workspace atlas over checked Reaper projects."""

from __future__ import annotations

import argparse
import hashlib
import html
import json
import os
import re
import sys
import tempfile
from pathlib import Path, PurePosixPath
from typing import Any

from .project_cli import ProjectCheckError, check_project

WORKSPACE_SCHEMA = "reaper.loom-workspace/v1"
REPORT_SCHEMA = "reaper.loom-report/v1"
_MAX_MANIFEST_BYTES = 256 * 1024
_PROJECT_ID = re.compile(r"^[a-z0-9](?:[a-z0-9._-]{0,62}[a-z0-9])?$")
_DEFAULT_LIMITS = {
    "max_projects": 16,
    "max_total_modules": 2048,
    "max_total_source_bytes": 64_000_000,
}
_LIMIT_BOUNDS = {
    "max_projects": (1, 32),
    "max_total_modules": (1, 4096),
    "max_total_source_bytes": (1, 256_000_000),
}


class LoomError(ValueError):
    """A workspace manifest, graph or artifact path is invalid."""


def _unique_object(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
    result: dict[str, Any] = {}
    for key, value in pairs:
        if key in result:
            raise LoomError(f"duplicate JSON key: {key}")
        result[key] = value
    return result


def _reject_constant(value: str) -> None:
    raise LoomError(f"non-finite JSON number is not allowed: {value}")


def _read_json(path: Path) -> dict[str, Any]:
    try:
        raw = path.read_bytes()
    except OSError as error:
        raise LoomError(f"cannot read {path}: {error}") from error
    if len(raw) > _MAX_MANIFEST_BYTES:
        raise LoomError(f"manifest exceeds the {_MAX_MANIFEST_BYTES}-byte limit")
    try:
        value = json.loads(
            raw.decode("utf-8"),
            object_pairs_hook=_unique_object,
            parse_constant=_reject_constant,
        )
    except (UnicodeError, json.JSONDecodeError) as error:
        raise LoomError(f"manifest is not valid UTF-8 JSON: {error}") from error
    if not isinstance(value, dict):
        raise LoomError("manifest root must be a JSON object")
    return value


def _inside(path: Path, root: Path) -> bool:
    try:
        path.relative_to(root)
    except ValueError:
        return False
    return True


def _relative_file(root: Path, value: Any, label: str) -> Path:
    if (
        not isinstance(value, str)
        or not value
        or "\\" in value
        or "\x00" in value
    ):
        raise LoomError(f"{label} must be a normalized workspace-relative path")
    relative = PurePosixPath(value)
    if (
        relative.is_absolute()
        or relative.as_posix() != value
        or any(part in {"", ".", ".."} for part in relative.parts)
    ):
        raise LoomError(f"{label} must stay inside the workspace: {value!r}")

    candidate = root
    for part in relative.parts:
        candidate = candidate / part
        if candidate.is_symlink():
            raise LoomError(f"{label} must not traverse symbolic links: {value!r}")
    try:
        resolved = candidate.resolve(strict=True)
    except OSError as error:
        raise LoomError(f"cannot resolve {label} {value!r}: {error}") from error
    if not _inside(resolved, root) or not resolved.is_file():
        raise LoomError(f"{label} is not a regular file inside the workspace: {value!r}")
    return resolved


def _read_workspace(path: str | os.PathLike[str]) -> tuple[Path, dict[str, Any], list[dict[str, str]], dict[str, int]]:
    requested = Path(path).expanduser()
    if requested.is_symlink():
        raise LoomError("workspace manifest must not be a symbolic link")
    try:
        manifest_path = requested.resolve(strict=True)
    except OSError as error:
        raise LoomError(f"cannot resolve workspace manifest: {error}") from error
    if not manifest_path.is_file():
        raise LoomError("workspace manifest path must name a file")

    root = manifest_path.parent.resolve(strict=True)
    document = _read_json(manifest_path)
    allowed = {"schema", "name", "projects", "limits"}
    unknown = sorted(set(document) - allowed)
    if unknown:
        raise LoomError("unknown workspace field(s): " + ", ".join(unknown))
    if document.get("schema") != WORKSPACE_SCHEMA:
        raise LoomError(f"schema must be {WORKSPACE_SCHEMA!r}")

    name = document.get("name", root.name)
    if not isinstance(name, str) or not name.strip() or len(name) > 128:
        raise LoomError("workspace name must be non-empty text of at most 128 characters")

    limits_document = document.get("limits", {})
    if not isinstance(limits_document, dict):
        raise LoomError("limits must be a JSON object")
    unknown_limits = sorted(set(limits_document) - set(_DEFAULT_LIMITS))
    if unknown_limits:
        raise LoomError("unknown workspace limit(s): " + ", ".join(unknown_limits))
    limits = dict(_DEFAULT_LIMITS)
    for key, value in limits_document.items():
        if type(value) is not int:
            raise LoomError(f"limits.{key} must be an integer")
        minimum, maximum = _LIMIT_BOUNDS[key]
        if not minimum <= value <= maximum:
            raise LoomError(f"limits.{key} must be between {minimum} and {maximum}")
        limits[key] = value

    projects_document = document.get("projects")
    if not isinstance(projects_document, list) or not projects_document:
        raise LoomError("projects must be a non-empty array")
    if len(projects_document) > limits["max_projects"]:
        raise LoomError("projects exceeds limits.max_projects")

    projects: list[dict[str, str]] = []
    seen_ids: set[str] = set()
    seen_manifests: set[str] = set()
    for index, item in enumerate(projects_document):
        if not isinstance(item, dict) or set(item) != {"id", "manifest"}:
            raise LoomError(f"projects[{index}] must contain exactly id and manifest")
        project_id = item["id"]
        if not isinstance(project_id, str) or not _PROJECT_ID.fullmatch(project_id):
            raise LoomError(f"projects[{index}].id is not a valid stable project identifier")
        if project_id in seen_ids:
            raise LoomError(f"duplicate project id: {project_id}")
        manifest = _relative_file(root, item["manifest"], f"projects[{index}].manifest")
        relative_manifest = manifest.relative_to(root).as_posix()
        if relative_manifest in seen_manifests:
            raise LoomError(f"project manifest is listed more than once: {relative_manifest}")
        if manifest.suffix.casefold() != ".json":
            raise LoomError(f"project manifest must be a JSON file: {relative_manifest}")
        seen_ids.add(project_id)
        seen_manifests.add(relative_manifest)
        projects.append({"id": project_id, "manifest": relative_manifest})

    document["name"] = name.strip()
    return root, document, projects, limits


def _module_node_id(project_id: str, path: str) -> str:
    if path.startswith("reaper-stdlib/"):
        return "stdlib:" + path[len("reaper-stdlib/"):]
    return "module:" + project_id + ":" + path


def build_workspace(workspace_manifest: str | os.PathLike[str]) -> dict[str, Any]:
    """Check all listed projects and compose one deterministic module atlas.

    The existing project checker remains the authority for parsing, type
    analysis, import closure, effect policy and per-project resource limits.
    Loom only composes those verified reports; it never executes source code.
    """
    root, document, project_specs, limits = _read_workspace(workspace_manifest)
    stdlib_root = (Path(__file__).resolve().parent / "stdlib").resolve()
    projects: list[dict[str, Any]] = []
    nodes: dict[str, dict[str, Any]] = {}
    edges: set[tuple[str, str, str]] = set()
    errors: list[str] = []
    total_bytes = 0
    scan_stopped = False

    for spec in project_specs:
        project_id = spec["id"]
        manifest_path = root / PurePosixPath(spec["manifest"])
        if scan_stopped:
            project_report = {
                "id": project_id,
                "name": project_id,
                "manifest": spec["manifest"],
                "ok": False,
                "scan_state": "not-scanned-limit",
                "entrypoints": [],
                "module_count": 0,
                "total_source_bytes": 0,
                "effect_closure": [],
                "denied_effects": [],
                "graph_sha256": None,
                "errors": ["workspace resource limit reached before this project was scanned"],
            }
            projects.append(project_report)
            errors.extend(f"{project_id}: {item}" for item in project_report["errors"])
            continue

        try:
            checked = check_project(manifest_path)
            project_name = str(checked.get("project") or project_id)
            project_ok = bool(checked.get("ok"))
            project_errors = [str(item) for item in checked.get("errors", [])]
            project_report = {
                "id": project_id,
                "name": project_name,
                "manifest": spec["manifest"],
                "ok": project_ok,
                "scan_state": "checked",
                "entrypoints": checked.get("entrypoints", []),
                "module_count": int(checked.get("module_count", 0)),
                "total_source_bytes": int(checked.get("total_source_bytes", 0)),
                "effect_closure": sorted(checked.get("effect_closure", [])),
                "denied_effects": sorted(checked.get("denied_effects", [])),
                "graph_sha256": checked.get("graph_sha256"),
                "errors": project_errors,
            }
            if not project_ok:
                errors.extend(f"{project_id}: {item}" for item in project_errors)

            module_records = checked.get("modules", {})
            module_ids: dict[str, str] = {}
            entrypoints = {
                item.get("entrypoint")
                for item in project_report["entrypoints"]
                if isinstance(item, dict)
            }
            for relative_path, record in sorted(module_records.items()):
                if not isinstance(relative_path, str) or not isinstance(record, dict):
                    continue
                node_id = _module_node_id(project_id, relative_path)
                module_ids[relative_path] = node_id
                is_stdlib = relative_path.startswith("reaper-stdlib/")
                node = {
                    "id": node_id,
                    "kind": "module",
                    "project_id": "@stdlib" if is_stdlib else project_id,
                    "path": relative_path,
                    "label": Path(relative_path).name,
                    "ok": bool(record.get("ok", False)),
                    "entrypoint": relative_path in entrypoints,
                    "source_sha256": record.get("source_sha256"),
                    "size_bytes": int(record.get("size_bytes", 0)),
                    "local_effects": sorted(record.get("local_effects", [])),
                    "import_count": len(record.get("imports", [])),
                }
                previous = nodes.get(node_id)
                if previous is not None and previous != node:
                    errors.append(f"shared module identity changed during scan: {relative_path}")
                nodes[node_id] = node

            project_node_id = "project:" + project_id
            nodes[project_node_id] = {
                "id": project_node_id,
                "kind": "project",
                "project_id": project_id,
                "path": spec["manifest"],
                "label": project_name,
                "ok": project_ok,
                "entrypoint_count": len(project_report["entrypoints"]),
                "module_count": project_report["module_count"],
            }

            for entry in project_report["entrypoints"]:
                if not isinstance(entry, dict):
                    continue
                relative_entry = entry.get("entrypoint")
                if isinstance(relative_entry, str):
                    target_id = _module_node_id(project_id, relative_entry)
                    if target_id in nodes:
                        edges.add((project_node_id, target_id, "entrypoint"))

            for relative_path, record in sorted(module_records.items()):
                if not isinstance(relative_path, str) or not isinstance(record, dict):
                    continue
                source_id = _module_node_id(project_id, relative_path)
                for imported_path in record.get("imports", []):
                    if not isinstance(imported_path, str):
                        continue
                    imported = Path(imported_path).resolve()
                    if _inside(imported, root):
                        target_relative = imported.relative_to(manifest_path.parent.resolve()).as_posix()
                        target_id = _module_node_id(project_id, target_relative)
                    elif _inside(imported, stdlib_root):
                        target_relative = "reaper-stdlib/" + imported.relative_to(stdlib_root).as_posix()
                        target_id = _module_node_id(project_id, target_relative)
                    else:
                        continue
                    if source_id in nodes and target_id in nodes:
                        edges.add((source_id, target_id, "import"))

            total_bytes = sum(
                item["size_bytes"] for item in nodes.values()
                if item["kind"] == "module" and item["project_id"] != "@stdlib"
            ) + sum(
                item["size_bytes"] for item in nodes.values()
                if item["kind"] == "module" and item["project_id"] == "@stdlib"
            )
        except (ProjectCheckError, OSError, UnicodeError, ValueError, TypeError) as error:
            message = f"{type(error).__name__}: {error}"
            project_report = {
                "id": project_id,
                "name": project_id,
                "manifest": spec["manifest"],
                "ok": False,
                "scan_state": "failed",
                "entrypoints": [],
                "module_count": 0,
                "total_source_bytes": 0,
                "effect_closure": [],
                "denied_effects": [],
                "graph_sha256": None,
                "errors": [message],
            }
            errors.append(f"{project_id}: {message}")
            nodes["project:" + project_id] = {
                "id": "project:" + project_id,
                "kind": "project",
                "project_id": project_id,
                "path": spec["manifest"],
                "label": project_id,
                "ok": False,
                "entrypoint_count": 0,
                "module_count": 0,
            }

        projects.append(project_report)
        unique_module_count = sum(1 for item in nodes.values() if item["kind"] == "module")
        unique_source_bytes = sum(
            item["size_bytes"] for item in nodes.values() if item["kind"] == "module"
        )
        if unique_module_count > limits["max_total_modules"]:
            errors.append(
                f"workspace module graph has {unique_module_count} modules; "
                f"limit is {limits['max_total_modules']}"
            )
            scan_stopped = True
        if unique_source_bytes > limits["max_total_source_bytes"]:
            errors.append(
                f"workspace source closure has {unique_source_bytes} bytes; "
                f"limit is {limits['max_total_source_bytes']}"
            )
            scan_stopped = True

    ordered_nodes = sorted(nodes.values(), key=lambda item: (item["kind"], item["project_id"], item["path"], item["id"]))
    ordered_edges = [
        {"from": source, "to": target, "kind": kind}
        for source, target, kind in sorted(edges)
    ]
    summary = {
        "project_count": len(projects),
        "passed_projects": sum(1 for item in projects if item["ok"]),
        "failed_projects": sum(1 for item in projects if not item["ok"]),
        "module_count": sum(1 for item in ordered_nodes if item["kind"] == "module"),
        "edge_count": len(ordered_edges),
        "total_source_bytes": sum(item["size_bytes"] for item in ordered_nodes if item["kind"] == "module"),
    }
    graph_payload = {
        "schema": REPORT_SCHEMA,
        "workspace": document["name"],
        "projects": projects,
        "nodes": ordered_nodes,
        "edges": ordered_edges,
        "summary": summary,
        "errors": errors,
    }
    graph_digest = hashlib.sha256(
        json.dumps(graph_payload, ensure_ascii=False, sort_keys=True, separators=(",", ":")).encode("utf-8")
    ).hexdigest()
    return {
        **graph_payload,
        "ok": not errors and summary["failed_projects"] == 0,
        "graph_sha256": graph_digest,
    }


def render_dashboard(report: dict[str, Any]) -> str:
    """Render a self-contained, offline HTML dashboard from a Loom report."""
    if report.get("schema") != REPORT_SCHEMA:
        raise LoomError(f"report schema must be {REPORT_SCHEMA!r}")
    payload = json.dumps(report, ensure_ascii=False, sort_keys=True)
    payload = (
        payload.replace("&", "\\u0026")
        .replace("<", "\\u003c")
        .replace(">", "\\u003e")
        .replace("\u2028", "\\u2028")
        .replace("\u2029", "\\u2029")
    )
    return _DASHBOARD.replace("__LOOM_DATA__", payload)


def _atomic_write(path: Path, content: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    if path.is_symlink():
        raise LoomError(f"refusing to replace a symbolic link: {path}")
    if path.exists() and not path.is_file():
        raise LoomError(f"artifact destination is not a regular file: {path}")
    temporary_name: str | None = None
    try:
        with tempfile.NamedTemporaryFile(
            "w",
            encoding="utf-8",
            newline="\n",
            dir=path.parent,
            prefix="." + path.name + ".",
            suffix=".tmp",
            delete=False,
        ) as stream:
            temporary_name = stream.name
            stream.write(content)
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary_name, path)
    except OSError as error:
        raise LoomError(f"cannot write artifact {path}: {error}") from error
    finally:
        if temporary_name and os.path.exists(temporary_name):
            try:
                os.unlink(temporary_name)
            except OSError:
                pass


def write_artifacts(report: dict[str, Any], output_dir: str | os.PathLike[str]) -> tuple[Path, Path]:
    destination = Path(output_dir).expanduser()
    json_path = destination / "report.json"
    html_path = destination / "index.html"
    json_text = json.dumps(report, ensure_ascii=False, indent=2, sort_keys=True) + "\n"
    _atomic_write(json_path, json_text)
    _atomic_write(html_path, render_dashboard(report))
    return json_path, html_path


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="reaper loom",
        description="Compose checked Reaper projects into one deterministic workspace atlas.",
    )
    commands = parser.add_subparsers(dest="command", required=True)
    build = commands.add_parser("build", help="check projects and generate JSON plus offline HTML")
    build.add_argument("manifest", type=Path, help="path to reaper.loom.json")
    build.add_argument(
        "--out-dir",
        type=Path,
        help="artifact directory (default: reaper-loom beside the workspace manifest)",
    )
    args = parser.parse_args(argv)

    try:
        report = build_workspace(args.manifest)
        output_dir = args.out_dir or (args.manifest.expanduser().resolve().parent / "reaper-loom")
        json_path, html_path = write_artifacts(report, output_dir)
    except (LoomError, OSError, ValueError) as error:
        print(f"reaper loom: {error}", file=sys.stderr)
        return 2

    state = "PASS" if report["ok"] else "FAIL"
    summary = report["summary"]
    print(
        f"{report['workspace']}: {summary['project_count']} project(s), "
        f"{summary['module_count']} module(s), {summary['edge_count']} edge(s)"
    )
    print(f"JSON: {json_path}")
    print(f"HTML: {html_path}")
    print(f"Graph SHA-256: {report['graph_sha256']}")
    print(f"REAPER_LOOM_V1:{state}")
    return 0 if report["ok"] else 1


_DASHBOARD = r"""<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="color-scheme" content="dark">
<title>Reaper Loom — Workspace Atlas</title>
<style>
:root{color-scheme:dark;--bg:#090909;--panel:#111;--panel2:#171717;--line:#303030;--ink:#f4f4ef;--muted:#96968e;--accent:#f4d21f;--good:#b8df9a;--bad:#ff9c87}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--ink);font:14px/1.5 Inter,Segoe UI,Arial,sans-serif}
header{padding:34px clamp(18px,4vw,64px) 26px;border-bottom:1px solid var(--line);background:linear-gradient(135deg,#141414,#090909 70%)}
.eyebrow{font-size:11px;letter-spacing:.22em;text-transform:uppercase;color:var(--accent);font-weight:800}
h1{font-size:clamp(32px,5vw,58px);line-height:1;margin:12px 0 10px;letter-spacing:-.055em}
.sub{color:var(--muted);max-width:780px}
.wrap{max-width:1440px;margin:auto;padding:24px clamp(14px,3vw,42px) 56px}
.metrics{display:grid;grid-template-columns:repeat(5,minmax(0,1fr));gap:10px;margin-bottom:24px}
.metric,.panel,.project-card{background:var(--panel);border:1px solid var(--line);border-radius:12px}
.metric{padding:14px 16px}.metric small{color:var(--muted);display:block;text-transform:uppercase;letter-spacing:.12em;font-size:10px}.metric strong{font-size:27px;letter-spacing:-.04em}
.toolbar{display:flex;gap:10px;flex-wrap:wrap;margin:20px 0}
input,select{background:#111;color:var(--ink);border:1px solid #444;border-radius:8px;padding:11px 13px;font:inherit}
input{flex:1;min-width:220px}select{min-width:160px}
.columns{display:grid;grid-template-columns:minmax(0,1.6fr) minmax(260px,.8fr);gap:16px}
.panel{padding:18px;min-width:0}.panel h2{font-size:15px;margin:0 0 13px;letter-spacing:.02em}
.panel-head{display:flex;justify-content:space-between;gap:12px;align-items:baseline}
.panel-head small{color:var(--muted)}
#graph{width:100%;height:580px;overflow:auto;background:#0b0b0b;border:1px solid #242424;border-radius:9px}
#graph svg{display:block;width:100%;min-width:740px}
.project-list{display:grid;gap:9px}
.project-card{padding:12px 13px}
.project-card .row{display:flex;justify-content:space-between;gap:12px;align-items:center}
.project-card strong{font-size:13px}.project-card small{display:block;color:var(--muted);overflow-wrap:anywhere}
.pill{font-size:10px;text-transform:uppercase;letter-spacing:.1em;padding:3px 7px;border-radius:99px;border:1px solid var(--line)}
.pass{color:var(--good)}.fail{color:var(--bad)}
.inspector{margin-top:15px;padding:14px;background:var(--panel2);border-radius:9px;border:1px solid #333;min-height:150px}
.inspector h3{margin:0 0 8px;font-size:14px}.inspector p{color:var(--muted);margin:5px 0;overflow-wrap:anywhere}.inspector code{color:var(--accent);font-size:11px;overflow-wrap:anywhere}
.module-list{margin-top:16px;display:grid;gap:6px;max-height:360px;overflow:auto}
.module-row{width:100%;text-align:left;background:#151515;color:var(--ink);border:1px solid #292929;border-radius:7px;padding:9px 11px;cursor:pointer}
.module-row:hover,.module-row:focus-visible{border-color:var(--accent);outline:none}
.module-row small{display:block;color:var(--muted);overflow-wrap:anywhere}
footer{margin-top:18px;color:var(--muted);font-size:11px;display:flex;justify-content:space-between;gap:12px;flex-wrap:wrap}
svg text{font-family:Inter,Segoe UI,Arial,sans-serif}.edge{fill:none;stroke:#64645c;stroke-width:1.5;opacity:.8}.project-node{fill:#191919;stroke:#777;stroke-width:1.2}.module-node{fill:#141414;stroke:#6e6e63;stroke-width:1.1;cursor:pointer}.module-node.entry{stroke:var(--accent);stroke-width:1.7}.module-node.failed{stroke:#c66f5d}.node-label{fill:#f4f4ef;font-size:12px}.node-meta{fill:#96968e;font-size:9px}.group-label{fill:var(--accent);font-size:10px;letter-spacing:2px;font-weight:700}
@media(max-width:900px){.metrics{grid-template-columns:repeat(2,minmax(0,1fr))}.columns{grid-template-columns:1fr}}
@media(max-width:480px){.metrics{grid-template-columns:1fr 1fr}.metric strong{font-size:22px}}
</style>
</head>
<body>
<header><div class="eyebrow">RPR / Workbench Systems</div><h1>Reaper Loom</h1><div class="sub">One workspace. Every project. A traceable map of source modules, entrypoints and imports — assembled from the existing Reaper project checker.</div></header>
<main class="wrap">
<section class="metrics" id="metrics"></section>
<div class="toolbar"><input id="search" type="search" placeholder="Search projects, modules or paths…" aria-label="Search modules"><select id="state"><option value="all">All project states</option><option value="pass">Passing projects</option><option value="fail">Projects with errors</option></select></div>
<div class="columns">
<section class="panel"><div class="panel-head"><h2>Workspace dependency map</h2><small id="graph-count"></small></div><div id="graph" role="img" aria-label="Project and module dependency map"></div><div class="module-list" id="module-list"></div></section>
<aside class="panel"><h2>Project registry</h2><div class="project-list" id="projects"></div><div class="inspector" id="inspector" aria-live="polite"><h3>Module inspector</h3><p>Select a module in the map or list to inspect its source identity, imports and local effects.</p></div><footer><span id="digest"></span><span>Offline artifact · No source execution</span></footer></aside>
</div>
</main>
<script id="loom-data" type="application/json">__LOOM_DATA__</script>
<script>
(function(){
"use strict";
const report=JSON.parse(document.getElementById("loom-data").textContent);
const byId=new Map(report.nodes.map(function(node){return [node.id,node];}));
const projectById=new Map(report.projects.map(function(project){return [project.id,project];}));
const search=document.getElementById("search");
const state=document.getElementById("state");
const projectRoot=document.getElementById("projects");
const moduleRoot=document.getElementById("module-list");
const graphRoot=document.getElementById("graph");
const inspector=document.getElementById("inspector");
function element(name,className,text){
 const item=document.createElement(name);
 if(className)item.className=className;
 if(text!==undefined)item.textContent=String(text);
 return item;
}
function metric(label,value){
 const box=element("div","metric");
 box.append(element("small","",label),element("strong","",value));
 return box;
}
function showNode(node){
 inspector.replaceChildren();
 inspector.append(element("h3","",node.path));
 inspector.append(element("p","", "Project: "+(node.project_id==="@stdlib"?"Reaper standard library":node.project_id)));
 inspector.append(element("p","", "Size: "+node.size_bytes+" bytes · Imports: "+node.import_count));
 inspector.append(element("p","", "Local effects: "+((node.local_effects||[]).join(", ")||"none")));
 inspector.append(element("p","", "Entrypoint: "+(node.entrypoint?"yes":"no")+" · Static check: "+(node.ok?"pass":"fail")));
 inspector.append(element("code","", "SHA-256 "+(node.source_sha256||"not available")));
}
function visibleProjects(){
 const mode=state.value;
 return report.projects.filter(function(project){
  return mode==="all"||(mode==="pass"&&project.ok)||(mode==="fail"&&!project.ok);
 });
}
function visibleModules(){
 const query=search.value.trim().toLowerCase();
 const allowed=new Set(visibleProjects().map(function(project){return project.id;}));
 return report.nodes.filter(function(node){
  if(node.kind!=="module")return false;
  if(node.project_id!=="@stdlib"&&!allowed.has(node.project_id))return false;
  if(!query)return true;
  const project=projectById.get(node.project_id);
  return (node.path+" "+node.label+" "+node.project_id+" "+(project?project.name:"")).toLowerCase().includes(query);
 });
}
function renderProjects(projects){
 projectRoot.replaceChildren();
 projects.forEach(function(project){
  const card=element("article","project-card");
  const top=element("div","row");
  top.append(element("strong","",project.name),element("span","pill "+(project.ok?"pass":"fail"),project.ok?"PASS":"FAIL"));
  card.append(top,element("small","",project.manifest));
  card.append(element("small","",project.module_count+" modules · "+project.entrypoints.length+" entrypoint(s) · "+project.total_source_bytes+" bytes"));
  if(project.errors.length)card.append(element("small","fail",project.errors[0]));
  projectRoot.append(card);
 });
 if(!projects.length)projectRoot.append(element("p","","No projects match this filter."));
}
function svgElement(name,attributes,text){
 const item=document.createElementNS("http://www.w3.org/2000/svg",name);
 Object.keys(attributes||{}).forEach(function(key){item.setAttribute(key,String(attributes[key]));});
 if(text!==undefined)item.textContent=String(text);
 return item;
}
function renderGraph(modules,projects){
 graphRoot.replaceChildren();
 const svg=svgElement("svg",{viewBox:"0 0 1100 600",role:"img","aria-label":"Reaper Loom source dependency graph"});
 const visibleIds=new Set(modules.map(function(node){return node.id;}));
 const groups=[];
 projects.forEach(function(project){
  const items=modules.filter(function(node){return node.project_id===project.id;});
  if(items.length)groups.push({id:project.id,label:project.name,items:items});
 });
 const shared=modules.filter(function(node){return node.project_id==="@stdlib";});
 if(shared.length)groups.push({id:"@stdlib",label:"Reaper standard library",items:shared});
 let y=28;
 const positions=new Map();
 groups.forEach(function(group){
  y+=24;
  svg.append(svgElement("text",{x:24,y:y-8,class:"group-label"},group.label.toUpperCase()));
  group.items.forEach(function(node){
   const top=y;
   positions.set(node.id,{x:320,y:top+17});
   y+=52;
  });
  y+=12;
 });
 const height=Math.max(600,y+24);
 svg.setAttribute("viewBox","0 0 1100 "+height);
 report.edges.filter(function(edge){return edge.kind==="import"&&visibleIds.has(edge.from)&&visibleIds.has(edge.to);}).forEach(function(edge){
  const source=positions.get(edge.from),target=positions.get(edge.to);
  if(!source||!target)return;
  const middle=820;
  svg.append(svgElement("path",{d:"M "+(source.x+350)+" "+source.y+" C "+middle+" "+source.y+", "+middle+" "+target.y+", "+target.x+" "+target.y,class:"edge"}));
 });
 groups.forEach(function(group){
  const first=group.items[0],last=group.items[group.items.length-1];
  if(group.id!=="@stdlib"){
   const py=(positions.get(first.id).y+positions.get(last.id).y)/2;
   svg.append(svgElement("rect",{x:24,y:py-18,width:220,height:36,rx:7,class:"project-node"}));
   svg.append(svgElement("text",{x:36,y:py+4,class:"node-label"},group.label));
   group.items.filter(function(node){return node.entrypoint;}).forEach(function(node){
    const pos=positions.get(node.id);
    svg.append(svgElement("path",{d:"M 244 "+py+" C 280 "+py+", 280 "+pos.y+", "+pos.x+" "+pos.y,class:"edge"}));
   });
  }
 });
 modules.forEach(function(node){
  const pos=positions.get(node.id);
  if(!pos)return;
  const classes="module-node"+(node.entrypoint?" entry":"")+(node.ok?"":" failed");
  const group=svgElement("g",{});
  group.append(svgElement("rect",{x:320,y:pos.y-17,width:700,height:36,rx:6,class:classes}));
  group.append(svgElement("text",{x:334,y:pos.y-1,class:"node-label"},node.path));
  group.append(svgElement("text",{x:334,y:pos.y+12,class:"node-meta"},(node.source_sha256||"").slice(0,16)+" · "+node.size_bytes+" bytes"));
  group.addEventListener("click",function(){showNode(node);});
  group.addEventListener("keydown",function(event){if(event.key==="Enter"||event.key===" "){event.preventDefault();showNode(node);}});
  group.setAttribute("tabindex","0");
  group.setAttribute("role","button");
  group.setAttribute("aria-label","Inspect "+node.path);
  svg.append(group);
 });
 graphRoot.append(svg);
 document.getElementById("graph-count").textContent=modules.length+" visible modules";
}
function renderModules(modules){
 moduleRoot.replaceChildren();
 modules.forEach(function(node){
  const button=element("button","module-row");
  button.type="button";
  button.append(element("span","",node.label+(node.entrypoint?"  ·  ENTRY":"")));
  button.append(element("small","",node.project_id+" / "+node.path));
  button.addEventListener("click",function(){showNode(node);});
  moduleRoot.append(button);
 });
 if(!modules.length)moduleRoot.append(element("p","","No modules match this search."));
}
function render(){
 const projects=visibleProjects();
 const modules=visibleModules();
 renderProjects(projects);
 renderModules(modules);
 renderGraph(modules,projects);
}
const summary=report.summary;
document.getElementById("metrics").append(
 metric("Projects",summary.project_count),
 metric("Passing",summary.passed_projects),
 metric("Modules",summary.module_count),
 metric("Connections",summary.edge_count),
 metric("Source bytes",summary.total_source_bytes)
);
document.getElementById("digest").textContent="Graph SHA-256 · "+report.graph_sha256;
if(!report.ok)document.querySelector("header .sub").textContent+="  Workspace checks report one or more failures; inspect project cards for details.";
search.addEventListener("input",render);
state.addEventListener("change",render);
render();
})();
</script>
</body>
</html>
"""