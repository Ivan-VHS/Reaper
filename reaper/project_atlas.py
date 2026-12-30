"""Build a portable, evidence-backed map of a Reaper multi-file project.

Project Atlas is deliberately read-only: it reuses the project's bounded,
non-executing import scanner and static checker. It never runs .rpr sources,
launches a compiler, or grants host capabilities.
"""

from __future__ import annotations

import argparse
import hashlib
import html
import json
import os
import tempfile
from collections import defaultdict
from pathlib import Path
from typing import Any

from .project_cli import (
    ProjectCheckError,
    _ProjectModuleLoader,
    _inside,
    _read_manifest,
    check_project,
)


ATLAS_SCHEMA = "reaper.project-atlas/v1"
TOOL_VERSION = "1.0.0"


class ProjectAtlasError(ValueError):
    """The project could not be inspected or the Atlas could not be written."""


def _module_id(filename: str | Path, root: Path, stdlib_root: Path) -> str | None:
    """Return a portable project-relative identifier for an admitted module."""
    path = Path(filename).resolve()
    if _inside(path, root):
        return path.relative_to(root).as_posix()
    if _inside(path, stdlib_root):
        return "reaper-stdlib/" + path.relative_to(stdlib_root).as_posix()
    return None


def _portable_message(message: str, root: Path, stdlib_root: Path) -> str:
    """Avoid leaking host-specific absolute paths into a portable report."""
    result = str(message)
    for base, replacement in ((root, "."), (stdlib_root, "reaper-stdlib")):
        prefix = str(base)
        result = result.replace(prefix, replacement)
        result = result.replace(prefix.replace("\\", "/"), replacement)
    return result


