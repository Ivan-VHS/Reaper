"""Evidence-backed project assembly for multi-file Reaper workspaces.

Project Loom composes the existing language project checker and package lock
verifier into one bounded, read-only project map. It never executes project
source or launches a native compiler backend/build, and never guesses that
missing evidence is successful.
"""
from __future__ import annotations

import html
import json
import os
from pathlib import Path
import tempfile
from typing import Any

from .package_manager import PackageError, verify_project
from .project_cli import ProjectCheckError, check_project

LOOM_SCHEMA = "reaper.project-loom/v1"
LANGUAGE_MANIFEST = "reaper.project.json"
PACKAGE_MANIFEST = "reaper.package.json"
PACKAGE_LOCK = "reaper.lock.json"
SOURCE_EXTENSIONS = {".rpr", ".rflow", ".most", ".most-uk", ".rclass", ".ka"}
IGNORED_DIRECTORIES = {
    ".git", ".hg", ".svn", ".venv", "venv", "__pycache__", ".pytest_cache",
    ".mypy_cache", ".ruff_cache", "node_modules", "build", "dist", ".tox",
    ".reaper",
}
MAX_INVENTORY_FILES = 50_000
MAX_SOURCE_FILES = 20_000


class ProjectLoomError(ValueError):
    """A project root or bounded inventory is invalid."""


def _project_root(value: str | os.PathLike[str]) -> Path:
    supplied = Path(value).expanduser()
    try:
        if supplied.is_symlink():
            raise ProjectLoomError("project root may not be a symbolic link")
        root = supplied.resolve(strict=True)
    except OSError as error:
        raise ProjectLoomError(f"cannot resolve project root: {error}") from error
    if not root.is_dir():
        raise ProjectLoomError(f"project root is not a directory: {root}")
    return root


def _inventory(root: Path) -> dict[str, Any]:
    files: list[str] = []
    source_files: list[dict[str, Any]] = []
    documentation: list[str] = []
    tests: list[str] = []
    workflows: list[str] = []
    build_files: list[str] = []

    for current, directories, filenames in os.walk(root, topdown=True, followlinks=False):
        current_path = Path(current)
        directories[:] = sorted(
            name for name in directories
            if name not in IGNORED_DIRECTORIES
            and not (current_path / name).is_symlink()
        )
        for name in sorted(filenames):
            path = current_path / name
            if path.is_symlink() or not path.is_file():
                continue
            relative = path.relative_to(root).as_posix()
            files.append(relative)
            if len(files) > MAX_INVENTORY_FILES:
                raise ProjectLoomError(
                    f"project inventory exceeds the {MAX_INVENTORY_FILES}-file limit"
                )

            suffix = path.suffix.casefold()
            if suffix in SOURCE_EXTENSIONS:
                source_files.append({
                    "path": relative,
                    "bytes": path.stat().st_size,
                })
                if len(source_files) > MAX_SOURCE_FILES:
                    raise ProjectLoomError(
                        f"project contains more than {MAX_SOURCE_FILES} Reaper source files"
                    )

            first = relative.split("/", 1)[0]
            if (
                name.casefold().startswith("readme")
                or (first == "docs" and suffix in {".md", ".rst", ".txt"})
            ):
                documentation.append(relative)
            if (
                first in {"tests", "test"}
                or name.startswith("test_")
                or name.endswith("_test.rpr")
            ):
                tests.append(relative)
            if relative.startswith(".github/workflows/") and suffix in {".yml", ".yaml"}:
                workflows.append(relative)
            if relative in {
                "pyproject.toml", "CMakeLists.txt", "Makefile", "makefile",
                "build.ninja", "meson.build", "Cargo.toml",
            }:
                build_files.append(relative)

    files.sort()
    source_files.sort(key=lambda item: item["path"])
    documentation.sort()
    tests.sort()
    workflows.sort()
    build_files.sort()

    by_extension: dict[str, int] = {}
    for relative in files:
        extension = Path(relative).suffix.casefold() or "[no extension]"
        by_extension[extension] = by_extension.get(extension, 0) + 1

    return {
        "file_count": len(files),
        "by_extension": dict(sorted(by_extension.items())),
        "source_files": source_files,
        "documentation_files": documentation,
        "test_files": tests,
        "workflow_files": workflows,
        "build_files": build_files,
    }


