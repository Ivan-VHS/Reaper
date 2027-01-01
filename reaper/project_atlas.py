"""Portable, read-only HTML visualization for a checked Reaper project."""

from __future__ import annotations

from collections import deque
from html import escape
from pathlib import Path
from typing import Any


_MAX_GRAPH_MODULES = 96


class ProjectAtlasError(ValueError):
    """A requested Atlas output would overwrite a project input or is not HTML."""


def _safe(value: Any) -> str:
    return escape(str(value), quote=True)


def _module_path(name: str, project_root: Path) -> Path:
    if name.startswith("reaper-stdlib/"):
        return (Path(__file__).resolve().parent / "stdlib" / name.removeprefix("reaper-stdlib/")).resolve()
    return (project_root / Path(*Path(name).parts)).resolve()


def _graph_data(report: dict[str, Any]) -> tuple[list[dict[str, Any]], list[tuple[str, str]]]:
    raw_modules = report.get("modules")
    if not isinstance(raw_modules, dict):
        return [], []

    manifest = report.get("manifest")
    try:
        project_root = Path(manifest).expanduser().resolve().parent if isinstance(manifest, str) else Path.cwd()
    except (OSError, RuntimeError, TypeError):
        project_root = Path.cwd()

    lookup: dict[str, str] = {}
    for name in raw_modules:
        if isinstance(name, str):
            try:
                lookup[str(_module_path(name, project_root))] = name
            except (OSError, RuntimeError, ValueError):
                continue

    modules: list[dict[str, Any]] = []
    edges: list[tuple[str, str]] = []
    for name, raw_record in sorted(raw_modules.items()):
        if not isinstance(name, str) or not isinstance(raw_record, dict):
            continue
        imports = raw_record.get("imports", [])
        resolved_imports: list[str] = []
        if isinstance(imports, list):
            for imported in imports:
                if not isinstance(imported, str):
                    continue
                try:
                    target = lookup.get(str(Path(imported).expanduser().resolve()))
                except (OSError, RuntimeError, ValueError):
                    target = None
                if target is not None:
                    resolved_imports.append(target)
                    edges.append((name, target))
        modules.append({
            "path": name,
            "record": raw_record,
            "imports": sorted(set(resolved_imports)),
        })

    return modules, sorted(set(edges))


