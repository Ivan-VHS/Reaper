"""Self-contained visual atlas for a multi-module Reaper project.

The atlas is a read-only projection of the canonical project checker. It does not
introduce another parser, execute source, or infer relationships that the import
graph does not contain.
"""
from __future__ import annotations

import html
import json
import os
import re
from pathlib import Path
import tempfile
from typing import Any


def _script_json(value: Any) -> str:
    """Serialize data safely inside an inline script element."""
    return (
        json.dumps(value, ensure_ascii=False, sort_keys=True, separators=(",", ":"), default=str)
        .replace("&", r"\u0026")
        .replace("<", r"\u003c")
        .replace(">", r"\u003e")
        .replace("\u2028", r"\u2028")
        .replace("\u2029", r"\u2029")
    )


def build_project_atlas(report: dict[str, Any]) -> str:
    """Render a single-file, offline HTML view of a project-check report."""
    payload = _script_json(report)
    project_name = html.escape(str(report.get("project", "Reaper project")))
    digest = html.escape(str(report.get("graph_sha256") or "not available"))
    status = "PASS" if report.get("ok") else "NEEDS ATTENTION"
    status_class = "pass" if report.get("ok") else "fail"
    html_document = """<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="color-scheme" content="dark">
<title>PROJECT ATLAS · PROJECT_NAME</title>
<style>
:root{color-scheme:dark;--bg:#090b0d;--panel:#111518;--panel2:#171d20;--line:#2b3438;--ink:#f3f5f2;--muted:#9ba6a4;--yellow:#f4d34e;--green:#a8d6a0;--red:#ff9b8f;--mono:ui-monospace,"Cascadia Code","SFMono-Regular",Consolas,monospace}
*{box-sizing:border-box}body{margin:0;background:radial-gradient(ellipse at 14% -16%,#30301d 0,transparent 36%),var(--bg);color:var(--ink);font:14px/1.5 Inter,"Segoe UI",system-ui,sans-serif}
header{height:66px;border-bottom:1px solid var(--line);display:flex;align-items:center;justify-content:space-between;padding:0 30px;background:#0b0e10eF;position:sticky;top:0;z-index:3;backdrop-filter:blur(14px)}
.brand{display:flex;align-items:center;gap:13px;font-weight:700;letter-spacing:.04em}.mark{width:30px;height:30px;border:1px solid var(--yellow);border-radius:9px;display:grid;place-items:center;color:var(--yellow);font-weight:900;font-size:17px}.brand small{display:block;color:var(--muted);font-size:10px;font-weight:600;letter-spacing:.17em}
.header-right{font:11px var(--mono);color:var(--muted);display:flex;gap:16px;align-items:center}.live-dot{display:inline-block;width:7px;height:7px;border-radius:50%;background:var(--yellow);margin-right:7px}
main{max-width:1480px;margin:0 auto;padding:34px 30px 60px}.eyebrow{font:10px var(--mono);letter-spacing:.2em;color:var(--yellow);text-transform:uppercase}
.hero{display:flex;justify-content:space-between;align-items:flex-end;gap:24px;margin-bottom:25px}.hero h1{font-size:clamp(30px,4vw,48px);line-height:1.05;letter-spacing:-.045em;margin:8px 0 9px}.subtitle{color:var(--muted);margin:0}.status{border:1px solid var(--line);border-radius:999px;padding:8px 13px;font:11px var(--mono);letter-spacing:.08em;white-space:nowrap}.status.pass{color:var(--green);border-color:#436348}.status.fail{color:var(--red);border-color:#744840}
.stats{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:12px;margin:22px 0 16px}.stat{background:linear-gradient(145deg,var(--panel2),var(--panel));border:1px solid var(--line);border-radius:13px;padding:16px 18px;min-height:92px}.stat label{display:block;color:var(--muted);font:10px var(--mono);letter-spacing:.13em;text-transform:uppercase}.stat strong{display:block;margin-top:8px;font-size:25px;letter-spacing:-.04em;font-weight:650}.stat strong small{font-size:12px;color:var(--muted);font-weight:500}
.effects{display:flex;align-items:center;flex-wrap:wrap;gap:7px;margin:17px 0 22px}.effects .caption{color:var(--muted);font:10px var(--mono);letter-spacing:.12em;margin-right:5px}.chip{font:10px var(--mono);border:1px solid #55523a;color:var(--yellow);background:#292716;border-radius:5px;padding:4px 8px}.chip.denied{border-color:#744840;color:var(--red);background:#271716}
.workspace{display:grid;grid-template-columns:minmax(0,1.7fr) minmax(280px,.8fr);gap:14px;align-items:stretch}.panel{background:var(--panel);border:1px solid var(--line);border-radius:14px;overflow:hidden}.panel-head{height:54px;padding:0 17px;border-bottom:1px solid var(--line);display:flex;align-items:center;justify-content:space-between;gap:12px}.panel-title{font-weight:650;font-size:12px;letter-spacing:.04em}.panel-meta{font:10px var(--mono);color:var(--muted)}.graph-wrap{overflow:auto;max-height:620px;background:radial-gradient(circle at 1px 1px,#2b3438 1px,transparent 0);background-size:22px 22px}.graph-wrap svg{display:block;min-width:100%;min-height:360px}.edge{fill:none;stroke:#59635f;stroke-width:1.5;opacity:.76}.node{cursor:pointer;outline:none}.node rect{fill:#1a2225;stroke:#4b5857;stroke-width:1.2;rx:9}.node.root rect{stroke:var(--yellow);stroke-width:1.7}.node.bad rect{stroke:#b85b50}.node.selected rect{fill:#30301c;stroke:var(--yellow);stroke-width:2}.node text{font-family:var(--mono);fill:var(--ink);font-size:10px}.node .sub{fill:var(--muted);font-size:8px}.node .pin{fill:var(--yellow)}
.empty-graph{padding:55px 20px;text-align:center;color:var(--muted)}
.inspector{display:flex;flex-direction:column;min-height:100%}.inspector-body{padding:18px;display:flex;flex-direction:column;gap:15px}.detail-path{font:12px var(--mono);word-break:break-all;color:var(--yellow)}.detail-grid{display:grid;grid-template-columns:1fr 1fr;gap:8px}.detail-cell{background:#0c1012;border:1px solid var(--line);border-radius:8px;padding:10px}.detail-cell span{display:block;color:var(--muted);font:9px var(--mono);text-transform:uppercase;letter-spacing:.1em}.detail-cell b{display:block;margin-top:5px;font:11px var(--mono);word-break:break-all}.detail-section h3{color:var(--muted);font:10px var(--mono);letter-spacing:.14em;text-transform:uppercase;margin:0 0 7px}.detail-list{margin:0;padding-left:17px;color:#d7ddda;font-size:12px;overflow-wrap:anywhere}.detail-list li{margin:4px 0}.detail-empty{color:var(--muted);font-size:12px}
.lower{margin-top:14px}.tools{display:flex;gap:8px;align-items:center}.tools input,.tools select{background:#0c1012;color:var(--ink);border:1px solid var(--line);border-radius:7px;padding:7px 9px;font:10px var(--mono);outline:none}.tools input:focus,.tools select:focus{border-color:var(--yellow)}.tools input{width:min(240px,38vw)}
.table-wrap{overflow:auto}table{width:100%;border-collapse:collapse;min-width:650px}th{text-align:left;color:var(--muted);font:9px var(--mono);letter-spacing:.12em;text-transform:uppercase;padding:12px 16px;border-bottom:1px solid var(--line)}td{padding:11px 16px;border-bottom:1px solid #242c2f;font-size:11px}tr:last-child td{border-bottom:0}tbody tr{cursor:pointer}tbody tr:hover{background:#1b2224}td.path{font:11px var(--mono);color:#e8ece8}.tiny-status{font:9px var(--mono);letter-spacing:.1em}.tiny-status.ok{color:var(--green)}.tiny-status.bad{color:var(--red)}.hash{font:9px var(--mono);color:var(--muted)}
.errors{margin-top:14px}.error-list{padding:14px 18px 14px 36px;color:#ffb0a6;font:11px/1.7 var(--mono);overflow-wrap:anywhere}.error-list li{margin:3px 0}.foot{margin-top:18px;display:flex;justify-content:space-between;gap:18px;color:var(--muted);font:9px var(--mono);letter-spacing:.08em}.foot strong{color:var(--yellow);font-weight:600}
@media(max-width:900px){.workspace{grid-template-columns:1fr}.inspector{min-height:250px}.stats{grid-template-columns:repeat(2,minmax(0,1fr))}}
@media(max-width:560px){header{padding:0 16px}.header-right{display:none}main{padding:24px 14px 42px}.hero{align-items:flex-start;flex-direction:column}.stats{gap:8px}.stat{padding:13px}.stat strong{font-size:21px}.panel-head{height:auto;min-height:54px;flex-wrap:wrap;padding:12px}.tools{width:100%}.tools input{flex:1;width:50%}.foot{flex-direction:column}}
</style>
</head>
<body>
<header><div class="brand"><div class="mark">R</div><div>REAPER STUDIO<small>PROJECT ATLAS · SOURCE GRAPH</small></div></div><div class="header-right"><span><i class="live-dot"></i>LOCAL ARTIFACT</span><span>READ-ONLY · NO EXECUTION</span></div></header>
<main>
<section class="hero"><div><div class="eyebrow">Project coherence / graph snapshot</div><h1>PROJECT_NAME</h1><p class="subtitle">A connected view of source modules, imports, effects and compiler evidence.</p></div><div class="status STATUS_CLASS" id="project-status">PROJECT_STATUS</div></section>
<section class="stats">
<div class="stat"><label>Modules discovered</label><strong id="module-count">0</strong></div>
<div class="stat"><label>Entrypoints</label><strong id="entry-count">0</strong></div>
<div class="stat"><label>Import links</label><strong id="edge-count">0</strong></div>
<div class="stat"><label>Source footprint</label><strong id="source-bytes">0 <small>bytes</small></strong></div>
</section>
<div class="effects" id="effect-chips"><span class="caption">EFFECT CLOSURE</span></div>
<section class="workspace">
<div class="panel"><div class="panel-head"><div><div class="panel-title">Module dependency graph</div><div class="panel-meta">ENTRYPOINT → IMPORTED MODULES</div></div><div class="panel-meta" id="graph-count">0 NODES</div></div><div class="graph-wrap" id="graph-wrap"><svg id="project-graph" role="img" aria-label="Reaper project module dependency graph"></svg></div></div>
<aside class="panel inspector"><div class="panel-head"><div><div class="panel-title">Module inspector</div><div class="panel-meta">SOURCE-BOUND DETAILS</div></div><div class="panel-meta" id="selected-state">NO SELECTION</div></div><div class="inspector-body" id="details"><div class="detail-empty">Select a module in the graph or inventory to inspect its imports, exports and diagnostics.</div></div></aside>
</section>
<section class="panel lower"><div class="panel-head"><div><div class="panel-title">Source inventory</div><div class="panel-meta">SORTED BY PROJECT-RELATIVE PATH</div></div><div class="tools"><input id="module-search" type="search" placeholder="Filter modules…"><select id="module-filter"><option value="all">All modules</option><option value="ok">Verified</option><option value="bad">Needs attention</option></select></div></div><div class="table-wrap"><table><thead><tr><th>Module</th><th>State</th><th>Bytes</th><th>Imports</th><th>SHA-256</th></tr></thead><tbody id="module-rows"></tbody></table></div></section>
<section class="panel errors" id="error-panel" hidden><div class="panel-head"><div class="panel-title">Compiler / project findings</div><div class="panel-meta">ACTIONABLE EVIDENCE</div></div><ol class="error-list" id="error-list"></ol></section>
<footer class="foot"><span>GRAPH DIGEST <strong>GRAPH_DIGEST</strong></span><span>GENERATED FROM REAPER PROJECT CHECK · NO SOURCE EXECUTION</span></footer>
</main>
<script>
"use strict";
const DATA = __DATA__;
const byId = id => document.getElementById(id);
const modules = Array.isArray(DATA.modules) ? DATA.modules : [];
const edges = Array.isArray(DATA.edges) ? DATA.edges : [];
const entrypoints = new Set((DATA.entrypoints || []).map(item => item.entrypoint));
let selectedPath = null;
const svgNS = "http://www.w3.org/2000/svg";

function svgElement(name, attributes, text) {
  const item = document.createElementNS(svgNS, name);
  Object.keys(attributes || {}).forEach(key => item.setAttribute(key, String(attributes[key])));
  if (text !== undefined) item.textContent = text;
  return item;
}
function addText(parent, x, y, value, className) {
  const node = svgElement("text", {x, y, ...(className ? {class:className} : {})}, value);
  parent.appendChild(node);
}
function shortPath(value, limit) {
  const parts = String(value).split("/");
  const joined = parts.slice(-2).join("/");
  return joined.length <= limit ? joined : "…" + joined.slice(-(limit - 1));
}
function selectModule(path) {
  selectedPath = path;
  const selected = modules.find(item => item.path === path);
  const details = byId("details");
  details.textContent = "";
  if (!selected) return;
  byId("selected-state").textContent = selected.ok ? "VERIFIED" : "ISSUES FOUND";
  const title = document.createElement("div");
  title.className = "detail-path";
  title.textContent = selected.path;
  details.appendChild(title);
  const grid = document.createElement("div");
  grid.className = "detail-grid";
  const facts = [
    ["State", selected.ok ? "PASS" : "FAIL"],
    ["Source bytes", selected.size_bytes || 0],
    ["Imports", (selected.imports || []).length],
    ["Exports", (selected.exports || []).length]
  ];
  facts.forEach(pair => {
    const cell = document.createElement("div");
    cell.className = "detail-cell";
    const label = document.createElement("span");
    label.textContent = pair[0];
    const value = document.createElement("b");
    value.textContent = String(pair[1]);
    cell.append(label, value);
    grid.appendChild(cell);
  });
  details.appendChild(grid);
  const sections = [
    ["Imports", selected.imports || []],
    ["Exports", selected.exports || []],
    ["Local effects", selected.local_effects || []],
    ["Diagnostics", (selected.diagnostics || []).map(item => {
      const code = item.code ? item.code + " · " : "";
      return code + (item.message || JSON.stringify(item));
    })]
  ];
  sections.forEach(section => {
    const wrap = document.createElement("div");
    wrap.className = "detail-section";
    const heading = document.createElement("h3");
    heading.textContent = section[0];
    wrap.appendChild(heading);
    if (!section[1].length) {
      const empty = document.createElement("div");
      empty.className = "detail-empty";
      empty.textContent = "None";
      wrap.appendChild(empty);
    } else {
      const list = document.createElement("ul");
      list.className = "detail-list";
      section[1].forEach(value => {
        const row = document.createElement("li");
        row.textContent = typeof value === "string" ? value : JSON.stringify(value);
        list.appendChild(row);
      });
      wrap.appendChild(list);
    }
    details.appendChild(wrap);
  });
  const hash = document.createElement("div");
  hash.className = "hash";
  hash.textContent = "SHA-256  " + (selected.source_sha256 || "not available");
  details.appendChild(hash);
  renderGraph();
  renderInventory();
}
function renderGraph() {
  const svg = byId("project-graph");
  svg.textContent = "";
  if (!modules.length) {
    byId("graph-wrap").innerHTML = '<div class="empty-graph">No complete import graph is available. Review the project findings below.</div>';
    return;
  }
  const known = new Map(modules.map(item => [item.path, item]));
  const outgoing = new Map(modules.map(item => [item.path, []]));
  edges.forEach(edge => {
    if (outgoing.has(edge.from) && known.has(edge.to)) outgoing.get(edge.from).push(edge.to);
  });
  const ranks = new Map(modules.map(item => [item.path, Number.POSITIVE_INFINITY]));
  const queue = [];
  entrypoints.forEach(path => {
    if (known.has(path)) { ranks.set(path, 0); queue.push(path); }
  });
  if (!queue.length) {
    modules.forEach(item => { ranks.set(item.path, 0); });
  }
  for (let cursor = 0; cursor < queue.length; cursor++) {
    const current = queue[cursor];
    for (const target of outgoing.get(current) || []) {
      if (ranks.get(target) > ranks.get(current) + 1) {
        ranks.set(target, ranks.get(current) + 1);
        queue.push(target);
      }
    }
  }
  let maxRank = 0;
  modules.forEach(item => {
    if (!Number.isFinite(ranks.get(item.path))) ranks.set(item.path, ++maxRank);
    maxRank = Math.max(maxRank, ranks.get(item.path));
  });
  const layers = new Map();
  modules.forEach(item => {
    const rank = ranks.get(item.path);
    if (!layers.has(rank)) layers.set(rank, []);
    layers.get(rank).push(item);
  });
  layers.forEach(items => items.sort((a,b) => a.path.localeCompare(b.path)));
  const nodeWidth = 174, nodeHeight = 72, columnGap = 82, rowGap = 28, margin = 34;
  const positions = new Map();
  let maxRows = 1;
  layers.forEach((items, rank) => {
    maxRows = Math.max(maxRows, items.length);
    items.forEach((item, index) => positions.set(item.path, {
      x: margin + rank * (nodeWidth + columnGap),
      y: margin + index * (nodeHeight + rowGap)
    }));
  });
  const width = Math.max(720, margin * 2 + (maxRank + 1) * nodeWidth + maxRank * columnGap);
  const height = Math.max(360, margin * 2 + maxRows * nodeHeight + (maxRows - 1) * rowGap);
  svg.setAttribute("viewBox", "0 0 " + width + " " + height);
  svg.setAttribute("width", width);
  svg.setAttribute("height", height);
  const defs = svgElement("defs", {});
  const marker = svgElement("marker", {id:"arrow",viewBox:"0 0 10 10",refX:"8",refY:"5",markerWidth:"5",markerHeight:"5",orient:"auto-start-reverse"});
  marker.appendChild(svgElement("path", {d:"M 0 0 L 10 5 L 0 10 z",fill:"#59635f"}));
  defs.appendChild(marker);
  svg.appendChild(defs);
  edges.forEach(edge => {
    const a = positions.get(edge.from), b = positions.get(edge.to);
    if (!a || !b) return;
    const startX = a.x + nodeWidth, startY = a.y + nodeHeight / 2;
    const endX = b.x, endY = b.y + nodeHeight / 2;
    const bend = Math.max(28, (endX - startX) * .42);
    const d = "M " + startX + " " + startY + " C " + (startX + bend) + " " + startY + ", " + (endX - bend) + " " + endY + ", " + endX + " " + endY;
    svg.appendChild(svgElement("path", {d, class:"edge", "marker-end":"url(#arrow)"}));
  });
  modules.forEach(item => {
    const point = positions.get(item.path);
    const root = entrypoints.has(item.path);
    const group = svgElement("g", {class:"node" + (root ? " root" : "") + (!item.ok ? " bad" : "") + (selectedPath === item.path ? " selected" : ""),tabindex:"0",role:"button","aria-label":"Inspect " + item.path});
    group.appendChild(svgElement("rect", {x:point.x,y:point.y,width:nodeWidth,height:nodeHeight}));
    if (root) group.appendChild(svgElement("circle", {cx:point.x+nodeWidth-13,cy:point.y+13,r:4,class:"pin"}));
    addText(group, point.x+12, point.y+25, shortPath(item.path, 25));
    addText(group, point.x+12, point.y+44, (item.ok ? "VERIFIED" : "HAS ISSUES") + " · " + (item.size_bytes || 0) + " B", "sub");
    addText(group, point.x+12, point.y+59, (item.imports || []).length + " imports", "sub");
    group.addEventListener("click", () => selectModule(item.path));
    group.addEventListener("keydown", event => {
      if (event.key === "Enter" || event.key === " ") { event.preventDefault(); selectModule(item.path); }
    });
    svg.appendChild(group);
  });
  byId("graph-count").textContent = modules.length + " NODES · " + edges.length + " LINKS";
}
function renderInventory() {
  const search = byId("module-search").value.trim().toLowerCase();
  const filter = byId("module-filter").value;
  const body = byId("module-rows");
  body.textContent = "";
  const filtered = modules.filter(item => {
    if (filter === "ok" && !item.ok) return false;
    if (filter === "bad" && item.ok) return false;
    return !search || item.path.toLowerCase().includes(search);
  });
  filtered.forEach(item => {
    const row = document.createElement("tr");
    if (selectedPath === item.path) row.style.background = "#252719";
    row.addEventListener("click", () => selectModule(item.path));
    const values = [
      ["path", item.path],
      ["", item.ok ? "PASS" : "FAIL"],
      ["", String(item.size_bytes || 0)],
      ["", String((item.imports || []).length)],
      ["hash", (item.source_sha256 || "").slice(0,12) + "…"]
    ];
    values.forEach((value, index) => {
      const cell = document.createElement("td");
      if (value[0]) cell.className = value[0];
      if (index === 1) {
        const span = document.createElement("span");
        span.className = "tiny-status " + (item.ok ? "ok" : "bad");
        span.textContent = value[1];
        cell.appendChild(span);
      } else cell.textContent = value[1];
      row.appendChild(cell);
    });
    body.appendChild(row);
  });
  if (!filtered.length) {
    const row = document.createElement("tr"), cell = document.createElement("td");
    cell.colSpan = 5; cell.textContent = "No modules match this filter."; cell.style.color = "var(--muted)";
    row.appendChild(cell); body.appendChild(row);
  }
}
byId("project-status").textContent = DATA.ok ? "PROJECT VERIFIED" : "NEEDS ATTENTION";
byId("module-count").textContent = String(DATA.module_count || modules.length);
byId("entry-count").textContent = String((DATA.entrypoints || []).length);
byId("edge-count").textContent = String(edges.length);
byId("source-bytes").innerHTML = String(DATA.total_source_bytes || 0).replace(/\B(?=(\d{3})+(?!\d))/g, ",") + ' <small>bytes</small>';
const effects = byId("effect-chips");
(DATA.effect_closure || []).forEach(effect => {
  const chip = document.createElement("span"); chip.className = "chip" + ((DATA.denied_effects || []).includes(effect) ? " denied" : "");
  chip.textContent = effect; effects.appendChild(chip);
});
if (!(DATA.effect_closure || []).length) {
  const none = document.createElement("span"); none.className = "detail-empty"; none.textContent = "No inferred effects"; effects.appendChild(none);
}
const errors = DATA.errors || [];
if (errors.length) {
  byId("error-panel").hidden = false;
  errors.forEach(message => { const li = document.createElement("li"); li.textContent = message; byId("error-list").appendChild(li); });
}
byId("module-search").addEventListener("input", renderInventory);
byId("module-filter").addEventListener("change", renderInventory);
renderGraph();
renderInventory();
if (modules.length) selectModule(modules[0].path);
</script>
</body>
</html>
"""
    return (
        html_document
        .replace("PROJECT_NAME", project_name)
        .replace("PROJECT_STATUS", status)
        .replace("STATUS_CLASS", status_class)
        .replace("GRAPH_DIGEST", digest)
        .replace("__DATA__", payload)
    )