def _language_project(root: Path) -> dict[str, Any]:
    manifest = root / LANGUAGE_MANIFEST
    if not manifest.exists() and not manifest.is_symlink():
        return {
            "status": "not_configured",
            "manifest": LANGUAGE_MANIFEST,
            "entrypoints": [],
            "module_count": 0,
            "total_source_bytes": 0,
            "effect_closure": [],
            "graph_sha256": None,
            "module_graph": {"schema": "reaper.project-module-graph/v1", "nodes": [], "edges": []},
            "errors": [],
        }
    if manifest.is_symlink() or not manifest.is_file():
        return {
            "status": "invalid",
            "manifest": LANGUAGE_MANIFEST,
            "entrypoints": [],
            "module_count": 0,
            "total_source_bytes": 0,
            "effect_closure": [],
            "graph_sha256": None,
            "module_graph": {"schema": "reaper.project-module-graph/v1", "nodes": [], "edges": []},
            "errors": ["language project manifest must be a regular file"],
        }

    try:
        result = check_project(manifest)
    except (ProjectCheckError, OSError, UnicodeError, ValueError) as error:
        return {
            "status": "invalid",
            "manifest": LANGUAGE_MANIFEST,
            "entrypoints": [],
            "module_count": 0,
            "total_source_bytes": 0,
            "effect_closure": [],
            "graph_sha256": None,
            "module_graph": {"schema": "reaper.project-module-graph/v1", "nodes": [], "edges": []},
            "errors": [str(error)],
        }

    status = "verified" if result.get("ok") is True else "failed"
    return {
        "status": status,
        "manifest": LANGUAGE_MANIFEST,
        "entrypoints": result.get("entrypoints", []),
        "module_count": result.get("module_count", 0),
        "total_source_bytes": result.get("total_source_bytes", 0),
        "effect_closure": result.get("effect_closure", []),
        "graph_sha256": result.get("graph_sha256"),
        "module_graph": result.get(
            "module_graph",
            {"schema": "reaper.project-module-graph/v1", "nodes": [], "edges": []},
        ),
        "errors": result.get("errors", []),
    }


def _package_project(root: Path) -> dict[str, Any]:
    manifest = root / PACKAGE_MANIFEST
    lockfile = root / PACKAGE_LOCK
    if not manifest.exists() and not manifest.is_symlink():
        return {
            "status": "orphaned_lockfile" if lockfile.exists() else "not_configured",
            "manifest": PACKAGE_MANIFEST,
            "lockfile": PACKAGE_LOCK if lockfile.exists() else None,
            "name": None,
            "version": None,
            "tree_sha256": None,
            "dependency_count": 0,
            "error": "lockfile exists without a package manifest" if lockfile.exists() else None,
        }
    if manifest.is_symlink() or not manifest.is_file():
        return {
            "status": "invalid",
            "manifest": PACKAGE_MANIFEST,
            "lockfile": PACKAGE_LOCK if lockfile.exists() else None,
            "name": None,
            "version": None,
            "tree_sha256": None,
            "dependency_count": 0,
            "error": "package manifest must be a regular file",
        }
    if lockfile.is_symlink():
        return {
            "status": "invalid",
            "manifest": PACKAGE_MANIFEST,
            "lockfile": PACKAGE_LOCK,
            "name": None,
            "version": None,
            "tree_sha256": None,
            "dependency_count": 0,
            "error": "package lockfile must not be a symbolic link",
        }
    if not lockfile.is_file():
        return {
            "status": "unlocked",
            "manifest": PACKAGE_MANIFEST,
            "lockfile": None,
            "name": None,
            "version": None,
            "tree_sha256": None,
            "dependency_count": 0,
            "error": "package manifest exists but reaper.lock.json is missing",
        }

    try:
        project, lock, packages = verify_project(root)
    except (PackageError, OSError, UnicodeError, ValueError) as error:
        return {
            "status": "invalid",
            "manifest": PACKAGE_MANIFEST,
            "lockfile": PACKAGE_LOCK,
            "name": None,
            "version": None,
            "tree_sha256": None,
            "dependency_count": 0,
            "error": str(error),
        }

    return {
        "status": "verified",
        "manifest": PACKAGE_MANIFEST,
        "lockfile": PACKAGE_LOCK,
        "name": project.manifest["name"],
        "version": project.manifest["version"],
        "tree_sha256": project.tree_sha256,
        "lock_sha256": lock.get("lock_sha256"),
        "dependency_count": len(packages),
        "error": None,
    }