def _graph_svg(
    modules: list[dict[str, Any]],
    edges: list[tuple[str, str]],
    entrypoints: set[str],
) -> str:
    if not modules:
        return '<div class="empty-state">No module graph is available for this report.</div>'

    by_path = {item["path"]: item for item in modules}
    preferred = [item["path"] for item in modules if item["path"] in entrypoints]
    visible_paths = list(dict.fromkeys(preferred + [item["path"] for item in modules]))[:_MAX_GRAPH_MODULES]
    visible = set(visible_paths)
    visible_edges = [(source, target) for source, target in edges if source in visible and target in visible]

    outgoing: dict[str, list[str]] = {name: [] for name in visible_paths}
    for source, target in visible_edges:
        outgoing[source].append(target)

    depths: dict[str, int] = {name: 0 for name in visible_paths if name in entrypoints}
    queue = deque(depths)
    while queue:
        source = queue.popleft()
        next_depth = depths[source] + 1
        for target in outgoing.get(source, []):
            if target not in depths:
                depths[target] = next_depth
                queue.append(target)

    fallback_depth = max(depths.values(), default=0) + 1
    for name in visible_paths:
        depths.setdefault(name, fallback_depth)

    # Keep long dependency chains readable in one portable viewport.
    max_depth = max(depths.values(), default=0)
    depth_columns = min(max_depth, 7) + 1
    columns: dict[int, list[str]] = {index: [] for index in range(depth_columns)}
    for name in visible_paths:
        column = min(depths[name], depth_columns - 1)
        columns[column].append(name)

    row_gap = 76
    node_width = 272
    node_height = 52
    column_gap = 78
    left = 28
    top = 28
    height = max(220, max((len(items) for items in columns.values()), default=1) * row_gap + 36)
    width = left * 2 + depth_columns * node_width + (depth_columns - 1) * column_gap

    positions: dict[str, tuple[int, int]] = {}
    for column, names in columns.items():
        for row, name in enumerate(names):
            positions[name] = (left + column * (node_width + column_gap), top + row * row_gap)

    parts = [
        f'<svg class="dependency-graph" viewBox="0 0 {width} {height}" role="img" '
        f'aria-label="Reaper project module dependency graph">',
        '<defs><marker id="atlas-arrow" viewBox="0 0 10 10" refX="8" refY="5" '
        'markerWidth="5" markerHeight="5" orient="auto-start-reverse">'
        '<path d="M 0 0 L 10 5 L 0 10 z" fill="currentColor"/></marker></defs>',
    ]

    for source, target in visible_edges:
        x1, y1 = positions[source]
        x2, y2 = positions[target]
        start_x = x1 + node_width
        start_y = y1 + node_height / 2
        end_x = x2
        end_y = y2 + node_height / 2
        bend = max(28, (end_x - start_x) * 0.42)
        parts.append(
            f'<path class="graph-edge" d="M {start_x} {start_y} '
            f'C {start_x + bend} {start_y}, {end_x - bend} {end_y}, {end_x} {end_y}" '
            'marker-end="url(#atlas-arrow)"/>'
        )

    index_by_path = {item["path"]: index for index, item in enumerate(modules)}
    for name in visible_paths:
        x, y = positions[name]
        index = index_by_path[name]
        record = by_path[name]["record"]
        state = "ok" if record.get("ok") else "failed"
        marker = "ENTRY" if name in entrypoints else "MODULE"
        parts.append(
            f'<a href="#module-{index}" aria-label="Open module {_safe(name)}">'
            f'<g class="graph-node {state}" transform="translate({x} {y})">'
            f'<rect width="{node_width}" height="{node_height}" rx="10"/>'
            f'<circle cx="17" cy="17" r="4" class="node-dot"/>'
            f'<text x="30" y="21" class="node-label">{_safe(Path(name).name)}</text>'
            f'<text x="16" y="40" class="node-meta">{marker} · {state.upper()}</text>'
            '</g></a>'
        )

    parts.append("</svg>")
    if len(modules) > len(visible_paths):
        parts.append(
            f'<p class="graph-footnote">Showing {len(visible_paths)} of {len(modules)} modules. '
            'The complete inventory remains available below.</p>'
        )
    return "".join(parts)


