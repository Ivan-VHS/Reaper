"""Generate a self-contained visual atlas for a checked Reaper project.

The atlas is a presentation layer over the existing project checker. It never
executes project code, invokes a compiler, or claims that unrun stages passed.
"""
from __future__ import annotations

import argparse
from collections import deque
import html
import json
from pathlib import Path
import webbrowser
from typing import Any

from .project_cli import REPORT_SCHEMA, ProjectCheckError, check_project

ATLAS_SCHEMA = "reaper.project-atlas/v1"
_NOT_RUN = "not_run"


def _escape(value: Any) -> str:
    return html.escape(str(value), quote=True)


def _pipeline(check: dict[str, Any], modules: list[dict[str, Any]]) -> list[dict[str, str]]:
    entrypoints = check.get("entrypoints", [])
    graph_ok = bool(modules) and all(item.get("error") is None for item in entrypoints)
    types_ok = bool(modules) and all(item.get("ok", False) for item in modules)
    denied = set(check.get("denied_effects", []))
    used = set(check.get("effect_closure", []))
    effects_ok = not bool(denied & used)
    effects_status = (
        "blocked" if denied & used
        else "passed" if graph_ok and types_ok
        else _NOT_RUN
    )
    return [
        {"id": "manifest", "label": "Project manifest", "status": "passed"},
        {
            "id": "imports",
            "label": "Import graph",
            "status": "passed" if graph_ok else "failed",
        },
        {
            "id": "types",
            "label": "Syntax & static analysis",
            "status": "passed" if types_ok else "failed",
        },
        {
            "id": "effects",
            "label": "Effect policy",
            "status": effects_status,
        },
        {"id": "backend", "label": "Native backend", "status": _NOT_RUN},
        {"id": "tests", "label": "Conformance tests", "status": _NOT_RUN},
        {"id": "runtime", "label": "Runtime execution", "status": _NOT_RUN},
    ]


def build_atlas(manifest_path: str | Path) -> dict[str, Any]:
    """Build a JSON-serializable atlas from the authoritative static checker."""
    check = check_project(manifest_path)
    entrypoints = sorted(
        item["entrypoint"] for item in check.get("entrypoints", [])
        if isinstance(item.get("entrypoint"), str)
    )
    modules = []
    for path, record in sorted(check.get("modules", {}).items()):
        modules.append({
            "path": path,
            "source_sha256": record.get("source_sha256"),
            "size_bytes": record.get("size_bytes", 0),
            "local_effects": sorted(record.get("local_effects", [])),
            "imports": sorted(record.get("imports", [])),
            "ok": bool(record.get("ok", False)),
            "entrypoint": path in entrypoints,
        })

    edges = sorted(
        (
            {"from": edge["from"], "to": edge["to"]}
            for edge in check.get("edges", [])
            if isinstance(edge, dict)
            and isinstance(edge.get("from"), str)
            and isinstance(edge.get("to"), str)
        ),
        key=lambda item: (item["from"], item["to"]),
    )
    atlas = {
        "schema": ATLAS_SCHEMA,
        "report_schema": REPORT_SCHEMA,
        "project": check.get("project", Path(manifest_path).parent.name),
        "manifest": check.get("manifest", str(manifest_path)),
        "status": "check_passed" if check.get("ok") else "issues",
        "check": {
            "ok": bool(check.get("ok")),
            "module_count": int(check.get("module_count", len(modules))),
            "total_source_bytes": int(check.get("total_source_bytes", 0)),
            "effect_closure": sorted(check.get("effect_closure", [])),
            "denied_effects": sorted(check.get("denied_effects", [])),
            "graph_sha256": check.get("graph_sha256"),
        },
        "entrypoints": entrypoints,
        "modules": modules,
        "edges": edges,
        "pipeline": _pipeline(check, modules),
        "errors": list(check.get("errors", [])),
    }
    return atlas


def failed_atlas(manifest_path: str | Path, message: str) -> dict[str, Any]:
    """Represent a manifest-level failure without fabricating project data."""
    return {
        "schema": ATLAS_SCHEMA,
        "report_schema": REPORT_SCHEMA,
        "project": Path(manifest_path).expanduser().parent.name,
        "manifest": str(Path(manifest_path).expanduser()),
        "status": "invalid",
        "check": {
            "ok": False,
            "module_count": 0,
            "total_source_bytes": 0,
            "effect_closure": [],
            "denied_effects": [],
            "graph_sha256": None,
        },
        "entrypoints": [],
        "modules": [],
        "edges": [],
        "pipeline": [
            {"id": "manifest", "label": "Project manifest", "status": "failed"},
            {"id": "imports", "label": "Import graph", "status": _NOT_RUN},
            {"id": "types", "label": "Syntax & static analysis", "status": _NOT_RUN},
            {"id": "effects", "label": "Effect policy", "status": _NOT_RUN},
            {"id": "backend", "label": "Native backend", "status": _NOT_RUN},
            {"id": "tests", "label": "Conformance tests", "status": _NOT_RUN},
            {"id": "runtime", "label": "Runtime execution", "status": _NOT_RUN},
        ],
        "errors": [message],
    }