def build_project_atlas(manifest_path: str | Path) -> dict[str, Any]:
    """Inspect a project and return a deterministic, portable graph envelope.

    The existing project checker remains the authority for pass/fail status.
    A second bounded scan materializes the module details needed by the Atlas;
    both scans use the same project-root and standard-library admission rules.
    """
    manifest = Path(manifest_path).expanduser()
    try:
        check = check_project(manifest)
        root, document = _read_manifest(manifest)
    except ProjectCheckError:
        raise
    except (OSError, UnicodeError, ValueError) as error:
        raise ProjectAtlasError(f"cannot inspect project: {error}") from error

    limits = document["_resolved_limits"]
    stdlib_root = (Path(__file__).resolve().parent / "stdlib").resolve()
    allowed_roots = (root, stdlib_root)
    budget: dict[str, Any] = {"paths": set(), "total_source_bytes": 0}

    modules: dict[str, dict[str, Any]] = {}
    edges: set[tuple[str, str]] = set()
    graph_errors: list[str] = []

    entrypoint_ids = {
        Path(item).relative_to(root).as_posix()
        for item in document["_resolved_entrypoints"]
    }
    for entrypoint in document["_resolved_entrypoints"]:
        loader = _ProjectModuleLoader(
            allowed_roots,
            max_depth=limits["max_import_depth"],
            max_source_bytes=limits["max_source_bytes"],
            max_modules=limits["max_modules"],
            max_total_source_bytes=limits["max_total_source_bytes"],
            budget_state=budget,
        )
        try:
            contract = loader.scan_contracts(entrypoint)
        except Exception as error:  # The checker already records this failure.
            relative = Path(entrypoint).relative_to(root).as_posix()
            graph_errors.append(
                f"{relative}: {type(error).__name__}: "
                f"{_portable_message(str(error), root, stdlib_root)}"
            )
            continue

        for filename, module in contract.get("modules", {}).items():
            module_id = _module_id(filename, root, stdlib_root)
            if module_id is None:
                graph_errors.append(f"module is outside admitted roots: {filename}")
                continue

            import_ids: list[str] = []
            for imported in module.get("imports", []):
                imported_id = _module_id(imported, root, stdlib_root)
                if imported_id is None:
                    graph_errors.append(
                        f"{module_id}: imported module is outside admitted roots"
                    )
                    continue
                import_ids.append(imported_id)
                edges.add((module_id, imported_id))

            diagnostics = [
                item for item in module.get("diagnostics", [])
                if isinstance(item, dict)
            ]
            source_path = (
                root / module_id
                if not module_id.startswith("reaper-stdlib/")
                else stdlib_root / module_id.removeprefix("reaper-stdlib/")
            )
            readable = True
            try:
                size_bytes = source_path.stat().st_size
            except OSError as error:
                graph_errors.append(f"{module_id}: cannot inspect source size: {error}")
                size_bytes = 0
                readable = False
            record = {
                "path": module_id,
                "source_sha256": str(module.get("source_sha256", "")),
                "size_bytes": size_bytes,
                "ok": bool(module.get("ok", False)) and readable,
                "local_effects": sorted(set(module.get("local_effects", []))),
                "imports": sorted(set(import_ids)),
                "exports": sorted(
                    [item for item in module.get("exports", []) if isinstance(item, dict)],
                    key=lambda item: (str(item.get("name", "")), str(item.get("kind", ""))),
                ),
                "diagnostics": diagnostics,
                "entrypoint": module_id in entrypoint_ids,
            }

            previous = modules.get(module_id)
            if previous is not None:
                # Multiple entrypoints can reach the same file. Merge only
                # stable graph facts; source hashes must agree in one scan.
                if previous["source_sha256"] != record["source_sha256"]:
                    graph_errors.append(f"module changed while Atlas was scanning: {module_id}")
                    continue
                record["imports"] = sorted(set(previous["imports"]) | set(record["imports"]))
                record["local_effects"] = sorted(
                    set(previous["local_effects"]) | set(record["local_effects"])
                )
                record["diagnostics"] = previous["diagnostics"] or record["diagnostics"]
                record["exports"] = previous["exports"] or record["exports"]
                record["entrypoint"] = previous["entrypoint"] or record["entrypoint"]
            modules[module_id] = record

    edge_records = [
        {"from": source, "to": target}
        for source, target in sorted(edges)
        if source in modules and target in modules
    ]
    entrypoints = sorted(
        Path(item).relative_to(root).as_posix()
        for item in document["_resolved_entrypoints"]
    )
    errors = [
        _portable_message(message, root, stdlib_root)
        for message in check.get("errors", [])
    ]
    errors.extend(graph_errors)

    module_records = [modules[key] for key in sorted(modules)]
    manifest_bytes = manifest.resolve().read_bytes()
    manifest_sha256 = hashlib.sha256(manifest_bytes).hexdigest()
    failed_modules = sum(not item["ok"] for item in module_records)
    ok = bool(check.get("ok", False)) and not graph_errors and failed_modules == 0

    identity_payload = {
        "schema": ATLAS_SCHEMA,
        "project": document["_resolved_name"],
        "manifest_sha256": manifest_sha256,
        "entrypoints": entrypoints,
        "modules": module_records,
        "edges": edge_records,
        "effects": {
            "required": sorted(set(check.get("effect_closure", []))),
            "denied": sorted(set(check.get("denied_effects", []))),
        },
        "ok": ok,
        "errors": errors,
    }
    canonical = json.dumps(
        identity_payload,
        ensure_ascii=False,
        sort_keys=True,
        separators=(",", ":"),
    ).encode("utf-8")
    integrity_sha256 = hashlib.sha256(canonical).hexdigest()

    failed_modules = sum(not item["ok"] for item in module_records)
    return {
        **identity_payload,
        "manifest": manifest.name,
        "tool_version": TOOL_VERSION,
        "stats": {
            "module_count": len(module_records),
            "edge_count": len(edge_records),
            "entrypoint_count": len(entrypoints),
            "failed_module_count": failed_modules,
            "source_bytes": int(check.get("total_source_bytes", 0)),
            "effect_count": len(identity_payload["effects"]["required"]),
        },
        "integrity": {
            "algorithm": "sha256",
            "digest": integrity_sha256,
        },
    }


