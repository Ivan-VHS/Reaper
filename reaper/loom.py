"""Reaper Loom: a static, non-executing project fabric dashboard."""

from __future__ import annotations

import argparse
import html
import json
import os
from pathlib import Path, PurePosixPath
import re
import sys
import tempfile
from typing import Any

from .project_cli import ProjectCheckError, check_project
from .syntax_profiles import supported_source_extensions


def inspect_project(path: str | Path) -> tuple[dict[str, Any], Path]:
    """Inspect a project manifest or a single source file without executing it.

    A source-file input is treated as the sole entrypoint of a temporary
    project manifest located beside that source. Imports remain confined by
    the existing project checker to the source directory and packaged stdlib.
    """
    candidate = Path(path).expanduser().resolve()
    if not candidate.is_file():
        raise ProjectCheckError(f"project input is not a file: {candidate}")

    if candidate.suffix.casefold() not in supported_source_extensions():
        return check_project(candidate, include_modules=True), candidate.parent

    manifest = {
        "schema": "reaper.project/v1",
        "name": candidate.stem,
        "entrypoints": [candidate.name],
    }
    temporary_path: Path | None = None
    try:
        with tempfile.NamedTemporaryFile(
            mode="w",
            encoding="utf-8",
            newline="\n",
            prefix=".reaper-loom-",
            suffix=".json",
            dir=candidate.parent,
            delete=False,
        ) as temporary:
            json.dump(manifest, temporary, ensure_ascii=False, sort_keys=True)
            temporary.write("\n")
            temporary_path = Path(temporary.name)
        return check_project(temporary_path, include_modules=True), candidate.parent
    finally:
        if temporary_path is not None:
            try:
                temporary_path.unlink()
            except FileNotFoundError:
                pass


def _display_path(value: str, project_root: Path) -> str:
    """Convert an absolute checker path into a stable project-relative label."""
    candidate = Path(value)
    if not candidate.is_absolute():
        return PurePosixPath(value.replace("\\", "/")).as_posix()

    resolved = candidate.resolve()
    try:
        return resolved.relative_to(project_root).as_posix()
    except ValueError:
        standard_library = (Path(__file__).resolve().parent / "stdlib").resolve()
        try:
            return "reaper-stdlib/" + resolved.relative_to(standard_library).as_posix()
        except ValueError:
            return "external/" + resolved.name