def build_project_loom(path: str | os.PathLike[str]) -> dict[str, Any]:
    """Build a deterministic, read-only assembly map for one project folder."""
    root = _project_root(path)
    inventory = _inventory(root)
    language = _language_project(root)
    package = _package_project(root)

    graph = language["module_graph"]
    graph_nodes = graph.get("nodes", []) if isinstance(graph, dict) else []
    graph_edges = graph.get("edges", []) if isinstance(graph, dict) else []
    reachable = {
        node.get("id")
        for node in graph_nodes
        if isinstance(node, dict) and isinstance(node.get("id"), str)
    }
    unreferenced = [
        item["path"]
        for item in inventory["source_files"]
        if item["path"] not in reachable
    ]

    documentation_count = len(inventory["documentation_files"])
    test_count = len(inventory["test_files"])
    workflow_count = len(inventory["workflow_files"])
    build_count = len(inventory["build_files"])

    evidence = {
        "documentation": {
            "status": "present" if documentation_count else "missing",
            "count": documentation_count,
            "files": inventory["documentation_files"][:100],
        },
        "tests": {
            "status": "present" if test_count else "missing",
            "count": test_count,
            "files": inventory["test_files"][:100],
        },
        "ci": {
            "status": "present" if workflow_count else "missing",
            "count": workflow_count,
            "files": inventory["workflow_files"][:100],
        },
        "build_configuration": {
            "status": "present" if build_count else "missing",
            "count": build_count,
            "files": inventory["build_files"],
        },
    }

    blockers: list[str] = []
    if language["status"] in {"failed", "invalid"}:
        blockers.extend(language["errors"] or ["language project check did not pass"])
    if package["status"] in {"invalid", "orphaned_lockfile"}:
        blockers.append(package["error"] or "package integrity check failed")
    attention: list[str] = []
    if package["status"] == "unlocked":
        attention.append(package["error"] or "package lockfile is missing")

    if blockers:
        state = "blocked"
    elif attention:
        state = "needs_attention"
    elif language["status"] == "verified":
        state = "verified"
    else:
        state = "inventory_only"

    name = language["entrypoints"] and root.name
    if language["status"] == "verified":
        try:
            manifest_data = json.loads((root / LANGUAGE_MANIFEST).read_text(encoding="utf-8"))
            name = manifest_data.get("name") or root.name
        except (OSError, UnicodeError, ValueError, AttributeError):
            name = root.name
    if not name and package["status"] == "verified":
        name = package["name"]
    if not name:
        name = root.name

    report = {
        "schema": LOOM_SCHEMA,
        "project": {
            "name": name,
            "root_name": root.name,
        },
        "state": state,
        "ok": state in {"verified", "inventory_only"},
        "language": language,
        "package": package,
        "inventory": inventory,
        "graph": {
            "schema": graph.get("schema", "reaper.project-module-graph/v1") if isinstance(graph, dict) else "reaper.project-module-graph/v1",
            "nodes": graph_nodes,
            "edges": graph_edges,
            "node_count": len(graph_nodes),
            "edge_count": len(graph_edges),
            "unreferenced_source_files": unreferenced,
        },
        "evidence": evidence,
        "blockers": blockers,
        "attention": attention,
        "principles": {
            "source_executed": False,
            "static_checker_invoked": language["status"] in {"verified", "failed"},
            "native_backend_invoked": False,
            "host_commands_invoked": False,
            "claims_require_evidence": True,
        },
    }
    return report


