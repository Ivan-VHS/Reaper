"""Offline visual atlas for a checked multi-file Reaper project.

The atlas is a presentation of the existing static project-check report. It does
not execute source, change project policy, or claim a native build succeeded.
"""
from __future__ import annotations

from html import escape
from pathlib import Path
from typing import Any


ATLAS_SCHEMA = "reaper.project-atlas/v1"


def create_project_atlas(report: dict[str, Any]) -> dict[str, Any]:
    """Create a stable, portable atlas document from a project-check report."""
    modules = report.get("modules", {})
    if not isinstance(modules, dict):
        modules = {}
    edges = report.get("edges", [])
    if not isinstance(edges, list):
        edges = []
    entrypoints = report.get("entrypoints", [])
    if not isinstance(entrypoints, list):
        entrypoints = []

    manifest = report.get("manifest")
    manifest_name = Path(str(manifest)).name if manifest else "reaper.project.json"
    module_count = len(modules)
    edge_count = len(edges)
    total_source_bytes = report.get("total_source_bytes", 0)
    if type(total_source_bytes) is not int or total_source_bytes < 0:
        total_source_bytes = 0

    return {
        "schema": ATLAS_SCHEMA,
        "project": str(report.get("project") or "Unnamed Reaper project"),
        "manifest": manifest_name,
        "status": "PASS" if report.get("ok") is True else "FAIL",
        "summary": {
            "entrypoint_count": len(entrypoints),
            "module_count": module_count,
            "edge_count": edge_count,
            "total_source_bytes": total_source_bytes,
        },
        "entrypoints": entrypoints,
        "modules": {key: modules[key] for key in sorted(modules)},
        "edges": sorted(
            (
                {"source": str(edge.get("source", "")), "target": str(edge.get("target", ""))}
                for edge in edges
                if isinstance(edge, dict)
            ),
            key=lambda edge: (edge["source"], edge["target"]),
        ),
        "effect_closure": sorted(set(report.get("effect_closure", []))),
        "denied_effects": sorted(set(report.get("denied_effects", []))),
        "graph_sha256": str(report.get("graph_sha256") or ""),
        "errors": [str(item) for item in report.get("errors", [])],
    }


def _format_bytes(value: int) -> str:
    if value < 1024:
        return f"{value} B"
    if value < 1024 * 1024:
        return f"{value / 1024:.1f} KB"
    return f"{value / (1024 * 1024):.2f} MB"


def _shorten(value: str, limit: int = 52) -> str:
    if len(value) <= limit:
        return value
    return value[: limit - 1] + "…"