def _graph_svg(atlas: dict[str, Any]) -> str:
    nodes = atlas.get("modules", [])
    edges = atlas.get("edges", [])
    if not nodes:
        return (
            '<div class="empty-graph">No resolved modules to draw. '
            'The manifest may be invalid or the import scan may have failed.</div>'
        )

    entrypoints = set(atlas.get("entrypoints", []))
    by_path = {item["path"]: item for item in nodes}
    adjacency: dict[str, list[str]] = {path: [] for path in by_path}
    for edge in edges:
        source, target = edge["from"], edge["to"]
        if source in by_path and target in by_path:
            adjacency[source].append(target)

    distance: dict[str, int] = {}
    queue: deque[str] = deque()
    for path in sorted(entrypoints):
        if path in by_path and path not in distance:
            distance[path] = 0
            queue.append(path)
    while queue:
        source = queue.popleft()
        for target in sorted(adjacency.get(source, [])):
            if target not in distance:
                distance[target] = distance[source] + 1
                queue.append(target)

    for path in sorted(by_path):
        if path not in distance:
            distance[path] = 0

    layers: dict[int, list[str]] = {}
    for path, depth in distance.items():
        layers.setdefault(depth, []).append(path)
    for paths in layers.values():
        paths.sort()

    node_width = 232
    node_height = 72
    x_gap = 310
    y_gap = 106
    margin_x = 28
    margin_y = 30
    positions: dict[str, tuple[int, int]] = {}
    for depth in sorted(layers):
        for row, path in enumerate(layers[depth]):
            positions[path] = (margin_x + depth * x_gap, margin_y + row * y_gap)

    width = max(x + node_width for x, _ in positions.values()) + margin_x
    height = max(y + node_height for _, y in positions.values()) + margin_y
    chunks = [
        f'<svg class="graph-svg" viewBox="0 0 {width} {height}" role="img" '
        'aria-label="Reaper module import graph">',
        '<defs><marker id="arrow" markerWidth="8" markerHeight="8" refX="7" refY="4" '
        'orient="auto"><path d="M0,0 L8,4 L0,8 z" fill="#777"/></marker></defs>',
    ]

    for edge in edges:
        source, target = edge["from"], edge["to"]
        if source not in positions or target not in positions:
            continue
        sx, sy = positions[source]
        tx, ty = positions[target]
        start_x, start_y = sx + node_width, sy + node_height // 2
        end_x, end_y = tx, ty + node_height // 2
        if end_x > start_x + 12:
            mid_x = (start_x + end_x) // 2
            path_data = (
                f"M {start_x} {start_y} C {mid_x} {start_y}, "
                f"{mid_x} {end_y}, {end_x} {end_y}"
            )
        else:
            bend_x = start_x + 22
            path_data = (
                f"M {start_x} {start_y} H {bend_x} V {end_y} H {end_x}"
            )
        chunks.append(
            f'<path class="edge" d="{path_data}" marker-end="url(#arrow)"/>'
        )

    for path in sorted(by_path):
        x, y = positions[path]
        item = by_path[path]
        entry = bool(item.get("entrypoint"))
        ok = bool(item.get("ok"))
        classes = "node entry" if entry else "node"
        if not ok:
            classes += " failed"
        label = path
        if len(label) > 30:
            label = "…" + label[-29:]
        subtitle = (
            f'{len(item.get("imports", []))} imports · '
            f'{len(item.get("local_effects", []))} local effects'
        )
        chunks.extend([
            f'<g class="{classes}"><title>{_escape(path)}</title>',
            f'<rect x="{x}" y="{y}" width="{node_width}" height="{node_height}" rx="13"/>',
            f'<text class="node-title" x="{x + 15}" y="{y + 29}">{_escape(label)}</text>',
            f'<text class="node-subtitle" x="{x + 15}" y="{y + 51}">{_escape(subtitle)}</text>',
            '</g>',
        ])
    chunks.append("</svg>")
    return "".join(chunks)