def _safe_target(path: str | Path) -> Path:
    candidate = Path(path).expanduser()
    if candidate.is_symlink():
        raise ValueError(f"refusing to replace a symlinked atlas output: {candidate}")
    candidate.parent.mkdir(parents=True, exist_ok=True)
    target = candidate.parent.resolve() / candidate.name
    if target.is_symlink():
        raise ValueError(f"refusing to replace a symlinked atlas output: {target}")
    return target


def _atomic_write_text(destination: Path, content: str) -> None:
    descriptor, temporary_name = tempfile.mkstemp(
        prefix="." + destination.name + ".",
        suffix=".tmp",
        dir=str(destination.parent),
        text=True,
    )
    temporary = Path(temporary_name)
    try:
        with os.fdopen(descriptor, "w", encoding="utf-8", newline="\n") as stream:
            stream.write(content)
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary, destination)
    except Exception:
        try:
            temporary.unlink(missing_ok=True)
        except OSError:
            pass
        raise


def _relative_report_paths(
    report: dict[str, Any],
    project_root: Path,
    standard_library_root: Path,
) -> dict[str, Any]:
    """Remove host-specific absolute roots from every nested report string."""
    replacements = (
        (str(standard_library_root.resolve()), "reaper-stdlib"),
        (str(project_root.resolve()), "."),
    )
    patterns = [
        (
            re.compile(re.escape(root.rstrip("/\\")) + r"([\\/]|$)"),
            replacement,
        )
        for root, replacement in sorted(replacements, key=lambda item: len(item[0]), reverse=True)
    ]

    def normalize(value: Any) -> Any:
        if isinstance(value, dict):
            return {key: normalize(item) for key, item in value.items()}
        if isinstance(value, list):
            return [normalize(item) for item in value]
        if isinstance(value, tuple):
            return [normalize(item) for item in value]
        if isinstance(value, str):
            normalized = value
            for pattern, replacement in patterns:
                normalized = pattern.sub(
                    lambda match: replacement + ("/" if match.group(1) else ""),
                    normalized,
                )
            return normalized
        return value

    return normalize(report)