def _graph_svg(atlas: dict[str, Any]) -> str:
    modules = atlas.get("modules", [])
    if not modules:
        return '<div class="empty-map">No module graph is available for this project.</div>'

    module_by_id = {item["path"]: item for item in modules}
    entrypoints = set(atlas.get("entrypoints", []))
    ranks: dict[str, int] = {path: 0 for path in entrypoints if path in module_by_id}
    edges = atlas.get("edges", [])

    # Import edges point from importer to dependency. Longest-path ranking
    # gives a stable left-to-right map without requiring a graph package.
    for _ in range(max(1, len(modules))):
        changed = False
        for edge in edges:
            source, target = edge["from"], edge["to"]
            if source not in module_by_id or target not in module_by_id:
                continue
            candidate = ranks.get(source, 0) + 1
            if candidate > ranks.get(target, 0):
                ranks[target] = candidate
                changed = True
        if not changed:
            break
    for item in modules:
        ranks.setdefault(item["path"], 0)

    columns: dict[int, list[str]] = defaultdict(list)
    for path, rank in ranks.items():
        columns[rank].append(path)
    for paths in columns.values():
        paths.sort(key=lambda path: (path not in entrypoints, path.casefold()))

    x_gap, y_gap = 292, 104
    card_w, card_h = 232, 68
    max_rank = max(columns, default=0)
    max_rows = max((len(paths) for paths in columns.values()), default=1)
    width = max(940, 48 + (max_rank + 1) * x_gap)
    height = max(480, 48 + max_rows * y_gap)
    positions: dict[str, tuple[int, int]] = {}
    for rank, paths in columns.items():
        for index, path in enumerate(paths):
            positions[path] = (28 + rank * x_gap, 28 + index * y_gap)

    parts = [
        f'<svg class="graph-svg" viewBox="0 0 {width} {height}" '
        f'width="{width}" height="{height}" role="img" '
        'aria-label="Reaper module dependency graph">',
        '<defs><marker id="arrow" markerWidth="8" markerHeight="8" refX="7" refY="4" '
        'orient="auto"><path d="M0,0 L8,4 L0,8 z" fill="#d7b93f"/></marker></defs>',
    ]

    for edge in atlas.get("edges", []):
        source, target = edge["from"], edge["to"]
        if source not in positions or target not in positions:
            continue
        sx, sy = positions[source]
        tx, ty = positions[target]
        start_x, start_y = sx + card_w, sy + card_h // 2
        end_x, end_y = tx, ty + card_h // 2
        bend = max(28, (end_x - start_x) // 2)
        d = f"M {start_x} {start_y} C {start_x + bend} {start_y}, {end_x - bend} {end_y}, {end_x} {end_y}"
        parts.append(
            f'<path class="edge" data-from="{html.escape(source, quote=True)}" '
            f'data-to="{html.escape(target, quote=True)}" d="{d}" marker-end="url(#arrow)"/>'
        )

    for path in sorted(positions):
        x, y = positions[path]
        record = module_by_id[path]
        classes = ["node"]
        if path in entrypoints:
            classes.append("entry")
        if not record.get("ok", False):
            classes.append("failed")
        cls = " ".join(classes)
        escaped_path = html.escape(path, quote=True)
        basename = html.escape(Path(path).name)
        parts.append(
            f'<g class="{cls}" data-id="{escaped_path}" tabindex="0" role="button" '
            f'aria-label="Open module {escaped_path}">'
            f'<rect x="{x}" y="{y}" width="{card_w}" height="{card_h}" rx="12"/>'
            f'<text class="node-name" x="{x + 14}" y="{y + 27}">{basename}</text>'
            f'<text class="node-path" x="{x + 14}" y="{y + 48}">{escaped_path}</text>'
            '</g>'
        )
    parts.append("</svg>")
    return "".join(parts)


def render_html(atlas: dict[str, Any]) -> str:
    """Render a dependency explorer that works offline in a single HTML file."""
    title = html.escape(str(atlas.get("project", "Reaper project")))
    status = "PASS" if atlas.get("ok") else "ATTENTION"
    stats = atlas.get("stats", {})
    effects = atlas.get("effects", {})
    integrity = atlas.get("integrity", {}).get("digest", "")
    module_rows: list[str] = []
    for module in atlas.get("modules", []):
        path = str(module.get("path", ""))
        escaped_path = html.escape(path, quote=True)
        status_text = "PASS" if module.get("ok") else "CHECK"
        status_class = "row-status" if module.get("ok") else "row-status bad"
        module_rows.append(
            f'<button class="module-row" data-module-path="{escaped_path}" '
            f'data-id="{escaped_path}"><span class="module-name">{html.escape(path)}</span>'
            f'<span class="{status_class}">{status_text}</span></button>'
        )

    errors = atlas.get("errors", [])
    error_markup = "".join(
        f'<li>{html.escape(str(message))}</li>' for message in errors[:40]
    )
    if len(errors) > 40:
        error_markup += f'<li>… and {len(errors) - 40} more diagnostic(s).</li>'
    if not error_markup:
        error_markup = '<li class="quiet">No project-level errors were reported.</li>'

    data_json = json.dumps(
        atlas, ensure_ascii=False, separators=(",", ":"), sort_keys=True
    )
    # Prevent a source string from terminating the embedded JSON script node.
    data_json = (
        data_json.replace("&", "\\u0026")
        .replace("<", "\\u003c")
        .replace(">", "\\u003e")
        .replace("\u2028", "\\u2028")
        .replace("\u2029", "\\u2029")
    )

    graph = _graph_svg(atlas)
    required_effects = effects.get("required", [])
    denied_effects = effects.get("denied", [])
    effect_markup = "".join(
        f'<span class="effect-chip">{html.escape(str(effect))}</span>'
        for effect in required_effects
    ) or '<span class="quiet">None detected</span>'
    denied_markup = "".join(
        f'<span class="effect-chip denied">{html.escape(str(effect))}</span>'
        for effect in denied_effects
    ) or '<span class="quiet">No denied effects</span>'

    return f'''<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="color-scheme" content="dark">
<title>Project Atlas — {title}</title>
<style>
:root{{--bg:#0b0d10;--panel:#12161b;--panel2:#171d23;--line:#2a333c;--ink:#f1f3f4;--muted:#9aa5ad;--yellow:#f4d34f;--green:#9ed6a5;--red:#e28f82;--radius:18px}}
*{{box-sizing:border-box}}
body{{margin:0;background:radial-gradient(ellipse at 8% -15%,#34301a 0,transparent 38%),var(--bg);color:var(--ink);font:14px/1.5 Inter,Segoe UI,system-ui,sans-serif}}
button,input{{font:inherit}}
.shell{{max-width:1680px;margin:0 auto;padding:30px 34px 60px}}
.topline{{display:flex;justify-content:space-between;align-items:center;gap:20px;border-bottom:1px solid var(--line);padding-bottom:18px}}
.brand{{font-size:12px;letter-spacing:.22em;font-weight:800;color:var(--yellow)}}
.meta{{font-size:12px;color:var(--muted)}}
.hero{{display:flex;justify-content:space-between;align-items:flex-end;gap:28px;padding:38px 0 26px}}
.eyebrow{{text-transform:uppercase;font-size:11px;letter-spacing:.18em;color:var(--muted);font-weight:700}}
h1{{font-size:clamp(34px,5vw,56px);line-height:1.02;letter-spacing:-.055em;margin:9px 0 10px}}
.sub{{color:var(--muted);max-width:720px;margin:0}}
.state{{border:1px solid var(--line);border-radius:999px;padding:9px 15px;color:var(--yellow);font-size:11px;font-weight:800;letter-spacing:.12em;white-space:nowrap}}
.state.fail{{color:var(--red);border-color:#63413c}}
.metrics{{display:grid;grid-template-columns:repeat(5,minmax(0,1fr));gap:12px;margin:6px 0 18px}}
.metric,.panel{{background:linear-gradient(145deg,#171c22,#101419);border:1px solid var(--line);border-radius:var(--radius)}}
.metric{{padding:17px 18px}}
.metric strong{{display:block;font-size:30px;letter-spacing:-.04em;font-weight:650}}
.metric span{{display:block;color:var(--muted);font-size:11px;text-transform:uppercase;letter-spacing:.12em;margin-top:2px}}
.workspace{{display:grid;grid-template-columns:minmax(0,1.8fr) minmax(300px,.8fr);gap:16px;align-items:stretch}}
.panel{{padding:18px;min-width:0}}
.panel-head{{display:flex;justify-content:space-between;align-items:center;gap:16px;margin-bottom:15px}}
h2{{font-size:15px;letter-spacing:.01em;margin:0}}
.search{{width:min(320px,100%);background:#0b0f13;border:1px solid var(--line);border-radius:10px;padding:9px 12px;color:var(--ink);outline:none}}
.search:focus{{border-color:var(--yellow)}}
.map-scroll{{overflow:auto;max-height:670px;background:radial-gradient(#323a421a 1px,transparent 1px);background-size:18px 18px;border:1px solid #252d34;border-radius:13px}}
.graph-svg{{display:block;max-width:none}}
.edge{{fill:none;stroke:#b6a24c;stroke-width:1.5;opacity:.7}}
.node{{cursor:pointer;outline:none}}
.node rect{{fill:#181e24;stroke:#414b54;stroke-width:1.2;transition:stroke .15s,fill .15s}}
.node:hover rect,.node:focus rect,.node.selected rect{{stroke:var(--yellow);stroke-width:2;fill:#24271d}}
.node.entry rect{{stroke:#c3aa45}}
.node.failed rect{{stroke:var(--red)}}
.node-name{{fill:#f4f5f6;font-size:13px;font-weight:700}}
.node-path{{fill:#9da8af;font-size:10px}}
.empty-map{{padding:60px 20px;text-align:center;color:var(--muted)}}
.legend{{display:flex;gap:16px;flex-wrap:wrap;color:var(--muted);font-size:11px;padding-top:13px}}
.dot{{display:inline-block;width:8px;height:8px;border-radius:50%;background:var(--yellow);margin-right:6px}}
.dot.fail{{background:var(--red)}}
.inspector{{display:flex;flex-direction:column;min-height:300px}}
.inspect-placeholder{{color:var(--muted);margin:auto;text-align:center;max-width:240px;padding:22px}}
.inspect-title{{font-size:18px;font-weight:700;overflow-wrap:anywhere;margin:2px 0 4px}}
.inspect-path{{font-size:11px;color:var(--muted);overflow-wrap:anywhere}}
.pill{{display:inline-flex;padding:4px 8px;border:1px solid var(--line);border-radius:999px;color:var(--yellow);font-size:10px;font-weight:800;letter-spacing:.08em;margin:12px 0}}
.pill.fail{{color:var(--red)}}
.detail-section{{border-top:1px solid var(--line);padding:13px 0 2px;margin-top:10px}}
.detail-section h3{{font-size:10px;letter-spacing:.14em;text-transform:uppercase;color:var(--muted);margin:0 0 7px}}
.detail-list{{display:grid;gap:6px}}
.detail-item{{font-size:12px;color:#d5dadd;overflow-wrap:anywhere;background:#0b1014;padding:7px 9px;border-radius:8px}}
.inventory{{margin-top:16px}}
.module-list{{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:6px;max-height:320px;overflow:auto}}
.module-row{{display:flex;align-items:center;justify-content:space-between;gap:12px;text-align:left;background:#0c1115;border:1px solid #252d34;border-radius:9px;color:var(--ink);padding:10px 12px;cursor:pointer;min-width:0}}
.module-row:hover,.module-row.selected{{border-color:var(--yellow)}}
.module-name{{overflow:hidden;text-overflow:ellipsis;white-space:nowrap;font-size:12px}}
.row-status{{font-size:9px;letter-spacing:.1em;color:var(--green);font-weight:800}}
.row-status.bad{{color:var(--red)}}
.effects{{display:flex;gap:7px;flex-wrap:wrap;margin-top:9px}}
.effect-chip{{border:1px solid #4c4429;color:#e8d27a;border-radius:6px;padding:3px 7px;font-size:10px}}
.effect-chip.denied{{border-color:#68413b;color:#eea096}}
.diagnostics{{margin-top:16px}}
.diagnostics ul{{padding-left:18px;color:#e3aaa0;font-size:12px;display:grid;gap:6px;margin:10px 0 0}}
.quiet{{color:var(--muted)}}
.integrity{{margin-top:16px;padding:13px 15px;border:1px dashed #454b4f;border-radius:12px;color:var(--muted);font-size:11px;overflow-wrap:anywhere}}
.integrity strong{{color:var(--yellow);font-weight:700}}
footer{{padding-top:22px;color:#77828a;font-size:11px}}
[hidden]{{display:none!important}}
@media(max-width:1050px){{.workspace{{grid-template-columns:1fr}}.metrics{{grid-template-columns:repeat(3,1fr)}}}}
@media(max-width:650px){{.shell{{padding:18px 14px 40px}}.hero{{align-items:flex-start;flex-direction:column}}.metrics{{grid-template-columns:repeat(2,1fr)}}.panel-head{{align-items:flex-start;flex-direction:column}}.search{{width:100%}}.module-list{{grid-template-columns:1fr}}}}
</style>
</head>
<body>
<div class="shell">
  <div class="topline"><div class="brand">REAPER / PROJECT ATLAS</div><div class="meta">Offline project intelligence · v{TOOL_VERSION}</div></div>
  <header class="hero"><div><div class="eyebrow">System map / {html.escape(str(atlas.get('manifest', 'reaper.project.json')))}</div><h1>{title}</h1><p class="sub">A single, inspectable view of Reaper source modules, entrypoints, imports, effects and static-check evidence.</p></div><div class="state{' fail' if not atlas.get('ok') else ''}">{status}</div></header>
  <section class="metrics">
    <div class="metric"><strong>{int(stats.get('module_count', 0))}</strong><span>Modules</span></div>
    <div class="metric"><strong>{int(stats.get('edge_count', 0))}</strong><span>Import links</span></div>
    <div class="metric"><strong>{int(stats.get('entrypoint_count', 0))}</strong><span>Entrypoints</span></div>
    <div class="metric"><strong>{int(stats.get('source_bytes', 0)):,}</strong><span>Source bytes</span></div>
    <div class="metric"><strong>{int(stats.get('failed_module_count', 0))}</strong><span>Modules to review</span></div>
  </section>
  <section class="workspace">
    <div class="panel">
      <div class="panel-head"><h2>Module dependency map</h2><input id="module-search" class="search" type="search" placeholder="Filter modules…" aria-label="Filter modules"></div>
      <div class="map-scroll">{graph}</div>
      <div class="legend"><span><i class="dot"></i>Entrypoint / admitted module</span><span><i class="dot fail"></i>Static check issue</span><span>Arrow = import dependency</span></div>
    </div>
    <aside class="panel inspector" id="inspector" aria-live="polite"><div class="inspect-placeholder"><div class="eyebrow">Module inspector</div><h2 style="margin:10px 0">Select a node</h2><p>Click any module in the map or inventory to inspect its source hash, imports, exports and local effects.</p></div></aside>
  </section>
  <section class="panel inventory">
    <div class="panel-head"><h2>Module inventory</h2><span class="meta">{int(stats.get('module_count', 0))} indexed source files</span></div>
    <div class="module-list" id="module-list">{''.join(module_rows) or '<span class="quiet">No source modules were indexed.</span>'}</div>
  </section>
  <section class="panel diagnostics">
    <div class="panel-head"><h2>Project diagnostics</h2><span class="meta">{len(errors)} issue(s)</span></div>
    <ul>{error_markup}</ul>
  </section>
  <div class="effects"><div><div class="eyebrow">Transitive effect closure</div>{effect_markup}</div><div><div class="eyebrow">Denied by project policy</div>{denied_markup}</div></div>
  <div class="integrity"><strong>Atlas fingerprint · SHA-256</strong><br>{html.escape(integrity)}</div>
  <footer>Generated by Reaper Project Atlas. Static inspection only — no .rpr source was executed and no host capability was granted.</footer>
</div>
<script type="application/json" id="atlas-data">{data_json}</script>
<script>
(() => {{
  "use strict";
  const atlas = JSON.parse(document.getElementById("atlas-data").textContent);
  const byPath = new Map(atlas.modules.map((item) => [item.path, item]));
  const inspector = document.getElementById("inspector");
  const search = document.getElementById("module-search");

  function addText(parent, tag, className, value) {{
    const element = document.createElement(tag);
    if (className) element.className = className;
    element.textContent = String(value);
    parent.appendChild(element);
    return element;
  }}

  function addList(parent, heading, values) {{
    const section = document.createElement("section");
    section.className = "detail-section";
    addText(section, "h3", "", heading);
    const list = document.createElement("div");
    list.className = "detail-list";
    if (!values || values.length === 0) {{
      addText(list, "div", "detail-item quiet", "None");
    }} else {{
      values.forEach((value) => addText(list, "div", "detail-item", value));
    }}
    section.appendChild(list);
    parent.appendChild(section);
  }}

  function selectModule(path) {{
    const module = byPath.get(path);
    if (!module) return;
    document.querySelectorAll(".node, .module-row").forEach((item) => {{
      item.classList.toggle("selected", item.dataset.id === path);
    }});
    inspector.replaceChildren();
    addText(inspector, "div", "eyebrow", module.entrypoint ? "Project entrypoint" : "Reaper source module");
    addText(inspector, "div", "inspect-title", module.path.split("/").pop());
    addText(inspector, "div", "inspect-path", module.path);
    addText(inspector, "span", "pill" + (module.ok ? "" : " fail"), module.ok ? "STATIC CHECK PASS" : "REVIEW REQUIRED");
    addList(inspector, "Imports", module.imports);
    addList(inspector, "Exports", module.exports.map((item) => item.kind + " · " + item.name));
    addList(inspector, "Local effects", module.local_effects);
    addList(inspector, "Diagnostics", module.diagnostics.map((item) => {{
      const location = item.line ? "line " + item.line + ":" + (item.column || 1) + " · " : "";
      return (item.code ? item.code + " · " : "") + location + (item.message || "Diagnostic");
    }}));
    addText(inspector, "h3", "detail-section", "Source SHA-256");
    addText(inspector, "div", "detail-item", module.source_sha256 || "Unavailable");
    addText(inspector, "div", "meta", module.size_bytes + " bytes");
  }}

  document.querySelectorAll(".node, .module-row").forEach((item) => {{
    item.addEventListener("click", () => selectModule(item.dataset.id));
    if (item.classList.contains("node")) {{
      item.addEventListener("keydown", (event) => {{
        if (event.key === "Enter" || event.key === " ") {{ event.preventDefault(); selectModule(item.dataset.id); }}
      }});
    }}
  }});

  search.addEventListener("input", () => {{
    const query = search.value.trim().toLocaleLowerCase();
    document.querySelectorAll(".node, .module-row").forEach((item) => {{
      item.hidden = !item.dataset.id.toLocaleLowerCase().includes(query);
    }});
    document.querySelectorAll(".edge").forEach((edge) => {{
      const nodes = Array.from(document.querySelectorAll(".node"));
      const source = nodes.find((node) => node.dataset.id === edge.dataset.from);
      const target = nodes.find((node) => node.dataset.id === edge.dataset.to);
      edge.hidden = !source || !target || source.hidden || target.hidden;
    }});
  }});
}})();
</script>
</body>
</html>
'''


def _atomic_write(path: Path, content: str) -> None:
    path = path.expanduser()
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary_name: str | None = None
    try:
        with tempfile.NamedTemporaryFile(
            mode="w",
            encoding="utf-8",
            newline="\n",
            dir=path.parent,
            prefix=f".{path.name}.",
            suffix=".tmp",
            delete=False,
        ) as handle:
            temporary_name = handle.name
            handle.write(content)
            handle.flush()
            os.fsync(handle.fileno())
        os.replace(temporary_name, path)
    except OSError as error:
        if temporary_name:
            try:
                Path(temporary_name).unlink(missing_ok=True)
            except OSError:
                pass
        raise ProjectAtlasError(f"cannot write {path}: {error}") from error


def write_project_atlas(
    manifest_path: str | Path,
    html_path: str | Path = "reaper-atlas.html",
    json_path: str | Path | None = None,
) -> dict[str, Any]:
    """Create the HTML explorer and its machine-readable JSON sidecar."""
    atlas = build_project_atlas(manifest_path)
    html_target = Path(html_path).expanduser().resolve()
    json_target = (
        Path(json_path).expanduser().resolve()
        if json_path is not None
        else html_target.with_suffix(".json")
    )
    manifest_target = Path(manifest_path).expanduser().resolve()
    if html_target == json_target:
        raise ProjectAtlasError("HTML and JSON output paths must be different")
    protected = {manifest_target}
    for module in atlas.get("modules", []):
        module_path = module.get("path", "")
        if not str(module_path).startswith("reaper-stdlib/"):
            protected.add((manifest_target.parent / str(module_path)).resolve())
    stdlib_root = (Path(__file__).resolve().parent / "stdlib").resolve()
    if _inside(html_target, stdlib_root) or _inside(json_target, stdlib_root):
        raise ProjectAtlasError(
            "Atlas output must not overwrite an installed Reaper standard-library module"
        )
    stdlib_root = (Path(__file__).resolve().parent / "stdlib").resolve()
    if _inside(html_target, stdlib_root) or _inside(json_target, stdlib_root):
        raise ProjectAtlasError(
            "Atlas output must not overwrite an installed Reaper standard-library module"
        )
    if html_target in protected or json_target in protected:
        raise ProjectAtlasError("Atlas output must not overwrite the manifest or a source module")

    serialized = json.dumps(
        atlas, ensure_ascii=False, indent=2, sort_keys=True
    ) + "\n"
    _atomic_write(json_target, serialized)
    _atomic_write(html_target, render_html(atlas))
    return atlas


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="reaper-atlas",
        description="Build an offline dependency map for a Reaper project without executing source files.",
    )
    parser.add_argument(
        "manifest", nargs="?", type=Path, default=Path("reaper.project.json"),
        help="path to the project manifest (default: ./reaper.project.json)",
    )
    parser.add_argument(
        "--output", type=Path, default=Path("reaper-atlas.html"),
        help="HTML explorer output (default: ./reaper-atlas.html)",
    )
    parser.add_argument(
        "--json-output", type=Path, default=None,
        help="JSON sidecar output (default: same path as HTML with .json extension)",
    )
    args = parser.parse_args(argv)

    try:
        atlas = write_project_atlas(args.manifest, args.output, args.json_output)
    except (ProjectCheckError, ProjectAtlasError, OSError, UnicodeError, ValueError) as error:
        parser.exit(2, f"reaper-atlas: {error}\n")

    print(
        f"{atlas['project']}: {atlas['stats']['module_count']} module(s), "
        f"{atlas['stats']['edge_count']} import link(s), "
        f"{atlas['stats']['entrypoint_count']} entrypoint(s)"
    )
    print(f"HTML: {Path(args.output).expanduser().resolve()}")
    json_target = (
        Path(args.json_output).expanduser().resolve()
        if args.json_output is not None
        else Path(args.output).expanduser().resolve().with_suffix(".json")
    )
    print(f"JSON: {json_target}")
    print(f"REAPER_PROJECT_ATLAS_V1:{'PASS' if atlas['ok'] else 'ATTENTION'}")
    return 0 if atlas["ok"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