def _render_graph(atlas: dict[str, Any]) -> str:
    modules: dict[str, dict[str, Any]] = atlas["modules"]
    edges: list[dict[str, str]] = atlas["edges"]
    entrypoint_names = {
        item.get("entrypoint")
        for item in atlas["entrypoints"]
        if isinstance(item, dict)
    }
    names = list(modules)
    if not names:
        return (
            '<div class="empty-graph">No module graph is available. '
            "Check the manifest and project diagnostics below.</div>"
        )

    node_width = 420
    node_height = 84
    column_gap = 44
    row_step = 118
    left = 24
    width = left * 2 + node_width * 2 + column_gap
    row_count = (len(names) + 1) // 2
    height = 40 + row_count * row_step + 24
    positions: dict[str, tuple[int, int]] = {
        name: (
            left + (index % 2) * (node_width + column_gap),
            28 + (index // 2) * row_step,
        )
        for index, name in enumerate(names)
    }

    paths: list[str] = []
    for edge in edges:
        source = edge["source"]
        target = edge["target"]
        if source not in positions or target not in positions:
            continue
        sx, sy = positions[source]
        tx, ty = positions[target]
        if ty == sy:
            if tx >= sx:
                start_x, end_x = sx + node_width, tx
            else:
                start_x, end_x = sx, tx + node_width
            start_y = end_y = sy + node_height // 2
            bend = max(24, abs(end_x - start_x) // 2)
            path_data = (
                f"M {start_x} {start_y} "
                f"C {start_x + bend} {start_y}, {end_x - bend} {end_y}, {end_x} {end_y}"
            )
        else:
            if ty > sy:
                start_x, start_y = sx + node_width // 2, sy + node_height
                end_x, end_y = tx + node_width // 2, ty
            else:
                start_x, start_y = sx + node_width // 2, sy
                end_x, end_y = tx + node_width // 2, ty + node_height
            bend = max(28, abs(end_y - start_y) // 2)
            path_data = (
                f"M {start_x} {start_y} "
                f"C {start_x} {start_y + bend}, {end_x} {end_y - bend}, {end_x} {end_y}"
            )
        paths.append(f'<path class="edge" d="{path_data}" marker-end="url(#atlas-arrow)" />')

    nodes: list[str] = []
    for name in names:
        x, y = positions[name]
        record = modules[name]
        is_entrypoint = name in entrypoint_names
        state = "ok" if record.get("ok") else "bad"
        label = escape(_shorten(name), quote=True)
        detail = escape(
            f'{record.get("size_bytes", 0)} bytes · '
            f'{len(record.get("imports", []))} imports · '
            f'{", ".join(record.get("local_effects", [])) or "pure"}'
        )
        nodes.append(
            f'<g class="graph-node {state} {"entry" if is_entrypoint else ""}" '
            f'transform="translate({x} {y})">'
            f'<rect width="{node_width}" height="{node_height}" rx="12" />'
            f'<circle cx="18" cy="20" r="5" />'
            f'<text class="node-title" x="34" y="25">{label}</text>'
            f'<text class="node-detail" x="18" y="55">{detail}</text>'
            "</g>"
        )

    return (
        f'<svg class="dependency-graph" viewBox="0 0 {width} {height}" '
        'role="img" aria-labelledby="graph-title graph-desc">'
        '<title id="graph-title">Reaper source dependency graph</title>'
        '<desc id="graph-desc">Each card is a statically checked Reaper source module. '
        "Arrows point from an importing module to its dependency.</desc>"
        "<defs><marker id=\"atlas-arrow\" markerWidth=\"8\" markerHeight=\"8\" "
        'refX="6" refY="3" orient="auto">'
        '<path d="M0,0 L0,6 L6,3 z" class="arrow-head" /></marker></defs>'
        + "".join(paths)
        + "".join(nodes)
        + "</svg>"
    )


def render_project_atlas_html(atlas: dict[str, Any]) -> str:
    """Render a self-contained HTML view with no CDN, server, or external assets."""
    project = escape(str(atlas.get("project", "Unnamed Reaper project")))
    manifest = escape(str(atlas.get("manifest", "reaper.project.json")))
    status = str(atlas.get("status", "FAIL"))
    status_class = "pass" if status == "PASS" else "fail"
    summary = atlas.get("summary", {})
    modules: dict[str, dict[str, Any]] = atlas.get("modules", {})
    entrypoints = atlas.get("entrypoints", [])
    effects = atlas.get("effect_closure", [])
    denied = set(atlas.get("denied_effects", []))
    errors = atlas.get("errors", [])
    graph_sha256 = escape(str(atlas.get("graph_sha256", "")))

    stat_cards = "".join(
        f'<div class="stat"><span>{label}</span><strong>{value}</strong></div>'
        for label, value in (
            ("Entry points", summary.get("entrypoint_count", 0)),
            ("Source modules", summary.get("module_count", 0)),
            ("Import links", summary.get("edge_count", 0)),
            ("Source footprint", _format_bytes(summary.get("total_source_bytes", 0))),
        )
    )

    entry_rows = "".join(
        '<li><code>' + escape(str(item.get("entrypoint", "unknown")))
        + '</code><span class="state '
        + ("pass" if item.get("ok") else "fail")
        + '">' + ("CHECKED" if item.get("ok") else "BLOCKED") + "</span></li>"
        for item in entrypoints
        if isinstance(item, dict)
    ) or '<li class="muted">No entry points were resolved.</li>'

    effect_tags = "".join(
        f'<span class="tag {"denied" if effect in denied else ""}">{escape(str(effect))}</span>'
        for effect in effects
    ) or '<span class="muted">No host effects detected.</span>'

    module_cards: list[str] = []
    for name, record in modules.items():
        imports = record.get("imports", [])
        local_effects = record.get("local_effects", [])
        fingerprint = str(record.get("source_sha256", ""))
        state = bool(record.get("ok"))
        search_text = " ".join([name, *imports, *local_effects]).casefold()
        import_text = "".join(f"<code>{escape(str(target))}</code>" for target in imports)
        if not import_text:
            import_text = '<span class="muted">No imports</span>'
        effect_text = "".join(
            f'<span class="tag">{escape(str(effect))}</span>' for effect in local_effects
        ) or '<span class="muted">pure module</span>'
        module_cards.append(
            f'<article class="module-card" data-module="{escape(search_text, quote=True)}">'
            '<div class="module-top"><div>'
            f'<div class="module-path">{escape(name)}</div>'
            f'<div class="module-meta">{_format_bytes(int(record.get("size_bytes", 0)))} · '
            f'{len(imports)} import(s)</div>'
            '</div><span class="state '
            + ("pass" if state else "fail")
            + '">' + ("VALID" if state else "REVIEW") + "</span></div>"
            f'<div class="module-effects">{effect_text}</div>'
            f'<div class="module-imports">{import_text}</div>'
            + (f'<div class="fingerprint">SHA-256 · {escape(fingerprint[:16])}…</div>' if fingerprint else "")
            + "</article>"
        )

    if module_cards:
        cards_html = "".join(module_cards)
    else:
        cards_html = '<div class="empty-graph">No source modules were admitted to the graph.</div>'

    error_html = "".join(
        f'<li>{escape(str(error))}</li>' for error in errors
    ) or '<li class="muted">No project-check errors.</li>'

    denial_html = "".join(
        f'<span class="tag denied">{escape(effect)}</span>'
        for effect in sorted(denied)
    ) or '<span class="muted">No denied effects configured.</span>'

    graph = _render_graph(atlas)
    return f"""<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="color-scheme" content="dark">
<title>{project} · Reaper Project Atlas</title>
<style>
:root {{
  color-scheme: dark;
  --bg: #10110f;
  --panel: #191b17;
  --panel-raised: #20231d;
  --line: #34382e;
  --text: #f4f4ed;
  --muted: #9da293;
  --accent: #f0e34a;
  --green: #9fd6a2;
  --red: #f0a09a;
}}
* {{ box-sizing: border-box; }}
body {{
  margin: 0; background: var(--bg); color: var(--text);
  font: 14px/1.5 Inter, ui-sans-serif, system-ui, -apple-system, "Segoe UI", sans-serif;
}}
a {{ color: inherit; }}
.shell {{ max-width: 1440px; margin: 0 auto; padding: 34px clamp(18px, 4vw, 54px) 60px; }}
.topline {{ display:flex; justify-content:space-between; align-items:center; gap:18px; color:var(--muted); text-transform:uppercase; letter-spacing:.14em; font-size:11px; }}
.brand {{ color:var(--accent); font-weight:800; }}
.hero {{ display:flex; justify-content:space-between; align-items:flex-end; gap:24px; margin:38px 0 28px; }}
h1 {{ margin:0; font-size:clamp(32px, 5vw, 58px); line-height:1.02; letter-spacing:-.045em; }}
.subtitle {{ margin:12px 0 0; color:var(--muted); }}
.state {{ display:inline-flex; align-items:center; border:1px solid var(--line); border-radius:999px; padding:4px 9px; font-size:10px; font-weight:800; letter-spacing:.08em; white-space:nowrap; }}
.state.pass {{ color:var(--green); border-color:#496b4b; }}
.state.fail {{ color:var(--red); border-color:#794b48; }}
.stats {{ display:grid; grid-template-columns:repeat(4,minmax(0,1fr)); gap:12px; margin:24px 0 36px; }}
.stat {{ padding:17px 18px; background:var(--panel); border:1px solid var(--line); border-radius:14px; }}
.stat span {{ display:block; color:var(--muted); font-size:11px; text-transform:uppercase; letter-spacing:.1em; }}
.stat strong {{ display:block; margin-top:8px; font-size:25px; letter-spacing:-.03em; }}
.section {{ margin-top:30px; }}
.section-head {{ display:flex; justify-content:space-between; align-items:baseline; gap:16px; margin-bottom:14px; }}
h2 {{ margin:0; font-size:18px; letter-spacing:-.02em; }}
.eyebrow {{ color:var(--muted); font-size:11px; }}
.panel {{ background:var(--panel); border:1px solid var(--line); border-radius:16px; padding:18px; }}
.graph-wrap {{ overflow:auto; border-radius:10px; background:#131510; }}
.dependency-graph {{ display:block; width:100%; min-width:540px; height:auto; }}
.edge {{ fill:none; stroke:#777d66; stroke-width:1.8; opacity:.8; }}
.arrow-head {{ fill:#a8ad94; }}
.graph-node rect {{ fill:var(--panel-raised); stroke:#555c47; stroke-width:1.2; }}
.graph-node.entry rect {{ stroke:var(--accent); stroke-width:1.8; }}
.graph-node circle {{ fill:var(--green); }}
.graph-node.bad circle {{ fill:var(--red); }}
.node-title {{ fill:var(--text); font-size:13px; font-weight:700; }}
.node-detail {{ fill:var(--muted); font-size:11px; }}
.columns {{ display:grid; grid-template-columns: minmax(0,1.2fr) minmax(280px,.8fr); gap:14px; }}
.entry-list, .error-list {{ margin:0; padding:0; list-style:none; }}
.entry-list li {{ display:flex; justify-content:space-between; gap:12px; align-items:center; padding:10px 0; border-bottom:1px solid var(--line); }}
.entry-list li:last-child {{ border:0; }}
code {{ color:#e5e6d8; font:12px/1.5 ui-monospace, SFMono-Regular, Consolas, monospace; overflow-wrap:anywhere; }}
.tags {{ display:flex; flex-wrap:wrap; gap:7px; }}
.tag {{ display:inline-flex; padding:4px 8px; border-radius:7px; background:#2a2d24; color:#d7dacb; font-size:11px; }}
.tag.denied {{ background:#402622; color:#ffc0a8; }}
.muted {{ color:var(--muted); }}
.module-toolbar {{ display:flex; justify-content:space-between; align-items:center; gap:14px; margin-bottom:12px; }}
input[type=search] {{ width:min(360px,100%); padding:10px 12px; border:1px solid var(--line); border-radius:9px; background:var(--panel); color:var(--text); outline:none; }}
input[type=search]:focus {{ border-color:var(--accent); }}
.module-grid {{ display:grid; grid-template-columns:repeat(2,minmax(0,1fr)); gap:10px; }}
.module-card {{ min-width:0; padding:15px; background:var(--panel); border:1px solid var(--line); border-radius:13px; }}
.module-top {{ display:flex; justify-content:space-between; gap:12px; align-items:flex-start; }}
.module-path {{ font-weight:700; overflow-wrap:anywhere; }}
.module-meta, .fingerprint {{ color:var(--muted); font-size:11px; margin-top:4px; }}
.module-effects, .module-imports {{ display:flex; flex-wrap:wrap; gap:6px; margin-top:12px; }}
.module-imports code {{ padding:3px 6px; border:1px solid var(--line); border-radius:6px; }}
.error-list li {{ padding:8px 0; border-bottom:1px solid var(--line); overflow-wrap:anywhere; }}
.error-list li:last-child {{ border:0; }}
.hash {{ color:var(--muted); font:11px/1.6 ui-monospace, SFMono-Regular, Consolas, monospace; overflow-wrap:anywhere; }}
.footer {{ margin-top:40px; padding-top:18px; border-top:1px solid var(--line); display:flex; justify-content:space-between; gap:16px; color:var(--muted); font-size:11px; }}
.empty-graph {{ padding:28px; color:var(--muted); text-align:center; }}
[hidden] {{ display:none !important; }}
@media (max-width:800px) {{
  .stats {{ grid-template-columns:repeat(2,minmax(0,1fr)); }}
  .columns, .module-grid {{ grid-template-columns:1fr; }}
  .hero, .footer {{ align-items:flex-start; flex-direction:column; }}
}}
</style>
</head>
<body>
<main class="shell">
  <div class="topline"><span class="brand">REAPER / PROJECT ATLAS</span><span>Offline · Static analysis · {manifest}</span></div>
  <header class="hero">
    <div><h1>{project}</h1><p class="subtitle">One view of the source graph, entry points and declared effects.</p></div>
    <span class="state {status_class}">{status}</span>
  </header>
  <section class="stats" aria-label="Project summary">{stat_cards}</section>

  <section class="section">
    <div class="section-head"><h2>Dependency map</h2><span class="eyebrow">Imports point toward their dependencies</span></div>
    <div class="panel graph-wrap">{graph}</div>
  </section>

  <section class="section columns">
    <div class="panel">
      <div class="section-head"><h2>Entry points</h2><span class="eyebrow">{len(entrypoints)} declared</span></div>
      <ul class="entry-list">{entry_rows}</ul>
    </div>
    <div class="panel">
      <div class="section-head"><h2>Effect surface</h2><span class="eyebrow">Static closure</span></div>
      <div class="eyebrow">Detected effects</div><div class="tags" style="margin:9px 0 18px">{effect_tags}</div>
      <div class="eyebrow">Denied by project policy</div><div class="tags" style="margin-top:9px">{denial_html}</div>
    </div>
  </section>

  <section class="section">
    <div class="module-toolbar"><div><h2>Source modules</h2><span class="eyebrow">{len(modules)} nodes · source hashes</span></div>
      <input id="module-filter" type="search" placeholder="Filter modules, imports or effects…" aria-label="Filter source modules">
    </div>
    <div class="module-grid">{cards_html}</div>
  </section>

  <section class="section panel">
    <div class="section-head"><h2>Verification findings</h2><span class="eyebrow">{len(errors)} finding(s)</span></div>
    <ul class="error-list">{error_html}</ul>
  </section>

  <footer class="footer">
    <span>Generated by Reaper Project Atlas · no source execution</span>
    <span class="hash">Graph SHA-256 · {graph_sha256 or "not available"}</span>
  </footer>
</main>
<script>
(() => {{
  const field = document.getElementById("module-filter");
  if (!field) return;
  field.addEventListener("input", () => {{
    const query = field.value.trim().toLocaleLowerCase();
    document.querySelectorAll("[data-module]").forEach((card) => {{
      card.hidden = !card.dataset.module.includes(query);
    }});
  }});
}})();
</script>
</body>
</html>
"""