def _graph_data(report: dict[str, Any], project_root: Path) -> tuple[list[dict[str, Any]], list[tuple[str, str]]]:
    raw_modules = report.get("modules", {})
    nodes: dict[str, dict[str, Any]] = {}

    for source_path, record in sorted(raw_modules.items()):
        key = PurePosixPath(source_path.replace("\\", "/")).as_posix()
        nodes[key] = {
            "path": key,
            "ok": bool(record.get("ok")),
            "missing": False,
            "entrypoint": False,
            "size_bytes": int(record.get("size_bytes", 0)),
            "source_sha256": str(record.get("source_sha256", "")),
            "local_effects": sorted(record.get("local_effects", [])),
            "imports": [],
        }

    entrypoints = {
        str(item.get("entrypoint"))
        for item in report.get("entrypoints", [])
        if item.get("entrypoint")
    }
    for entrypoint in entrypoints:
        nodes.setdefault(entrypoint, {
            "path": entrypoint,
            "ok": False,
            "missing": True,
            "entrypoint": True,
            "size_bytes": 0,
            "source_sha256": "",
            "local_effects": [],
            "imports": [],
        })
        nodes[entrypoint]["entrypoint"] = True

    edges: set[tuple[str, str]] = set()
    for source_path, record in sorted(raw_modules.items()):
        source = PurePosixPath(source_path.replace("\\", "/")).as_posix()
        for imported_path in record.get("imports", []):
            target = _display_path(str(imported_path), project_root)
            if not target:
                continue
            nodes.setdefault(target, {
                "path": target,
                "ok": False,
                "missing": True,
                "entrypoint": False,
                "size_bytes": 0,
                "source_sha256": "",
                "local_effects": [],
                "imports": [],
            })
            edges.add((source, target))
            nodes[source]["imports"].append(target)

    adjacency: dict[str, list[str]] = {key: [] for key in nodes}
    for source, target in sorted(edges):
        adjacency.setdefault(source, []).append(target)

    depth: dict[str, int] = {key: 0 for key in entrypoints}
    pending = list(sorted(entrypoints))
    while pending:
        source = pending.pop(0)
        for target in adjacency.get(source, []):
            next_depth = depth[source] + 1
            if target not in depth or next_depth < depth[target]:
                depth[target] = next_depth
                pending.append(target)

    fallback_depth = max(depth.values(), default=0) + 1
    columns: dict[int, list[str]] = {}
    for key in sorted(nodes):
        columns.setdefault(depth.get(key, fallback_depth), []).append(key)

    positions: dict[str, tuple[int, int]] = {}
    for level, paths in sorted(columns.items()):
        for index, key in enumerate(paths):
            positions[key] = (32 + level * 292, 34 + index * 96)

    svg_width = max(520, 64 + (max(columns, default=0) + 1) * 292)
    svg_height = max(190, 68 + max((len(paths) for paths in columns.values()), default=0) * 96)

    edge_markup: list[str] = []
    for source, target in sorted(edges):
        if source not in positions or target not in positions:
            continue
        sx, sy = positions[source]
        tx, ty = positions[target]
        start_x, start_y = sx + 224, sy + 30
        end_x, end_y = tx, ty + 30
        bend = max(28, (end_x - start_x) // 2)
        edge_markup.append(
            f'<path class="loom-edge" d="M {start_x} {start_y} C '
            f'{start_x + bend} {start_y}, {end_x - bend} {end_y}, {end_x} {end_y}" />'
        )

    node_markup: list[str] = []
    for key in sorted(nodes, key=lambda item: (depth.get(item, fallback_depth), item)):
        node = nodes[key]
        x, y = positions[key]
        if node["missing"]:
            state = "missing"
            state_label = "UNRESOLVED"
        elif node["ok"]:
            state = "healthy"
            state_label = "VERIFIED"
        else:
            state = "attention"
            state_label = "ISSUES"
        label = key if len(key) <= 29 else "…" + key[-28:]
        entry_mark = '<text class="loom-entry" x="175" y="21">ENTRY</text>' if node["entrypoint"] else ""
        node_markup.append(
            f'<g class="loom-node {state}" transform="translate({x} {y})">'
            f'<title>{html.escape(key)}</title>'
            f'<rect width="224" height="62" rx="10" />'
            f'<text class="loom-node-label" x="13" y="25">{html.escape(label)}</text>'
            f'<text class="loom-node-state" x="13" y="46">{state_label}</text>'
            f'{entry_mark}</g>'
        )

    svg = (
        f'<svg class="loom-graph" viewBox="0 0 {svg_width} {svg_height}" '
        f'role="img" aria-label="Reaper module import graph">'
        '<defs><marker id="loom-arrow" markerWidth="8" markerHeight="8" '
        'refX="6" refY="3" orient="auto"><path d="M0,0 L0,6 L6,3 z" '
        'fill="#8c8c82" /></marker></defs>'
        + "".join(edge_markup).replace('class="loom-edge"', 'class="loom-edge" marker-end="url(#loom-arrow)"')
        + "".join(node_markup)
        + "</svg>"
    )

    ordered_nodes = sorted(
        nodes.values(),
        key=lambda item: (not item["entrypoint"], item["path"].casefold()),
    )
    return ordered_nodes, sorted(edges), svg


def render_dashboard(report: dict[str, Any], project_root: str | Path) -> str:
    """Render a self-contained HTML project overview from a checked report."""
    root = Path(project_root).expanduser().resolve()
    nodes, edges, graph_svg = _graph_data(report, root)
    project = html.escape(str(report.get("project", "Reaper project")))
    graph_digest = html.escape(str(report.get("graph_sha256", "not available")))
    module_count = int(report.get("module_count", 0))
    entrypoint_count = len(report.get("entrypoints", []))
    source_bytes = int(report.get("total_source_bytes", 0))
    effects = report.get("effect_closure", [])
    denied = set(report.get("denied_effects", []))
    errors = list(report.get("errors", []))
    ok = bool(report.get("ok"))

    effect_markup = "".join(
        f'<span class="effect-chip {"denied" if effect in denied else ""}">'
        f'{html.escape(str(effect))}</span>'
        for effect in effects
    ) or '<span class="muted">No host effects detected</span>'

    rows: list[str] = []
    for node in nodes:
        path = str(node["path"])
        state = "Unresolved" if node["missing"] else ("Verified" if node["ok"] else "Needs attention")
        imports = len(node["imports"])
        effects_text = ", ".join(str(item) for item in node["local_effects"]) or "—"
        search_text = " ".join((path, state, effects_text)).casefold()
        digest = str(node["source_sha256"])
        digest_label = digest[:12] if digest else "—"
        entry_badge = '<span class="entry-pill">ENTRY</span>' if node["entrypoint"] else ""
        state_class = "good" if node["ok"] and not node["missing"] else "bad"
        rows.append(
            f'<tr data-module-row data-search="{html.escape(search_text, quote=True)}">'
            f'<td><code>{html.escape(path)}</code>{entry_badge}</td>'
            f'<td><span class="state {state_class}">'
            f'{html.escape(state)}</span></td>'
            f'<td>{imports}</td><td>{int(node["size_bytes"]):,}</td>'
            f'<td><code>{html.escape(digest_label)}</code></td>'
            f'<td>{html.escape(effects_text)}</td></tr>'
        )

    diagnostic_markup = (
        "".join(f'<li>{html.escape(str(error))}</li>' for error in errors)
        if errors else '<li class="muted">No project diagnostics.</li>'
    )
    status_label = "PROJECT VERIFIED" if ok else "PROJECT NEEDS ATTENTION"
    status_class = "ready" if ok else "warning"
    graph_status = f"{len(nodes)} visible nodes · {len(edges)} import edges"

    return f"""<!doctype html>
<html lang="ru">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="color-scheme" content="dark">
<title>Reaper Loom — {project}</title>
<style>
:root {{
  color-scheme: dark;
  --bg: #101112; --panel: #191b1c; --panel-raised: #202223;
  --line: #333636; --text: #f2f1eb; --muted: #a4a59e;
  --accent: #f1d34b; --good: #9dc7a4; --bad: #e4a18a;
}}
* {{ box-sizing: border-box; }}
body {{ margin: 0; background: var(--bg); color: var(--text); font: 14px/1.5 Inter, "Segoe UI", sans-serif; }}
main {{ width: min(1440px, calc(100% - 40px)); margin: 0 auto; padding: 38px 0 64px; }}
header {{ display: flex; justify-content: space-between; align-items: flex-start; gap: 24px; border-bottom: 1px solid var(--line); padding-bottom: 25px; }}
.eyebrow {{ color: var(--accent); font: 11px/1.4 "SFMono-Regular", Consolas, monospace; letter-spacing: .18em; text-transform: uppercase; }}
h1 {{ margin: 8px 0 4px; font-size: clamp(27px, 4vw, 42px); line-height: 1.08; letter-spacing: -.04em; }}
.subtitle {{ color: var(--muted); margin: 0; }}
.status {{ border: 1px solid var(--line); border-radius: 999px; padding: 7px 12px; font: 11px/1.2 "SFMono-Regular", Consolas, monospace; white-space: nowrap; }}
.status.ready {{ color: var(--good); border-color: #46604a; }}
.status.warning {{ color: var(--bad); border-color: #785040; }}
.metrics {{ display: grid; grid-template-columns: repeat(4, minmax(0, 1fr)); gap: 12px; margin: 22px 0; }}
.metric, .panel {{ background: var(--panel); border: 1px solid var(--line); border-radius: 13px; }}
.metric {{ padding: 16px; }}
.metric span {{ display: block; color: var(--muted); font-size: 11px; text-transform: uppercase; letter-spacing: .08em; }}
.metric strong {{ display: block; margin-top: 4px; font-size: 25px; letter-spacing: -.03em; font-weight: 600; }}
.panel {{ padding: 20px; margin-top: 16px; }}
.panel-head {{ display: flex; justify-content: space-between; gap: 18px; align-items: baseline; margin-bottom: 14px; }}
h2 {{ margin: 0; font-size: 17px; font-weight: 600; letter-spacing: -.02em; }}
.meta {{ color: var(--muted); font-size: 12px; }}
.graph-wrap {{ overflow: auto; border-radius: 9px; background: #141617; border: 1px solid #292d2d; }}
.loom-graph {{ display: block; width: 100%; min-width: 520px; height: auto; }}
.loom-edge {{ fill: none; stroke: #777b72; stroke-width: 1.5; opacity: .8; }}
.loom-node rect {{ fill: #222526; stroke: #555a55; stroke-width: 1.2; }}
.loom-node.healthy rect {{ stroke: #58745c; }}
.loom-node.attention rect, .loom-node.missing rect {{ stroke: #9b6150; }}
.loom-node-label {{ fill: var(--text); font-size: 12px; font-family: "SFMono-Regular", Consolas, monospace; }}
.loom-node-state {{ fill: var(--muted); font-size: 9px; letter-spacing: .12em; }}
.loom-node.healthy .loom-node-state {{ fill: var(--good); }}
.loom-node.attention .loom-node-state, .loom-node.missing .loom-node-state {{ fill: var(--bad); }}
.loom-entry {{ fill: var(--accent); font: 9px "SFMono-Regular", Consolas, monospace; letter-spacing: .08em; }}
.effects {{ display: flex; flex-wrap: wrap; gap: 7px; }}
.effect-chip {{ display: inline-flex; padding: 5px 9px; border: 1px solid var(--line); border-radius: 6px; color: var(--muted); font: 11px "SFMono-Regular", Consolas, monospace; }}
.effect-chip.denied {{ color: var(--bad); border-color: #785040; }}
.search {{ width: min(340px, 100%); border: 1px solid var(--line); background: #111314; color: var(--text); border-radius: 8px; padding: 9px 11px; font: inherit; }}
.table-wrap {{ overflow: auto; }}
table {{ width: 100%; border-collapse: collapse; text-align: left; font-size: 12px; }}
th {{ color: var(--muted); font-size: 10px; font-weight: 500; letter-spacing: .08em; text-transform: uppercase; }}
th, td {{ padding: 11px 10px; border-bottom: 1px solid #303333; vertical-align: top; }}
td code {{ color: #e4e1d5; font: 11px "SFMono-Regular", Consolas, monospace; }}
.entry-pill {{ color: var(--accent); font: 9px "SFMono-Regular", Consolas, monospace; border: 1px solid #786a34; border-radius: 4px; padding: 2px 4px; }}
.state {{ font-size: 11px; }}
.state.good {{ color: var(--good); }} .state.bad {{ color: var(--bad); }}
.diagnostics {{ margin: 0; padding-left: 20px; color: var(--bad); overflow-wrap: anywhere; }}
.diagnostics li + li {{ margin-top: 7px; }}
.muted {{ color: var(--muted); }}
.hash {{ overflow-wrap: anywhere; font: 11px "SFMono-Regular", Consolas, monospace; color: var(--muted); }}
footer {{ display: flex; justify-content: space-between; flex-wrap: wrap; gap: 12px; margin-top: 20px; color: var(--muted); font-size: 11px; }}
@media (max-width: 760px) {{
  main {{ width: min(100% - 24px, 1440px); padding-top: 24px; }}
  header {{ display: block; }} .status {{ display: inline-flex; margin-top: 16px; }}
  .metrics {{ grid-template-columns: repeat(2, minmax(0, 1fr)); }}
  .panel {{ padding: 14px; }} .panel-head {{ align-items: flex-start; flex-direction: column; }}
}}
</style>
</head>
<body>
<main>
<header>
  <div>
    <div class="eyebrow">Reaper / Project Fabric / v1</div>
    <h1>Reaper Loom</h1>
    <p class="subtitle">{project} · единая карта исходников и зависимостей</p>
  </div>
  <div class="status {status_class}">{status_label}</div>
</header>
<section class="metrics" aria-label="Сводка проекта">
  <div class="metric"><span>Модули</span><strong>{module_count}</strong></div>
  <div class="metric"><span>Точки входа</span><strong>{entrypoint_count}</strong></div>
  <div class="metric"><span>Исходные данные</span><strong>{source_bytes:,} B</strong></div>
  <div class="metric"><span>Связи импорта</span><strong>{len(edges)}</strong></div>
</section>
<section class="panel">
  <div class="panel-head"><h2>01 / Карта модулей</h2><span class="meta">{html.escape(graph_status)}</span></div>
  <div class="graph-wrap">{graph_svg}</div>
  <p class="meta">Направление стрелок: импортирующий модуль → подключаемый модуль. Внешнее выполнение не производится.</p>
</section>
<section class="panel">
  <div class="panel-head"><h2>02 / Реестр модулей</h2><input class="search" id="module-search" type="search" placeholder="Найти модуль, статус или эффект…" aria-label="Поиск по модулям"></div>
  <div class="table-wrap">
    <table>
      <thead><tr><th>Модуль</th><th>Состояние</th><th>Импорты</th><th>Размер</th><th>SHA-256</th><th>Локальные эффекты</th></tr></thead>
      <tbody>{"".join(rows) if rows else '<tr><td colspan="6" class="muted">Нет доступных записей модулей.</td></tr>'}</tbody>
    </table>
  </div>
</section>
<section class="panel">
  <div class="panel-head"><h2>03 / Эффекты и политика</h2><span class="meta">Транзитивное замыкание</span></div>
  <div class="effects">{effect_markup}</div>
  <p class="meta">Запрещённые эффекты подсвечиваются отдельно; наличие эффекта описывает требования к host-среде и не выдаёт разрешение на его выполнение.</p>
</section>
<section class="panel">
  <div class="panel-head"><h2>04 / Диагностика</h2><span class="meta">{len(errors)} finding(s)</span></div>
  <ul class="diagnostics">{diagnostic_markup}</ul>
</section>
<section class="panel">
  <div class="panel-head"><h2>05 / Идентичность снимка</h2><span class="meta">Детерминированный graph digest</span></div>
  <div class="hash">{graph_digest}</div>
</section>
<footer>
  <span>REAPER_LOOM_V1 · STATIC PROJECT INSPECTION</span>
  <span>Исходники не исполнялись · native build не запускался</span>
</footer>
</main>
<script>
"use strict";
const searchInput = document.getElementById("module-search");
const moduleRows = Array.from(document.querySelectorAll("[data-module-row]"));
searchInput.addEventListener("input", () => {
  const query = searchInput.value.trim().toLocaleLowerCase("ru");
  for (const row of moduleRows) {
    row.hidden = !row.dataset.search.includes(query);
  }
});
</script>
</body>
</html>
"""


def _slug(value: str) -> str:
    cleaned = re.sub(r"[^A-Za-z0-9._-]+", "-", value.strip()).strip("-.")
    return cleaned[:80] or "reaper-project"


def _write_atomic(destination: Path, content: str) -> None:
    destination.parent.mkdir(parents=True, exist_ok=True)
    descriptor, temporary_name = tempfile.mkstemp(
        prefix=f".{destination.name}.",
        suffix=".tmp",
        dir=destination.parent,
    )
    try:
        with os.fdopen(descriptor, "w", encoding="utf-8", newline="\n") as output:
            output.write(content)
            output.flush()
            os.fsync(output.fileno())
        os.replace(temporary_name, destination)
    except Exception:
        try:
            os.unlink(temporary_name)
        except FileNotFoundError:
            pass
        raise


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="reaper loom",
        description="Build a self-contained, non-executing Reaper project dashboard.",
    )
    parser.add_argument(
        "project",
        type=Path,
        help="a reaper.project.json manifest or one Reaper source file such as main.rpr",
    )
    parser.add_argument(
        "--output",
        "-o",
        type=Path,
        help="HTML dashboard destination (default: <project>/build/reaper-loom.html)",
    )
    args = parser.parse_args(argv)

    try:
        report, project_root = inspect_project(args.project)
        destination = args.output
        if destination is None:
            destination = project_root / "build" / f"{_slug(str(report.get('project', 'reaper-project')))}.loom.html"
        destination = destination.expanduser().resolve()
        _write_atomic(destination, render_dashboard(report, project_root))
    except (OSError, ProjectCheckError, ValueError) as error:
        print(f"reaper loom: {error}", file=sys.stderr)
        return 2

    print(f"Reaper Loom: {destination}")
    print(
        f"{report.get('module_count', 0)} module(s), "
        f"{len(report.get('entrypoints', []))} entrypoint(s), "
        f"{len(report.get('errors', []))} diagnostic(s)"
    )
    if report.get("ok"):
        print("REAPER_LOOM_V1:PASS")
        return 0
    print("REAPER_LOOM_V1:PROJECT-ISSUES")
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