def _status_label(value: str) -> str:
    labels = {
        "verified": "Verified",
        "failed": "Failed",
        "invalid": "Invalid",
        "blocked": "Blocked",
        "needs_attention": "Needs attention",
        "inventory_only": "Inventory only",
        "not_configured": "Not configured",
        "orphaned_lockfile": "Orphaned lockfile",
        "unlocked": "Unlocked",
        "present": "Present",
        "missing": "Missing",
    }
    return labels.get(value, value.replace("_", " ").title())


def _graph_svg(graph: dict[str, Any]) -> str:
    nodes = [item for item in graph.get("nodes", []) if isinstance(item, dict) and isinstance(item.get("id"), str)]
    edges = [item for item in graph.get("edges", []) if isinstance(item, dict)]
    if not nodes:
        return '<p class="empty">No declared Reaper import graph. Source files remain inventoried below.</p>'
    if len(nodes) > 60:
        return '<p class="empty">Graph contains more than 60 modules. Use the module and import tables for the complete map.</p>'

    node_ids = {item["id"] for item in nodes}
    outgoing: dict[str, list[str]] = {key: [] for key in node_ids}
    for edge in edges:
        source, target = edge.get("source"), edge.get("target")
        if source in node_ids and target in node_ids:
            outgoing[source].append(target)

    roots = sorted(item["id"] for item in nodes if item.get("kind") == "entrypoint")
    levels: dict[str, int] = {key: 0 for key in roots}
    queue = list(roots)
    while queue:
        current = queue.pop(0)
        for target in sorted(outgoing.get(current, [])):
            next_level = levels[current] + 1
            if target not in levels or next_level < levels[target]:
                levels[target] = next_level
                queue.append(target)
    for key in sorted(node_ids):
        levels.setdefault(key, max(levels.values(), default=0) + 1)

    columns: dict[int, list[str]] = {}
    for key, level in levels.items():
        columns.setdefault(level, []).append(key)
    for values in columns.values():
        values.sort()

    width = max(columns, default=0) * 270 + 260
    height = max((len(values) for values in columns.values()), default=1) * 92 + 44
    positions: dict[str, tuple[int, int]] = {}
    for level, values in columns.items():
        for index, key in enumerate(values):
            positions[key] = (20 + level * 270, 20 + index * 92)

    parts = [
        f'<svg class="module-graph" viewBox="0 0 {width} {height}" role="img" aria-label="Reaper module dependency graph">',
        '<defs><marker id="loom-arrow" markerWidth="8" markerHeight="8" refX="7" refY="3" orient="auto"><path d="M0,0 L0,6 L8,3 z" fill="#d4d4d4"/></marker></defs>',
    ]
    for edge in edges:
        source, target = edge.get("source"), edge.get("target")
        if source not in positions or target not in positions:
            continue
        sx, sy = positions[source]
        tx, ty = positions[target]
        parts.append(
            f'<path class="edge" d="M {sx + 214} {sy + 29} C {sx + 246} {sy + 29}, {tx - 32} {ty + 29}, {tx - 8} {ty + 29}" marker-end="url(#loom-arrow)"/>'
        )
    for node in sorted(nodes, key=lambda item: (levels[item["id"]], item["id"])):
        x, y = positions[node["id"]]
        role = "entry" if node.get("kind") == "entrypoint" else "module"
        status = "good" if node.get("ok") is True else "bad"
        label = html.escape(node["id"])
        detail = f'{node.get("size_bytes", 0)} bytes · {len(node.get("local_effects", []))} local effect(s)'
        parts.append(
            f'<g class="node {role} {status}"><title>{label}</title>'
            f'<rect x="{x}" y="{y}" width="214" height="58" rx="8"/>'
            f'<text x="{x + 12}" y="{y + 23}" class="node-title">{label[:34]}</text>'
            f'<text x="{x + 12}" y="{y + 43}" class="node-detail">{html.escape(detail)}</text></g>'
        )
    parts.append("</svg>")
    return "".join(parts)