def render_atlas_html(atlas: dict[str, Any]) -> str:
    """Render a self-contained, network-free HTML dashboard."""
    check = atlas["check"]
    project = _escape(atlas.get("project", "Reaper project"))
    status = atlas.get("status", "issues")
    status_label = "CHECK PASSED" if status == "check_passed" else (
        "MANIFEST INVALID" if status == "invalid" else "CHECK HAS ISSUES"
    )
    status_class = "good" if status == "check_passed" else "bad"
    bytes_label = f'{check.get("total_source_bytes", 0):,}'.replace(",", " ")
    digest = check.get("graph_sha256") or "not available"

    stats = [
        ("Modules", check.get("module_count", 0)),
        ("Entrypoints", len(atlas.get("entrypoints", []))),
        ("Source bytes", bytes_label),
        ("Import edges", len(atlas.get("edges", []))),
    ]
    stat_html = "".join(
        f'<article class="stat"><span>{_escape(label)}</span>'
        f'<strong>{_escape(value)}</strong></article>'
        for label, value in stats
    )

    stages = []
    for stage in atlas.get("pipeline", []):
        state = stage.get("status", _NOT_RUN)
        state_label = {
            "passed": "VERIFIED",
            "failed": "FAILED",
            "blocked": "BLOCKED",
            _NOT_RUN: "NOT RUN",
        }.get(state, state.upper())
        stages.append(
            f'<div class="stage"><span class="stage-dot { _escape(state) }"></span>'
            f'<div><strong>{_escape(stage.get("label", ""))}</strong>'
            f'<small>{_escape(state_label)}</small></div></div>'
        )

    module_cards = []
    for item in atlas.get("modules", []):
        state = "PASS" if item.get("ok") else "ISSUES"
        flags = []
        if item.get("entrypoint"):
            flags.append('<span class="pill accent">ENTRY</span>')
        flags.append(
            f'<span class="pill {"good" if item.get("ok") else "bad"}">{state}</span>'
        )
        local_effects = ", ".join(item.get("local_effects", [])) or "none"
        imports = item.get("imports", [])
        import_label = ", ".join(imports) if imports else "no imports"
        digest_short = (item.get("source_sha256") or "—")[:16]
        module_cards.append(
            '<article class="module-card">'
            f'<div class="module-top"><strong>{_escape(item.get("path"))}</strong>'
            f'<div>{"".join(flags)}</div></div>'
            f'<p>{len(imports)} imports · {_escape(item.get("size_bytes", 0))} bytes</p>'
            f'<p class="muted">Effects: {_escape(local_effects)}</p>'
            f'<p class="muted">Imports: {_escape(import_label)}</p>'
            f'<code>sha256 · {_escape(digest_short)}…</code>'
            '</article>'
        )

    errors = atlas.get("errors", [])
    error_html = (
        '<div class="issue-list">' + "".join(
            f'<div class="issue">{_escape(message)}</div>' for message in errors
        ) + '</div>'
        if errors else '<div class="clean-state">No project-check issues reported.</div>'
    )
    effects = check.get("effect_closure", [])
    denied = check.get("denied_effects", [])
    effect_html = (
        "".join(f'<span class="pill">{_escape(effect)}</span>' for effect in effects)
        if effects else '<span class="muted">No effects reported</span>'
    )
    denied_html = (
        "".join(f'<span class="pill bad">{_escape(effect)}</span>' for effect in denied)
        if denied else '<span class="muted">No denied effects configured</span>'
    )

    return f"""<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="color-scheme" content="dark">
<title>Reaper Atlas — {project}</title>
<style>
:root{{--bg:#0b0b0b;--panel:#141414;--panel-2:#1b1b1b;--line:#303030;
--text:#f5f5f2;--muted:#a2a29c;--accent:#f4d321;--green:#91d5a5;
--red:#ff9b91;--grey:#777;}}
*{{box-sizing:border-box}}
body{{margin:0;background:var(--bg);color:var(--text);font:14px/1.5
Inter,ui-sans-serif,system-ui,-apple-system,"Segoe UI",sans-serif}}
main{{max-width:1440px;margin:0 auto;padding:34px 26px 64px}}
header{{display:flex;align-items:flex-end;justify-content:space-between;gap:24px;
border-bottom:1px solid var(--line);padding-bottom:24px}}
.eyebrow{{color:var(--accent);font-size:11px;font-weight:800;letter-spacing:.18em;
text-transform:uppercase}}
h1{{font-size:clamp(32px,5vw,58px);line-height:1;margin:12px 0 10px;letter-spacing:-.055em}}
.subtitle,.muted{{color:var(--muted)}}
.status{{padding:9px 13px;border:1px solid var(--line);border-radius:999px;
font-size:11px;font-weight:800;letter-spacing:.08em;white-space:nowrap}}
.status.good{{color:var(--green);border-color:#45664d}}
.status.bad{{color:var(--red);border-color:#70433e}}
.stats{{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:12px;margin:22px 0 32px}}
.stat,.panel{{background:var(--panel);border:1px solid var(--line);border-radius:16px}}
.stat{{padding:17px 18px}}.stat span{{display:block;color:var(--muted);font-size:12px}}
.stat strong{{display:block;font-size:27px;margin-top:3px;letter-spacing:-.04em}}
section{{margin-top:30px}}.section-head{{display:flex;justify-content:space-between;
align-items:baseline;gap:16px;margin-bottom:13px}}
h2{{font-size:17px;margin:0;letter-spacing:-.02em}}.hint{{color:var(--muted);font-size:12px}}
.panel{{padding:18px;overflow:auto}}.graph-svg{{display:block;min-width:100%;height:auto;
max-height:760px}}.edge{{fill:none;stroke:#777;stroke-width:1.5;opacity:.75}}
.node rect{{fill:#191919;stroke:#555;stroke-width:1.2}}
.node.entry rect{{stroke:var(--accent);stroke-width:2}}
.node.failed rect{{stroke:var(--red)}}
.node-title{{fill:var(--text);font-size:13px;font-weight:700}}
.node-subtitle{{fill:var(--muted);font-size:10px}}
.empty-graph,.clean-state{{padding:20px;color:var(--muted);border:1px dashed var(--line);
border-radius:12px}}
.pipeline{{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:10px}}
.stage{{display:flex;align-items:center;gap:10px;background:var(--panel);border:1px solid var(--line);
border-radius:12px;padding:13px}}.stage strong{{display:block;font-size:12px}}
.stage small{{display:block;color:var(--muted);font-size:10px;letter-spacing:.08em;margin-top:3px}}
.stage-dot{{width:9px;height:9px;border-radius:50%;background:var(--grey);flex:none}}
.stage-dot.passed{{background:var(--green)}}.stage-dot.failed,.stage-dot.blocked{{background:var(--red)}}
.module-grid{{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:10px}}
.module-card{{background:var(--panel);border:1px solid var(--line);border-radius:13px;padding:15px;
min-width:0}}.module-top{{display:flex;justify-content:space-between;align-items:flex-start;gap:10px}}
.module-top strong{{overflow-wrap:anywhere;font-size:13px}}.module-card p{{margin:7px 0 0;
font-size:11px;color:var(--muted);overflow-wrap:anywhere}}
.module-card code{{display:block;margin-top:10px;color:#d7d7cf;font-size:10px}}
.pill{{display:inline-block;border:1px solid var(--line);border-radius:999px;padding:3px 7px;
font-size:9px;letter-spacing:.06em;margin:2px;white-space:nowrap}}
.pill.accent{{border-color:#8a7911;color:var(--accent)}}.pill.good{{color:var(--green)}}
.pill.bad{{color:var(--red);border-color:#70433e}}
.issue-list{{display:grid;gap:8px}}.issue{{padding:12px 14px;background:#211413;
border:1px solid #56312e;border-radius:10px;color:#ffd0ca;overflow-wrap:anywhere}}
.split{{display:grid;grid-template-columns:1fr 1fr;gap:12px}}
.mini-panel{{background:var(--panel);border:1px solid var(--line);border-radius:13px;padding:15px}}
.mini-panel h3{{margin:0 0 10px;font-size:12px;color:var(--muted);text-transform:uppercase;
letter-spacing:.1em}}.digest{{font:11px ui-monospace,SFMono-Regular,Consolas,monospace;
color:var(--muted);overflow-wrap:anywhere}}footer{{margin-top:42px;padding-top:16px;
border-top:1px solid var(--line);font-size:11px;color:var(--muted)}}
@media(max-width:850px){{.stats{{grid-template-columns:repeat(2,minmax(0,1fr))}}
.pipeline{{grid-template-columns:repeat(2,minmax(0,1fr))}}}}
@media(max-width:600px){{main{{padding:24px 14px}}header{{align-items:flex-start;flex-direction:column}}
.module-grid,.split{{grid-template-columns:1fr}}}}
</style>
</head>
<body><main>
<header>
  <div><div class="eyebrow">Reaper · Project Intelligence</div>
  <h1>Atlas<span style="color:var(--accent)">.</span></h1>
  <div class="subtitle">{project} · {len(atlas.get("entrypoints", []))} entrypoint(s)</div></div>
  <div class="status {status_class}">{status_label}</div>
</header>
<div class="stats">{stat_html}</div>
<section>
  <div class="section-head"><h2>01 / Module topology</h2>
  <span class="hint">Solid arrows = declared imports · yellow border = entrypoint</span></div>
  <div class="panel">{_graph_svg(atlas)}</div>
</section>
<section>
  <div class="section-head"><h2>02 / Pipeline integrity</h2>
  <span class="hint">Unexecuted stages remain explicitly unverified</span></div>
  <div class="pipeline">{"".join(stages)}</div>
</section>
<section>
  <div class="section-head"><h2>03 / Module registry</h2>
  <span class="hint">{len(atlas.get("modules", []))} resolved source module(s)</span></div>
  <div class="module-grid">{"".join(module_cards) if module_cards else '<div class="empty-graph">No module records.</div>'}</div>
</section>
<section>
  <div class="section-head"><h2>04 / Effects & policy</h2><span class="hint">Static declaration/inference summary</span></div>
  <div class="split">
    <div class="mini-panel"><h3>Effect closure</h3>{effect_html}</div>
    <div class="mini-panel"><h3>Denied by manifest</h3>{denied_html}</div>
  </div>
</section>
<section>
  <div class="section-head"><h2>05 / Findings</h2><span class="hint">{len(errors)} item(s)</span></div>
  {error_html}
</section>
<section>
  <div class="section-head"><h2>06 / Provenance</h2><span class="hint">Deterministic graph identity</span></div>
  <div class="panel digest">SHA-256 · {_escape(digest)}</div>
</section>
<footer>
  Generated by Reaper Project Atlas · {ATLAS_SCHEMA}<br>
  Read-only analysis. No project code was executed. Native build, conformance tests and runtime
  remain NOT RUN until their own verified services are connected.
</footer>
</main></body></html>
"""