def render_project_atlas(report: dict[str, Any]) -> str:
    """Render a self-contained project map from the canonical project-check report."""
    modules, edges = _graph_data(report)
    project = str(report.get("project") or "Unnamed Reaper project")
    ok = report.get("ok") is True
    state = "PASS" if ok else "FAIL"
    entry_reports = report.get("entrypoints", [])
    if not isinstance(entry_reports, list):
        entry_reports = []
    entry_names = {
        item.get("entrypoint")
        for item in entry_reports
        if isinstance(item, dict) and isinstance(item.get("entrypoint"), str)
    }
    effect_closure = report.get("effect_closure", [])
    denied_effects = report.get("denied_effects", [])
    errors = report.get("errors", [])
    if not isinstance(effect_closure, list):
        effect_closure = []
    if not isinstance(denied_effects, list):
        denied_effects = []
    if not isinstance(errors, list):
        errors = []

    total_bytes = report.get("total_source_bytes", 0)
    if not isinstance(total_bytes, int) or total_bytes < 0:
        total_bytes = 0
    module_count = report.get("module_count", len(modules))
    if not isinstance(module_count, int) or module_count < 0:
        module_count = len(modules)

    graph_digest = report.get("graph_sha256")
    digest_text = graph_digest if isinstance(graph_digest, str) else "not available"

    entry_cards: list[str] = []
    for item in entry_reports:
        if not isinstance(item, dict):
            continue
        name = item.get("entrypoint")
        if not isinstance(name, str):
            continue
        entry_ok = item.get("ok") is True
        entry_cards.append(
            '<div class="entry-card">'
            f'<span class="entry-state {"ok" if entry_ok else "failed"}"></span>'
            f'<strong>{_safe(name)}</strong>'
            f'<span class="muted">{int(item.get("module_count", 0) or 0)} modules</span>'
            '</div>'
        )

    module_cards: list[str] = []
    for index, item in enumerate(modules):
        name = item["path"]
        record = item["record"]
        module_ok = record.get("ok") is True
        status = "PASS" if module_ok else "FAIL"
        effects = record.get("local_effects", [])
        effects = effects if isinstance(effects, list) else []
        exports = record.get("exports", [])
        exports = exports if isinstance(exports, list) else []
        export_names = [
            entry.get("name")
            for entry in exports
            if isinstance(entry, dict) and isinstance(entry.get("name"), str)
        ]
        import_names = item["imports"]
        diagnostics = record.get("diagnostics", [])
        diagnostics = diagnostics if isinstance(diagnostics, list) else []
        diagnostic_errors = [
            diagnostic for diagnostic in diagnostics
            if isinstance(diagnostic, dict) and diagnostic.get("severity") == "error"
        ]
        size_bytes = record.get("size_bytes", 0)
        if not isinstance(size_bytes, int) or size_bytes < 0:
            size_bytes = 0
        source_hash = record.get("source_sha256")
        full_hash = source_hash if isinstance(source_hash, str) else "not available"
        short_hash = full_hash[:16] if isinstance(source_hash, str) else "—"
        effect_markup = "".join(
            f'<span class="tag effect">{_safe(effect)}</span>'
            for effect in sorted(set(str(value) for value in effects))
        ) or '<span class="muted">No local effects</span>'
        exports_markup = ", ".join(_safe(value) for value in sorted(export_names)) or "—"
        imports_markup = "".join(
            f'<a class="import-link" href="#module-{next((i for i, module in enumerate(modules) if module["path"] == target), index)}">'
            f'{_safe(target)}</a>'
            for target in import_names
        ) or '<span class="muted">No project imports</span>'
        diagnostics_markup = ""
        if diagnostic_errors:
            diagnostics_markup = (
                '<ul class="diagnostic-list">'
                + "".join(
                    f'<li>{_safe(diagnostic.get("message", "Static analysis error"))}</li>'
                    for diagnostic in diagnostic_errors
                )
                + "</ul>"
            )
        search_text = " ".join([name, *map(str, effects), *export_names, *import_names, status])
        module_cards.append(
            f'<article class="module-card" id="module-{index}" '
            f'data-search="{_safe(search_text.casefold())}" data-status="{status}">'
            '<div class="module-heading">'
            f'<div><span class="eyebrow">MODULE {index + 1:02d}</span>'
            f'<h3>{_safe(name)}</h3></div>'
            f'<span class="status-pill {"good" if module_ok else "bad"}">{status}</span>'
            '</div>'
            '<div class="module-stats">'
            f'<span><small>SIZE</small>{size_bytes:,} B</span>'
            f'<span><small>SHA-256</small><code title="{_safe(full_hash)}">{_safe(short_hash)}</code></span>'
            f'<span><small>EXPORTS</small>{len(export_names)}</span>'
            f'<span><small>DIAGNOSTICS</small>{len(diagnostic_errors)}</span>'
            '</div>'
            f'<div class="module-row"><span class="row-label">SOURCE SHA-256</span><div class="digest">{_safe(full_hash)}</div></div>'
            f'<div class="module-row"><span class="row-label">LOCAL EFFECTS</span><div class="tags">{effect_markup}</div></div>'
            f'<div class="module-row"><span class="row-label">IMPORTS</span><div class="import-list">{imports_markup}</div></div>'
            f'<div class="module-row"><span class="row-label">EXPORTS</span><div>{exports_markup}</div></div>'
            f'{diagnostics_markup}'
            '</article>'
        )

    entry_markup = "".join(entry_cards) or '<div class="empty-state">No entrypoint details were recorded.</div>'
    module_markup = "".join(module_cards) or '<div class="empty-state">No modules were inspected.</div>'
    effect_markup = "".join(
        f'<span class="tag effect">{_safe(effect)}</span>'
        for effect in sorted(set(str(item) for item in effect_closure))
    ) or '<span class="muted">No effects detected</span>'
    denied_markup = "".join(
        f'<span class="tag denied">{_safe(effect)}</span>'
        for effect in sorted(set(str(item) for item in denied_effects))
    ) or '<span class="muted">No project effect denials configured</span>'
    errors_markup = "".join(f'<li>{_safe(error)}</li>' for error in errors if isinstance(error, str))
    error_section = (
        '<details class="diagnostics-panel" open><summary>Project diagnostics '
        f'<span>{sum(1 for error in errors if isinstance(error, str))}</span></summary>'
        f'<ul>{errors_markup}</ul></details>'
        if errors_markup else
        '<div class="clean-note">No project-level diagnostics.</div>'
    )

    template = r"""<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="color-scheme" content="dark">
<meta http-equiv="Content-Security-Policy" content="default-src 'none'; style-src 'unsafe-inline'; script-src 'unsafe-inline'; connect-src 'none'; img-src 'data:'; object-src 'none'; frame-src 'none'; base-uri 'none'; form-action 'none'">
<title>Reaper Project Atlas · @@PROJECT@@</title>
<style>
:root{color-scheme:dark;--bg:#090a0c;--panel:#111318;--panel2:#171a20;--line:#282c34;--muted:#8d949f;--text:#f5f6f7;--accent:#f0c928;--green:#80c69b;--red:#f08c83}
*{box-sizing:border-box}
body{margin:0;background:radial-gradient(ellipse at 14% -18%,#292412 0,transparent 36%),var(--bg);color:var(--text);font:14px/1.5 Inter,ui-sans-serif,system-ui,-apple-system,"Segoe UI",sans-serif}
a{color:inherit}
.shell{max-width:1440px;margin:0 auto;padding:34px clamp(18px,4vw,56px) 60px}
.topline{display:flex;align-items:center;justify-content:space-between;gap:18px;border-bottom:1px solid var(--line);padding-bottom:18px}
.brand{display:flex;align-items:center;gap:12px;font-weight:800;letter-spacing:.12em;text-transform:uppercase}
.mark{width:34px;height:34px;border:1px solid var(--accent);border-radius:10px;display:grid;place-items:center;color:var(--accent);font-size:18px}
.kicker,.eyebrow,.row-label,small{color:var(--muted);font-size:10px;font-weight:700;letter-spacing:.14em;text-transform:uppercase}
.top-meta{color:var(--muted);font-size:12px;text-align:right}
.hero{display:flex;align-items:flex-end;justify-content:space-between;gap:28px;padding:48px 0 28px}
h1{font-size:clamp(34px,5vw,62px);line-height:1.02;letter-spacing:-.055em;margin:8px 0 12px}
.subtitle{color:var(--muted);max-width:680px;margin:0;font-size:15px}
.status-pill{display:inline-flex;align-items:center;gap:8px;padding:8px 12px;border:1px solid var(--line);border-radius:999px;font-size:11px;font-weight:800;letter-spacing:.12em}
.status-pill:before{content:"";width:7px;height:7px;border-radius:50%;background:currentColor}
.good{color:var(--green)}.bad{color:var(--red)}
.metrics{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:12px;margin:12px 0 28px}
.metric{background:linear-gradient(145deg,#171a20,#101216);border:1px solid var(--line);border-radius:14px;padding:18px 20px;min-height:104px}
.metric strong{display:block;font-size:28px;line-height:1.2;letter-spacing:-.04em;margin-top:8px;font-variant-numeric:tabular-nums}
.metric span{color:var(--muted);font-size:11px;letter-spacing:.1em;text-transform:uppercase}
.section{margin-top:34px}
.section-head{display:flex;align-items:flex-end;justify-content:space-between;gap:18px;margin-bottom:14px}
.section-head h2{font-size:20px;letter-spacing:-.025em;margin:0}
.section-head p{color:var(--muted);margin:3px 0 0;font-size:12px}
.panel{border:1px solid var(--line);border-radius:16px;background:rgba(17,19,24,.92);padding:20px}
.pipeline{display:grid;grid-template-columns:repeat(5,minmax(0,1fr));gap:9px}
.stage{min-width:0;border:1px solid var(--line);border-radius:10px;padding:12px;background:#0e1014}
.stage strong{display:block;font-size:12px;margin-bottom:3px}
.stage span{color:var(--muted);font-size:10px}
.stage .dot{display:inline-block;width:6px;height:6px;border-radius:50%;background:#747b86;margin-right:7px}
.stage.good .dot{background:var(--green)}.stage.bad .dot{background:var(--red)}
.stage.pending .dot{background:#747b86}
.graph-wrap{overflow:auto;border:1px solid var(--line);border-radius:14px;background:linear-gradient(145deg,#12151b,#0d0f13);padding:12px}
.dependency-graph{display:block;min-width:720px;width:100%;height:auto;color:var(--accent);overflow:visible}
.graph-edge{fill:none;stroke:#666044;stroke-width:1.5;opacity:.8}
.graph-node rect{fill:#1a1d23;stroke:#4c5058;stroke-width:1}
.graph-node.ok rect{stroke:#47755a}.graph-node.failed rect{stroke:#98514b}
.node-dot{fill:var(--green)}.graph-node.failed .node-dot{fill:var(--red)}
.node-label{fill:#f2f3f5;font-size:12px;font-weight:700}
.node-meta{fill:#969da8;font-size:9px;letter-spacing:.11em}
.graph-node{text-decoration:none}.graph-node:hover rect{stroke:var(--accent);stroke-width:2}
.graph-footnote,.muted{color:var(--muted);font-size:12px}
.entry-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(220px,1fr));gap:9px}
.entry-card{display:flex;align-items:center;gap:10px;border:1px solid var(--line);border-radius:10px;background:#0e1014;padding:12px;min-width:0}
.entry-card strong{font-size:12px;overflow-wrap:anywhere;flex:1}
.entry-state{width:7px;height:7px;flex:0 0 auto;border-radius:50%;background:var(--green)}
.entry-state.failed{background:var(--red)}
.tags{display:flex;flex-wrap:wrap;gap:6px}
.tag{display:inline-block;border:1px solid var(--line);border-radius:6px;padding:3px 7px;font-size:10px;font-weight:700}
.tag.effect{color:var(--accent);border-color:#645522;background:#29230f}
.tag.denied{color:var(--red);border-color:#613b38;background:#251414}
.policy-grid{display:grid;grid-template-columns:1fr 1fr;gap:16px}
.policy-block h3{font-size:11px;letter-spacing:.12em;color:var(--muted);text-transform:uppercase;margin:0 0 10px}
.inventory-toolbar{display:flex;gap:10px;align-items:center;flex-wrap:wrap}
.search{min-width:220px;flex:1;background:#0b0d10;border:1px solid var(--line);border-radius:9px;padding:11px 13px;color:var(--text);font:inherit;outline:none}
.search:focus{border-color:var(--accent)}
.toggle{display:flex;align-items:center;gap:8px;color:var(--muted);font-size:12px}
.toggle input{accent-color:var(--accent)}
.module-list{display:grid;gap:12px}
.module-card{border:1px solid var(--line);border-radius:14px;background:linear-gradient(145deg,#15181e,#101216);padding:18px;scroll-margin-top:18px}
.module-heading{display:flex;justify-content:space-between;gap:16px;align-items:flex-start}
.module-heading h3{font-size:15px;overflow-wrap:anywhere;margin:4px 0 0}
.module-stats{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:10px;margin:17px 0 14px;padding:12px 0;border-top:1px solid var(--line);border-bottom:1px solid var(--line)}
.module-stats span{font-size:12px;font-variant-numeric:tabular-nums;overflow-wrap:anywhere}
.module-stats small{display:block;margin-bottom:4px}
.module-stats code{font-size:11px;color:#d7dbe0}
.module-row{display:grid;grid-template-columns:125px 1fr;gap:12px;padding:6px 0;font-size:12px;overflow-wrap:anywhere}
.row-label{padding-top:2px}
.import-list{display:flex;flex-wrap:wrap;gap:6px}
.import-link{color:#f2d65e;text-decoration:none;border-bottom:1px dotted #8b782c}
.import-link:hover{color:#fff}
.diagnostic-list{margin:10px 0 0;padding:10px 10px 10px 28px;border-left:2px solid var(--red);color:#f0a29a;font-size:12px}
.diagnostics-panel{margin-top:16px;border:1px solid #553a37;border-radius:12px;background:#171112;padding:14px}
.diagnostics-panel summary{cursor:pointer;font-weight:700;color:#f0a29a}
.diagnostics-panel summary span{float:right}
.diagnostics-panel ul{padding-left:20px;color:#e7b7b2;font-size:12px;overflow-wrap:anywhere}
.clean-note,.empty-state{border:1px dashed var(--line);border-radius:10px;color:var(--muted);padding:14px;font-size:12px}
.digest{font:11px/1.6 ui-monospace,SFMono-Regular,Consolas,monospace;color:#c4c9d1;overflow-wrap:anywhere}
.footer{display:flex;justify-content:space-between;gap:18px;margin-top:38px;padding-top:18px;border-top:1px solid var(--line);color:var(--muted);font-size:11px}
@media(max-width:760px){.hero{display:block}.hero .status-pill{margin-top:18px}.metrics{grid-template-columns:repeat(2,minmax(0,1fr))}.pipeline{grid-template-columns:1fr 1fr}.policy-grid{grid-template-columns:1fr}.module-stats{grid-template-columns:repeat(2,minmax(0,1fr))}.module-row{grid-template-columns:1fr;gap:4px}.footer{display:block}.topline{align-items:flex-start}}
@media(max-width:420px){.metrics{grid-template-columns:1fr 1fr}.metric{padding:14px}.metric strong{font-size:23px}.pipeline{grid-template-columns:1fr}}
</style>
</head>
<body>
<div class="shell">
<header class="topline">
  <div class="brand"><span class="mark">R&gt;</span><span>REAPER / PROJECT ATLAS</span></div>
  <div class="top-meta">STATIC PROJECT INTELLIGENCE<br>LOCAL · SELF-CONTAINED · READ-ONLY</div>
</header>
<main>
<section class="hero">
  <div><div class="kicker">PROJECT PASSPORT / V1</div><h1>@@PROJECT@@</h1>
  <p class="subtitle">One readable surface for entrypoints, module dependencies, exports, source fingerprints and effect policy. Built from the canonical Reaper project-check report.</p></div>
  <span class="status-pill @@STATUS_CLASS@@">PROJECT @@STATUS@@</span>
</section>
<section class="metrics">
  <div class="metric"><span>Entrypoints</span><strong>@@ENTRY_COUNT@@</strong></div>
  <div class="metric"><span>Modules inspected</span><strong>@@MODULE_COUNT@@</strong></div>
  <div class="metric"><span>Source closure</span><strong>@@SOURCE_BYTES@@</strong><span>bytes</span></div>
  <div class="metric"><span>Effects detected</span><strong>@@EFFECT_COUNT@@</strong></div>
</section>
<section class="section">
  <div class="section-head"><div><h2>Project pipeline</h2><p>What this artifact actually verifies — no simulated build stages.</p></div></div>
  <div class="panel"><div class="pipeline">
    <div class="stage"><strong><i class="dot"></i>Manifest</strong><span>Schema and project bounds</span></div>
    <div class="stage"><strong><i class="dot"></i>Entrypoints</strong><span>Source files resolved</span></div>
    <div class="stage @@CHECK_CLASS@@"><strong><i class="dot"></i>Import closure</strong><span>@@CHECK_LABEL@@</span></div>
    <div class="stage @@CHECK_CLASS@@"><strong><i class="dot"></i>Static analysis</strong><span>Parser, types and effects</span></div>
    <div class="stage pending"><strong><i class="dot"></i>Execution / native build</strong><span>Not run by this command</span></div>
  </div></div>
</section>
<section class="section">
  <div class="section-head"><div><h2>Dependency graph</h2><p>Arrows point from an importing module to its imported module.</p></div><span class="muted">@@EDGE_COUNT@@ edges</span></div>
  <div class="graph-wrap">@@GRAPH@@</div>
</section>
<section class="section">
  <div class="section-head"><div><h2>Entrypoints</h2><p>Root source units selected by reaper.project/v1.</p></div></div>
  <div class="entry-grid">@@ENTRIES@@</div>
</section>
<section class="section">
  <div class="section-head"><div><h2>Effect policy</h2><p>Static requirements across the inspected import closure, not capability grants.</p></div></div>
  <div class="panel policy-grid">
    <div class="policy-block"><h3>Detected effect closure</h3><div class="tags">@@EFFECTS@@</div></div>
    <div class="policy-block"><h3>Denied by project manifest</h3><div class="tags">@@DENIED@@</div></div>
  </div>
</section>
<section class="section">
  <div class="section-head"><div><h2>Module inventory</h2><p>Each record includes local effects, imports, exports, diagnostics and a SHA-256 fingerprint.</p></div></div>
  <div class="inventory-toolbar">
    <input class="search" id="module-search" type="search" placeholder="Filter modules, imports, exports, effects…" aria-label="Filter modules">
    <label class="toggle"><input id="failed-only" type="checkbox"> Failed modules only</label>
    <span class="muted" id="module-count">@@MODULE_COUNT@@ modules</span>
  </div>
  <div class="module-list" id="module-list">@@MODULES@@</div>
</section>
@@ERRORS@@
<section class="section">
  <div class="section-head"><div><h2>Integrity fingerprint</h2><p>Deterministic digest of the normalized project report graph.</p></div></div>
  <div class="panel digest">SHA-256 · @@DIGEST@@</div>
</section>
</main>
<footer class="footer"><span>REAPER PROJECT ATLAS · V1</span><span>Source is inspected, never executed. No network requests. No external assets.</span></footer>
</div>
<script>
(() => {
  const search = document.getElementById("module-search");
  const failedOnly = document.getElementById("failed-only");
  const cards = Array.from(document.querySelectorAll(".module-card"));
  const count = document.getElementById("module-count");
  const apply = () => {
    const query = search.value.trim().toLocaleLowerCase();
    let visible = 0;
    for (const card of cards) {
      const matchesText = card.dataset.search.includes(query);
      const matchesStatus = !failedOnly.checked || card.dataset.status === "FAIL";
      const show = matchesText && matchesStatus;
      card.hidden = !show;
      if (show) visible += 1;
    }
    count.textContent = visible + " / " + cards.length + " modules";
  };
  search.addEventListener("input", apply);
  failedOnly.addEventListener("change", apply);
  apply();
})();
</script>
</body>
</html>
"""

    replacements = {
        "PROJECT": _safe(project),
        "STATUS": state,
        "STATUS_CLASS": "good" if ok else "bad",
        "ENTRY_COUNT": str(len(entry_names)),
        "MODULE_COUNT": f"{module_count:,}",
        "SOURCE_BYTES": f"{total_bytes:,}",
        "EFFECT_COUNT": str(len(set(str(value) for value in effect_closure))),
        "CHECK_CLASS": "good" if ok else "bad",
        "CHECK_LABEL": "Passed" if ok else "Review diagnostics",
        "EDGE_COUNT": str(len(edges)),
        "GRAPH": _graph_svg(modules, edges, entry_names),
        "ENTRIES": entry_markup,
        "EFFECTS": effect_markup,
        "DENIED": denied_markup,
        "MODULES": module_markup,
        "ERRORS": error_section,
        "DIGEST": _safe(digest_text),
    }

    import re

    return re.sub(
        r"@@([A-Z_]+)@@",
        lambda match: replacements.get(match.group(1), ""),
        template,
    )


def write_project_atlas(report: dict[str, Any], output_path: str | Path) -> Path:
    """Write an HTML atlas without allowing project inputs to be overwritten."""
    target = Path(output_path).expanduser().resolve()
    if target.suffix.casefold() not in {".html", ".htm"}:
        raise ProjectAtlasError("Atlas output must use an .html or .htm extension")

    protected: set[Path] = set()
    manifest = report.get("manifest")
    if isinstance(manifest, str) and manifest:
        manifest_path = Path(manifest).expanduser().resolve()
        protected.add(manifest_path)
        project_root = manifest_path.parent
        entrypoints = report.get("entrypoints", [])
        if isinstance(entrypoints, list):
            for item in entrypoints:
                if isinstance(item, dict) and isinstance(item.get("entrypoint"), str):
                    protected.add((project_root / item["entrypoint"]).resolve())
        modules = report.get("modules", {})
        if isinstance(modules, dict):
            for name in modules:
                if isinstance(name, str) and not name.startswith("reaper-stdlib/"):
                    protected.add((project_root / name).resolve())

    if target in protected:
        raise ProjectAtlasError(
            f"Atlas output would overwrite a project input: {target}"
        )

    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text(render_project_atlas(report), encoding="utf-8")
    return target