def render_project_loom_html(report: dict[str, Any]) -> str:
    """Render a self-contained, escaped HTML project map."""
    project = report.get("project", {})
    language = report.get("language", {})
    package = report.get("package", {})
    inventory = report.get("inventory", {})
    evidence = report.get("evidence", {})
    graph = report.get("graph", {})
    state = str(report.get("state", "unknown"))
    title = html.escape(str(project.get("name", "Reaper Project")))
    summary_items = [
        ("Source files", inventory.get("by_extension", {}).get(".rpr", 0)),
        ("Import nodes", graph.get("node_count", 0)),
        ("Import edges", graph.get("edge_count", 0)),
        ("Tests", evidence.get("tests", {}).get("count", 0)),
        ("Documents", evidence.get("documentation", {}).get("count", 0)),
    ]

    cards = "".join(
        f'<article class="metric"><span>{html.escape(label)}</span><strong>{html.escape(str(value))}</strong></article>'
        for label, value in summary_items
    )
    checks = []
    for label, item in [
        ("Language import graph", language),
        ("Package lock integrity", package),
        ("Documentation", evidence.get("documentation", {})),
        ("Tests", evidence.get("tests", {})),
        ("CI workflows", evidence.get("ci", {})),
        ("Build configuration", evidence.get("build_configuration", {})),
    ]:
        status = str(item.get("status", "unknown"))
        detail = item.get("error") or item.get("errors") or item.get("module_count")
        if isinstance(detail, list):
            detail = "; ".join(str(part) for part in detail)
        if detail is None:
            detail = item.get("count", "")
        checks.append(
            '<tr><th>' + html.escape(label) + '</th><td><span class="tag '
            + html.escape(status) + '">' + html.escape(_status_label(status))
            + '</span></td><td>' + html.escape(str(detail)) + '</td></tr>'
        )

    module_rows = []
    for node in graph.get("nodes", []):
        if not isinstance(node, dict):
            continue
        module_rows.append(
            '<tr><td><code>' + html.escape(str(node.get("id", ""))) + '</code></td><td>'
            + html.escape(_status_label("verified" if node.get("ok") else "failed"))
            + '</td><td>' + html.escape(", ".join(node.get("local_effects", [])))
            + '</td><td>' + html.escape(str(node.get("size_bytes", 0))) + '</td></tr>'
        )
    edge_rows = []
    for edge in graph.get("edges", []):
        if isinstance(edge, dict):
            edge_rows.append(
                '<tr><td><code>' + html.escape(str(edge.get("source", "")))
                + '</code></td><td>imports</td><td><code>'
                + html.escape(str(edge.get("target", ""))) + '</code></td></tr>'
            )

    unreferenced = graph.get("unreferenced_source_files", [])
    unreferenced_html = (
        '<ul>' + "".join(f'<li><code>{html.escape(str(path))}</code></li>' for path in unreferenced[:200]) + '</ul>'
        if unreferenced else '<p class="empty">Every inventoried Reaper source is part of the declared import closure, or no unreferenced source was found.</p>'
    )
    blocker_text = report.get("blockers", []) + report.get("attention", [])
    blocker_html = (
        '<section class="notice"><h2>Items requiring attention</h2><ul>'
        + "".join(f'<li>{html.escape(str(item))}</li>' for item in blocker_text)
        + '</ul></section>'
        if blocker_text else '<p class="quiet">No blocking issue was reported by the configured project checks.</p>'
    )
    graph_html = _graph_svg(graph)
    source_count = inventory.get("by_extension", {}).get(".rpr", 0)
    package_name = package.get("name") or "No package manifest"
    package_version = package.get("version") or "—"

    return f"""<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>{title} · Reaper Project Loom</title>
<style>
:root{{--bg:#08090a;--panel:#111315;--panel2:#171a1d;--line:#2b3034;--text:#f4f5f2;--muted:#9da4a8;--yellow:#ffe600;--green:#a5d6a7;--amber:#f2c66d;--red:#ff8d83}}
*{{box-sizing:border-box}}body{{margin:0;background:var(--bg);color:var(--text);font:14px/1.55 Segoe UI,Inter,Arial,sans-serif}}
main{{max-width:1440px;margin:0 auto;padding:36px 32px 72px}}
header{{display:flex;justify-content:space-between;gap:24px;align-items:flex-start;border-bottom:1px solid var(--line);padding-bottom:26px}}
.brand{{color:var(--yellow);font-size:11px;font-weight:800;letter-spacing:.18em;text-transform:uppercase}}
h1{{font-size:clamp(30px,4vw,52px);line-height:1.05;margin:12px 0 10px;letter-spacing:-.04em}}
.subtitle,.quiet,.empty{{color:var(--muted)}}.state{{border:1px solid var(--line);border-radius:999px;padding:7px 13px;font-size:12px;font-weight:800;white-space:nowrap}}
.state.verified{{color:var(--green);border-color:#45654a}}.state.blocked,.state.needs_attention{{color:var(--red);border-color:#70413c}}.state.inventory_only{{color:var(--amber);border-color:#66552f}}
.metrics{{display:grid;grid-template-columns:repeat(5,minmax(0,1fr));gap:12px;margin:22px 0 34px}}
.metric{{background:var(--panel);border:1px solid var(--line);padding:18px;border-radius:10px;min-width:0}}
.metric span{{display:block;color:var(--muted);font-size:11px;text-transform:uppercase;letter-spacing:.1em}}
.metric strong{{display:block;font-size:29px;letter-spacing:-.04em;margin-top:8px;font-variant-numeric:tabular-nums}}
section{{margin:30px 0}}h2{{font-size:17px;margin:0 0 13px;letter-spacing:-.02em}}
.panel{{background:var(--panel);border:1px solid var(--line);border-radius:12px;padding:20px;overflow:auto}}
.module-graph{{display:block;width:100%;height:auto;min-height:120px;max-height:900px}}
.edge{{fill:none;stroke:#737b80;stroke-width:1.5;opacity:.8}}
.node rect{{fill:#191d20;stroke:#4a5157;stroke-width:1.2}}.node.entry rect{{stroke:var(--yellow);stroke-width:1.8}}
.node.bad rect{{stroke:var(--red)}}.node-title{{font:600 12px ui-monospace,Consolas,monospace;fill:var(--text)}}
.node-detail{{font:10px ui-monospace,Consolas,monospace;fill:var(--muted)}}
table{{border-collapse:collapse;width:100%;text-align:left}}th,td{{padding:11px 12px;border-bottom:1px solid var(--line);vertical-align:top}}
th{{color:var(--muted);font-size:11px;text-transform:uppercase;letter-spacing:.08em;font-weight:700}}
code{{color:#f2e9a0;font:12px ui-monospace,Consolas,monospace;overflow-wrap:anywhere}}
.tag{{display:inline-block;border:1px solid var(--line);border-radius:999px;padding:3px 8px;font-size:11px;white-space:nowrap}}
.tag.verified,.tag.present{{color:var(--green)}}.tag.failed,.tag.invalid,.tag.blocked,.tag.orphaned_lockfile{{color:var(--red)}}
.tag.unlocked,.tag.missing,.tag.needs_attention{{color:var(--amber)}}.tag.not_configured,.tag.inventory_only{{color:var(--muted)}}
.notice{{border-left:3px solid var(--red);background:#1b1212;padding:15px 18px;border-radius:4px}}
.notice li{{margin:5px 0}}.quiet{{margin:18px 0}}.empty{{padding:16px;border:1px dashed var(--line);border-radius:8px}}
.footer{{border-top:1px solid var(--line);padding-top:18px;color:var(--muted);font-size:11px}}
@media(max-width:800px){{main{{padding:22px 16px}}header{{display:block}}.state{{display:inline-block;margin-top:16px}}.metrics{{grid-template-columns:repeat(2,minmax(0,1fr))}}}}
@media(prefers-reduced-motion:reduce){{*{{scroll-behavior:auto!important;transition:none!important}}}}
</style>
</head>
<body><main>
<header><div><div class="brand">Reaper · Project Loom / v1</div><h1>{title}</h1>
<p class="subtitle">One evidence-backed view of source modules, imports, package integrity and delivery evidence.</p></div>
<span class="state {html.escape(state)}">{html.escape(_status_label(state))}</span></header>
<div class="metrics">{cards}</div>
{blocker_html}
<section><h2>Module constellation</h2><div class="panel">{graph_html}</div></section>
<section><h2>Project integrity</h2><div class="panel"><table><thead><tr><th>System</th><th>State</th><th>Evidence / detail</th></tr></thead>
<tbody>{''.join(checks)}</tbody></table></div></section>
<section><h2>Module inventory</h2><div class="panel"><table><thead><tr><th>Module</th><th>Analysis</th><th>Local effects</th><th>Bytes</th></tr></thead>
<tbody>{''.join(module_rows) or '<tr><td colspan="4" class="quiet">No checked modules.</td></tr>'}</tbody></table></div></section>
<section><h2>Import edges</h2><div class="panel"><table><thead><tr><th>Source</th><th>Relation</th><th>Target</th></tr></thead>
<tbody>{''.join(edge_rows) or '<tr><td colspan="3" class="quiet">No declared import edges.</td></tr>'}</tbody></table></div></section>
<section><h2>Sources outside the declared import closure</h2><div class="panel">{unreferenced_html}</div></section>
<section><h2>Package identity</h2><div class="panel"><p><strong>{html.escape(str(package_name))}</strong> <code>{html.escape(str(package_version))}</code></p>
<p class="quiet">Package lock: {html.escape(_status_label(str(package.get("status", "unknown"))))}. Tree digest: <code>{html.escape(str(package.get("tree_sha256") or "not available"))}</code></p></div></section>
<footer class="footer">Read-only inspection · {html.escape(str(inventory.get("file_count", 0)))} inventoried files · {source_count} .rpr source files · No source execution or host command was performed.</footer>
</main></body></html>"""