def _atomic_write(path: Path, content: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_name(path.name + ".tmp")
    try:
        temporary.write_text(content, encoding="utf-8", newline="\n")
        temporary.replace(path)
    finally:
        try:
            temporary.unlink()
        except FileNotFoundError:
            pass


def write_atlas(atlas: dict[str, Any], output_dir: str | Path) -> tuple[Path, Path]:
    """Atomically write the HTML dashboard and its machine-readable source report."""
    root = Path(output_dir).expanduser()
    root.mkdir(parents=True, exist_ok=True)
    if root.is_symlink() or not root.is_dir():
        raise OSError("atlas output path must be a real directory")
    root = root.resolve()
    html_path = root / "index.html"
    json_path = root / "project-atlas.json"
    serialized = json.dumps(
        atlas, ensure_ascii=False, sort_keys=True, indent=2, allow_nan=False
    ) + "\n"
    _atomic_write(json_path, serialized)
    _atomic_write(html_path, render_atlas_html(atlas))
    return html_path, json_path


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="reaper project atlas",
        description="Create a self-contained visual map of a Reaper project.",
    )
    parser.add_argument("manifest", type=Path, help="path to reaper.project.json")
    parser.add_argument(
        "--out", type=Path, default=Path("build/reaper-atlas"),
        help="output directory (default: build/reaper-atlas)",
    )
    parser.add_argument(
        "--open", action="store_true",
        help="open the generated local HTML atlas in the default browser",
    )
    args = parser.parse_args(argv)

    try:
        atlas = build_atlas(args.manifest)
    except (ProjectCheckError, OSError, UnicodeError, ValueError) as error:
        atlas = failed_atlas(args.manifest, f"{type(error).__name__}: {error}")

    try:
        html_path, json_path = write_atlas(atlas, args.out)
    except OSError as error:
        parser.error(f"cannot write atlas: {error}")

    ok = bool(atlas.get("check", {}).get("ok"))
    print(
        f"Reaper Atlas: {atlas.get('project', args.manifest.parent.name)} · "
        f"{atlas.get('check', {}).get('module_count', 0)} module(s)"
    )
    print(f"HTML: {html_path}")
    print(f"JSON: {json_path}")
    print("REAPER_PROJECT_ATLAS_V1:" + ("PASS" if ok else "FAIL"))
    if args.open:
        webbrowser.open(html_path.resolve().as_uri())
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