def write_project_atlas(
    manifest_path: str | Path,
    output_path: str | Path | None = None,
    json_output_path: str | Path | None = None,
) -> dict[str, Any]:
    """Validate a project and atomically write its offline HTML atlas."""
    from .project_cli import check_project

    manifest = Path(manifest_path).expanduser().resolve(strict=True)
    if not manifest.is_file():
        raise ValueError("project manifest path must name a file")
    report = check_project(manifest)
    standard_library_root = (Path(__file__).resolve().parent / "stdlib").resolve()
    report = _relative_report_paths(report, manifest.parent, standard_library_root)
    # Project-local artifacts should not disclose the exporting machine's absolute path.
    report["manifest"] = manifest.name

    html_path = _safe_target(
        output_path if output_path is not None
        else manifest.parent / "reaper-project-atlas.html"
    )
    json_path = _safe_target(json_output_path) if json_output_path is not None else None

    protected_paths = {manifest}
    for entry in report.get("entrypoints", []):
        if isinstance(entry, dict) and isinstance(entry.get("entrypoint"), str):
            protected_paths.add((manifest.parent / entry["entrypoint"]).resolve())
    for module in report.get("modules", []):
        if not isinstance(module, dict) or not isinstance(module.get("path"), str):
            continue
        module_path = module["path"]
        if not module_path.startswith("reaper-stdlib/"):
            protected_paths.add((manifest.parent / module_path).resolve())

    for label, target in (("HTML atlas", html_path), ("JSON report", json_path)):
        if target is None:
            continue
        if target in protected_paths:
            raise ValueError(f"{label} output must not overwrite a project input: {target}")
    if html_path.suffix.casefold() not in {".html", ".htm"}:
        raise ValueError("HTML atlas output must use an .html or .htm extension")
    if json_path is not None and json_path.suffix.casefold() != ".json":
        raise ValueError("JSON report output must use a .json extension")
    if json_path is not None and json_path == html_path:
        raise ValueError("JSON report output must be distinct from the HTML atlas")

    _atomic_write_text(html_path, build_project_atlas(report))
    if json_path is not None:
        _atomic_write_text(
            json_path,
            json.dumps(report, ensure_ascii=False, sort_keys=True, indent=2, default=str) + "\n",
        )
    return {
        "report": report,
        "html_path": str(html_path),
        "json_path": str(json_path) if json_path is not None else None,
    }