def write_project_loom(content: str, output: str | os.PathLike[str]) -> Path:
    """Atomically write a generated Loom artifact to an explicit destination."""
    target = Path(output).expanduser()
    if target.is_symlink():
        raise ProjectLoomError("output path may not be a symbolic link")
    try:
        target.parent.mkdir(parents=True, exist_ok=True)
        parent = target.parent.resolve(strict=True)
    except OSError as error:
        raise ProjectLoomError(f"cannot prepare output directory: {error}") from error
    if not parent.is_dir():
        raise ProjectLoomError("output parent must be a directory")
    destination = parent / target.name
    if destination.exists() and destination.is_dir():
        raise ProjectLoomError("output path names a directory")

    temporary_name: str | None = None
    try:
        descriptor, temporary_name = tempfile.mkstemp(
            prefix=f".{destination.name}.", suffix=".tmp", dir=parent
        )
        with os.fdopen(descriptor, "w", encoding="utf-8", newline="\n") as stream:
            stream.write(content)
            if not content.endswith("\n"):
                stream.write("\n")
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary_name, destination)
        temporary_name = None
    except OSError as error:
        raise ProjectLoomError(f"cannot write Loom artifact: {error}") from error
    finally:
        if temporary_name is not None:
            try:
                os.unlink(temporary_name)
            except OSError:
                pass
    return destination
