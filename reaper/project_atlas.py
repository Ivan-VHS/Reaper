"""Self-contained visual project map generated from Reaper's static project report."""

from __future__ import annotations

import json
import os
import tempfile
from pathlib import Path
from typing import Any

from .project_cli import check_project


_ATLAS_TEMPLATE = """<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="color-scheme" content="dark">
<title>Reaper Atlas</title>
<style>
:root {
  color-scheme: dark;
  --bg: #0c1118;
  --surface: #121b25;
  --raised: #182432;
  --line: #283747;
  --text: #edf4fa;
  --muted: #91a2b3;
  --quiet: #627486;
  --cyan: #67d8de;
  --yellow: #f1cf69;
  --green: #91d4a7;
  --red: #ff8b86;
  --violet: #b9a5f6;
  font-family: Inter, ui-sans-serif, system-ui, -apple-system, BlinkMacSystemFont, "Segoe UI", sans-serif;
}
* { box-sizing: border-box; }
body {
  margin: 0;
  min-width: 320px;
  background:
    radial-gradient(ellipse at 85% -15%, rgba(103,216,222,.10), transparent 38rem),
    linear-gradient(145deg, #0c1118, #0e1720 58%, #101722);
  color: var(--text);
}
button, input { font: inherit; }
button:focus-visible, input:focus-visible, [role="button"]:focus-visible {
  outline: 2px solid var(--yellow);
  outline-offset: 3px;
}
.shell { max-width: 1560px; margin: 0 auto; padding: 28px clamp(16px, 3vw, 42px) 44px; }
.masthead {
  display: flex; align-items: center; justify-content: space-between; gap: 24px;
  padding-bottom: 24px; border-bottom: 1px solid var(--line);
}
.brand { display: flex; align-items: center; gap: 13px; min-width: 0; }
.brand-mark {
  display: grid; place-items: center; width: 42px; height: 42px; border: 1px solid #52717c;
  color: var(--cyan); font-weight: 800; font-size: 20px; transform: rotate(-3deg);
  background: linear-gradient(145deg, #172a35, #111a25);
}
.brand-name { font-size: 13px; font-weight: 800; letter-spacing: .17em; }
.brand-sub { color: var(--muted); font-size: 10px; letter-spacing: .16em; margin-top: 5px; }
.project-head { text-align: right; min-width: 0; }
.eyebrow { color: var(--muted); text-transform: uppercase; letter-spacing: .16em; font-size: 10px; }
.project-head h1 { font-size: clamp(20px, 3vw, 30px); margin: 5px 0 0; overflow-wrap: anywhere; }
.state {
  display: inline-flex; align-items: center; gap: 8px; border: 1px solid var(--line);
  padding: 7px 10px; margin-top: 10px; font-size: 10px; letter-spacing: .12em; text-transform: uppercase;
}
.state::before { content: ""; width: 7px; height: 7px; border-radius: 50%; background: var(--quiet); }
.state.ok { color: var(--green); border-color: rgba(145,212,167,.35); }
.state.ok::before { background: var(--green); }
.state.bad { color: var(--red); border-color: rgba(255,139,134,.4); }
.state.bad::before { background: var(--red); }
.metrics {
  display: grid; grid-template-columns: repeat(4, minmax(0, 1fr)); gap: 10px; margin: 22px 0;
}
.metric { background: rgba(18,27,37,.82); border: 1px solid var(--line); padding: 14px 16px; min-width: 0; }
.metric-label { color: var(--muted); font-size: 10px; letter-spacing: .14em; text-transform: uppercase; }
.metric-value { margin-top: 7px; display: block; font-size: clamp(19px, 2.5vw, 26px); font-weight: 700; font-variant-numeric: tabular-nums; overflow-wrap: anywhere; }
.metric-hint { margin-top: 4px; color: var(--quiet); font-size: 11px; overflow-wrap: anywhere; }
.section-head { display: flex; align-items: center; justify-content: space-between; gap: 16px; margin-bottom: 13px; }
.section-title { font-size: 12px; text-transform: uppercase; letter-spacing: .15em; font-weight: 800; }
.section-note { color: var(--muted); font-size: 11px; }
.graph-panel, .panel { background: rgba(18,27,37,.88); border: 1px solid var(--line); }
.graph-panel { padding: 18px; }
.toolbar { display: flex; flex-wrap: wrap; gap: 8px; align-items: center; }
.search {
  width: min(300px, 100%); color: var(--text); background: #0c141d; border: 1px solid var(--line);
  border-radius: 2px; padding: 9px 11px; font-size: 12px;
}
.tool-button {
  color: var(--muted); background: #15212d; border: 1px solid var(--line);
  padding: 9px 11px; cursor: pointer; font-size: 11px;
}
.tool-button[aria-pressed="true"] { color: var(--yellow); border-color: #8b7642; }
.graph-scroll { overflow: auto; margin-top: 16px; border-top: 1px solid var(--line); border-bottom: 1px solid var(--line); }
#module-graph { display: block; min-width: 100%; }
.edge { fill: none; stroke: #506477; stroke-width: 1.4; opacity: .75; }
.edge.dim { opacity: .10; }
.node { cursor: pointer; }
.node rect { fill: #172431; stroke: #405566; stroke-width: 1.2; rx: 4; }
.node.ok rect { stroke: #46775f; }
.node.bad rect { stroke: #a14f50; fill: #2a2027; }
.node.entry rect { stroke: var(--yellow); stroke-width: 1.8; }
.node.selected rect { stroke: var(--cyan); stroke-width: 2.6; }
.node.dim { opacity: .16; }
.node-label { fill: var(--text); font-size: 12px; font-weight: 700; }
.node-meta { fill: var(--muted); font-size: 10px; }
.graph-legend { display: flex; flex-wrap: wrap; gap: 18px; margin-top: 13px; color: var(--muted); font-size: 10px; }
.legend-dot { display: inline-block; width: 7px; height: 7px; border-radius: 50%; margin-right: 6px; }
.lower-grid { display: grid; grid-template-columns: minmax(0, 1fr) minmax(0, 1.15fr); gap: 12px; margin-top: 12px; }
.panel { padding: 18px; min-width: 0; }
.panel h2 { margin: 0 0 14px; font-size: 11px; text-transform: uppercase; letter-spacing: .14em; }
.detail-path { font: 600 13px ui-monospace, SFMono-Regular, Consolas, monospace; overflow-wrap: anywhere; color: var(--cyan); }
.detail-meta { color: var(--muted); font-size: 11px; margin-top: 7px; }
.detail-block { margin-top: 16px; }
.detail-label { color: var(--quiet); font-size: 10px; text-transform: uppercase; letter-spacing: .13em; margin-bottom: 7px; }
.chips { display: flex; flex-wrap: wrap; gap: 6px; }
.chip { background: #1b2b39; border: 1px solid #304455; padding: 5px 7px; color: #c8d6e1; font-size: 10px; overflow-wrap: anywhere; }
.chip.effect { color: var(--violet); border-color: #51486f; }
.chip.deny { color: var(--red); border-color: #704243; }
.hash { font: 10px ui-monospace, SFMono-Regular, Consolas, monospace; color: var(--muted); overflow-wrap: anywhere; }
.list { display: grid; gap: 7px; margin: 0; padding: 0; list-style: none; }
.list-row { display: flex; justify-content: space-between; align-items: flex-start; gap: 12px; border-bottom: 1px solid rgba(40,55,71,.7); padding-bottom: 7px; font-size: 11px; }
.list-row:last-child { border-bottom: 0; padding-bottom: 0; }
.list-path { color: var(--text); overflow-wrap: anywhere; }
.list-status { flex: 0 0 auto; color: var(--green); font-size: 9px; text-transform: uppercase; letter-spacing: .1em; }
.list-status.bad { color: var(--red); }
.empty { color: var(--quiet); font-size: 11px; }
.diagnostics { display: grid; gap: 7px; max-height: 240px; overflow: auto; }
.diagnostic { border-left: 2px solid var(--red); padding: 7px 10px; background: #201c23; color: #e7c6c6; font-size: 11px; overflow-wrap: anywhere; white-space: pre-wrap; }
.policy-line { color: var(--muted); font-size: 11px; line-height: 1.6; }
.policy-line strong { color: var(--text); font-weight: 600; }
.footer {
  display: flex; justify-content: space-between; gap: 18px; flex-wrap: wrap;
  border-top: 1px solid var(--line); margin-top: 24px; padding-top: 14px;
  color: var(--quiet); font-size: 10px; letter-spacing: .06em;
}
@media (max-width: 820px) {
  .metrics { grid-template-columns: repeat(2, minmax(0,1fr)); }
  .lower-grid { grid-template-columns: 1fr; }
  .masthead { align-items: flex-start; flex-direction: column; }
  .project-head { text-align: left; }
}
@media (max-width: 460px) {
  .metrics { grid-template-columns: 1fr 1fr; }
  .graph-panel, .panel { padding: 13px; }
}
@media (prefers-reduced-motion: reduce) { *, *::before, *::after { scroll-behavior: auto !important; transition: none !important; } }
</style>
</head>
<body>
<main class="shell">
  <header class="masthead">
    <div class="brand">
      <div class="brand-mark" aria-hidden="true">R</div>
      <div><div class="brand-name">REAPER / ATLAS</div><div class="brand-sub">PROJECT SYSTEM MAP · V1</div></div>
    </div>
    <div class="project-head">
      <div class="eyebrow">Workspace identity</div>
      <h1 id="project-name">Project</h1>
      <div id="check-state" class="state">CHECK STATE UNKNOWN</div>
    </div>
  </header>

  <section class="metrics" aria-label="Project facts">
    <div class="metric"><div class="metric-label">Source modules</div><strong class="metric-value" id="metric-modules">—</strong><div class="metric-hint">Static import closure</div></div>
    <div class="metric"><div class="metric-label">Source footprint</div><strong class="metric-value" id="metric-bytes">—</strong><div class="metric-hint">Bytes read by the checker</div></div>
    <div class="metric"><div class="metric-label">Entry points</div><strong class="metric-value" id="metric-entries">—</strong><div class="metric-hint">Declared project roots</div></div>
    <div class="metric"><div class="metric-label">Graph fingerprint</div><strong class="metric-value" id="metric-hash">—</strong><div class="metric-hint">Portable SHA-256 digest</div></div>
  </section>

  <section class="graph-panel" aria-labelledby="graph-heading">
    <div class="section-head">
      <div><div class="section-title" id="graph-heading">Dependency field</div><div class="section-note">Select a module to inspect its contract, imports and effects.</div></div>
      <div class="toolbar">
        <input class="search" id="module-search" type="search" placeholder="Filter modules…" aria-label="Filter modules">
        <button class="tool-button" id="failed-only" type="button" aria-pressed="false">Failed only</button>
      </div>
    </div>
    <div class="graph-scroll"><svg id="module-graph" role="img" aria-label="Reaper module dependency graph"></svg></div>
    <div class="graph-legend">
      <span><i class="legend-dot" style="background:var(--yellow)"></i>Entry point</span>
      <span><i class="legend-dot" style="background:var(--green)"></i>Static checks passed</span>
      <span><i class="legend-dot" style="background:var(--red)"></i>Static checks failed</span>
      <span><i class="legend-dot" style="background:var(--cyan)"></i>Selected module</span>
    </div>
  </section>

  <div class="lower-grid">
    <section class="panel" aria-labelledby="inspector-heading">
      <h2 id="inspector-heading">Module inspector</h2>
      <div class="detail-path" id="detail-path">Select a module in the graph</div>
      <div class="detail-meta" id="detail-meta">No module selected.</div>
      <div class="detail-block"><div class="detail-label">Local effects</div><div class="chips" id="detail-effects"><span class="empty">—</span></div></div>
      <div class="detail-block"><div class="detail-label">Imports</div><ul class="list" id="detail-imports"><li class="empty">—</li></ul></div>
      <div class="detail-block"><div class="detail-label">Exports</div><ul class="list" id="detail-exports"><li class="empty">—</li></ul></div>
      <div class="detail-block"><div class="detail-label">Source SHA-256</div><div class="hash" id="detail-hash">—</div></div>
    </section>

    <section class="panel" aria-labelledby="evidence-heading">
      <h2 id="evidence-heading">Entry points &amp; evidence</h2>
      <ul class="list" id="entry-list"></ul>
      <div class="detail-block"><div class="detail-label">Transitive effect closure</div><div class="chips" id="effect-closure"><span class="empty">None</span></div></div>
      <div class="detail-block"><div class="detail-label">Denied effects</div><div class="chips" id="denied-effects"><span class="empty">No project-specific denials</span></div></div>
      <div class="detail-block"><div class="detail-label">Diagnostics</div><div class="diagnostics" id="diagnostics"><div class="empty">No static-analysis errors.</div></div></div>
    </section>
  </div>

  <footer class="footer"><span>GENERATED FROM REAPER STATIC PROJECT ANALYSIS</span><span>NO SOURCE EXECUTION · NO NETWORK ASSETS · LOCAL HTML ARTIFACT</span></footer>
</main>
<script id="atlas-data" type="application/json">__ATLAS_DATA__</script>
<script>
(() => {
  "use strict";
  const report = JSON.parse(document.getElementById("atlas-data").textContent);
  const modules = report.modules || {};
  const moduleIds = Object.keys(modules).sort();
  const entrypoints = report.entrypoints || [];
  const entryIds = new Set(entrypoints.map((item) => item.entrypoint));
  const svg = document.getElementById("module-graph");
  const ns = "http://www.w3.org/2000/svg";
  const positions = new Map();
  const nodeElements = new Map();

  function setText(id, value) {
    document.getElementById(id).textContent = String(value);
  }
  function svgElement(name, attrs) {
    const node = document.createElementNS(ns, name);
    Object.keys(attrs || {}).forEach((key) => node.setAttribute(key, attrs[key]));
    return node;
  }
  function addChip(parent, value, extraClass) {
    const chip = document.createElement("span");
    chip.className = "chip" + (extraClass ? " " + extraClass : "");
    chip.textContent = String(value);
    parent.appendChild(chip);
  }
  function fillChips(id, values, emptyLabel, extraClass) {
    const host = document.getElementById(id);
    host.replaceChildren();
    if (!values || values.length === 0) {
      const empty = document.createElement("span");
      empty.className = "empty";
      empty.textContent = emptyLabel;
      host.appendChild(empty);
      return;
    }
    values.forEach((value) => addChip(host, value, extraClass));
  }
  function fillRows(id, values, emptyLabel, render) {
    const host = document.getElementById(id);
    host.replaceChildren();
    if (!values || values.length === 0) {
      const empty = document.createElement("li");
      empty.className = "empty";
      empty.textContent = emptyLabel;
      host.appendChild(empty);
      return;
    }
    values.forEach((value) => {
      const row = document.createElement("li");
      row.className = "list-row";
      render(row, value);
      host.appendChild(row);
    });
  }
  function chooseModule(id) {
    const record = modules[id];
    if (!record) return;
    nodeElements.forEach((node) => node.classList.remove("selected"));
    const selected = nodeElements.get(id);
    if (selected) selected.classList.add("selected");
    setText("detail-path", id);
    setText("detail-meta",
      (record.kind === "stdlib" ? "Reaper standard library" : "Project source") +
      " · " + (record.size_bytes || 0) + " bytes · " +
      (record.ok ? "static checks passed" : "static checks failed"));
    fillChips("detail-effects", record.local_effects || [], "No local effects.", "effect");
    fillRows("detail-imports", record.imports || [], "No imports.", (row, value) => {
      const name = document.createElement("span");
      name.className = "list-path";
      name.textContent = value;
      row.appendChild(name);
    });
    fillRows("detail-exports", record.exports || [], "No exported symbols.", (row, value) => {
      const name = document.createElement("span");
      name.className = "list-path";
      name.textContent = value.name + " · " + value.kind;
      row.appendChild(name);
    });
    setText("detail-hash", record.source_sha256 || "Not available");
  }

  setText("project-name", report.project || "Unnamed Reaper project");
  const status = document.getElementById("check-state");
  status.textContent = report.ok ? "STATIC CHECK PASSED" : "STATIC CHECK FAILED";
  status.className = "state " + (report.ok ? "ok" : "bad");
  setText("metric-modules", report.module_count || moduleIds.length);
  setText("metric-bytes", Number(report.total_source_bytes || 0).toLocaleString("en-US"));
  setText("metric-entries", entrypoints.length);
  setText("metric-hash", report.graph_sha256 ? report.graph_sha256.slice(0, 12) + "…" : "Unavailable");
  fillChips("effect-closure", report.effect_closure || [], "No effects detected.", "effect");
  fillChips("denied-effects", report.denied_effects || [], "No project-specific denials.", "deny");

  fillRows("entry-list", entrypoints, "No entry points declared.", (row, entry) => {
    const name = document.createElement("span");
    name.className = "list-path";
    name.textContent = entry.entrypoint;
    const state = document.createElement("span");
    state.className = "list-status" + (entry.ok ? "" : " bad");
    state.textContent = entry.ok ? "PASS" : "FAIL";
    row.append(name, state);
  });

  const diagnosticHost = document.getElementById("diagnostics");
  diagnosticHost.replaceChildren();
  const errors = report.errors || [];
  if (!errors.length) {
    const empty = document.createElement("div");
    empty.className = "empty";
    empty.textContent = "No static-analysis errors.";
    diagnosticHost.appendChild(empty);
  } else {
    errors.forEach((message) => {
      const item = document.createElement("div");
      item.className = "diagnostic";
      item.textContent = message;
      diagnosticHost.appendChild(item);
    });
  }

  if (moduleIds.length === 0) {
    svg.setAttribute("viewBox", "0 0 900 260");
    svg.setAttribute("width", "900");
    svg.setAttribute("height", "260");
    const note = svgElement("text", {x: "32", y: "72", fill: "#91a2b3", "font-size": "14"});
    note.textContent = "No module graph is available for this project report.";
    svg.appendChild(note);
  } else {
    const depth = {};
    const queue = [];
    entryIds.forEach((id) => {
      if (modules[id] && depth[id] === undefined) {
        depth[id] = 0;
        queue.push(id);
      }
    });
    for (let cursor = 0; cursor < queue.length; cursor += 1) {
      const current = queue[cursor];
      (modules[current].imports || []).forEach((dependency) => {
        if (modules[dependency] && depth[dependency] === undefined) {
          depth[dependency] = depth[current] + 1;
          queue.push(dependency);
        }
      });
    }
    moduleIds.forEach((id) => { if (depth[id] === undefined) depth[id] = 0; });
    const layers = new Map();
    moduleIds.forEach((id) => {
      const layer = depth[id];
      if (!layers.has(layer)) layers.set(layer, []);
      layers.get(layer).push(id);
    });
    const layerIds = Array.from(layers.keys()).sort((a, b) => a - b);
    const maxRows = Math.max.apply(null, layerIds.map((layer) => layers.get(layer).length));
    const xGap = 286;
    const yGap = 82;
    const nodeWidth = 218;
    const nodeHeight = 54;
    const width = Math.max(900, 110 + layerIds.length * xGap);
    const height = Math.max(300, 105 + maxRows * yGap);
    svg.setAttribute("viewBox", "0 0 " + width + " " + height);
    svg.setAttribute("width", String(width));
    svg.setAttribute("height", String(height));

    const defs = svgElement("defs", {});
    const marker = svgElement("marker", {id: "arrow", markerWidth: "8", markerHeight: "8", refX: "6", refY: "3", orient: "auto", markerUnits: "strokeWidth"});
    marker.appendChild(svgElement("path", {d: "M0,0 L0,6 L7,3 z", fill: "#71889a"}));
    defs.appendChild(marker);
    svg.appendChild(defs);

    layerIds.forEach((layer, column) => {
      layers.get(layer).sort((a, b) => a.localeCompare(b));
      layers.get(layer).forEach((id, row) => {
        positions.set(id, {x: 52 + column * xGap, y: 34 + row * yGap});
      });
    });

    const edgeGroup = svgElement("g", {"aria-hidden": "true"});
    moduleIds.forEach((source) => {
      const sourcePoint = positions.get(source);
      (modules[source].imports || []).forEach((target) => {
        const targetPoint = positions.get(target);
        if (!targetPoint) return;
        const x1 = sourcePoint.x + nodeWidth;
        const y1 = sourcePoint.y + nodeHeight / 2;
        const x2 = targetPoint.x;
        const y2 = targetPoint.y + nodeHeight / 2;
        const bend = Math.max(34, (x2 - x1) * 0.42);
        const path = svgElement("path", {
          d: "M " + x1 + " " + y1 + " C " + (x1 + bend) + " " + y1 + ", " +
            (x2 - bend) + " " + y2 + ", " + x2 + " " + y2,
          class: "edge",
          "marker-end": "url(#arrow)",
          "data-from": source,
          "data-to": target
        });
        edgeGroup.appendChild(path);
      });
    });
    svg.appendChild(edgeGroup);

    moduleIds.forEach((id) => {
      const record = modules[id];
      const point = positions.get(id);
      const classes = "node " + (record.ok ? "ok" : "bad") + (entryIds.has(id) ? " entry" : "");
      const group = svgElement("g", {
        class: classes,
        transform: "translate(" + point.x + " " + point.y + ")",
        tabindex: "0",
        role: "button",
        "aria-label": "Inspect module " + id,
        "data-node": id
      });
      group.appendChild(svgElement("rect", {width: nodeWidth, height: nodeHeight}));
      const label = svgElement("text", {x: "12", y: "22", class: "node-label"});
      label.textContent = id.length > 29 ? "…" + id.slice(-28) : id;
      group.appendChild(label);
      const meta = svgElement("text", {x: "12", y: "41", class: "node-meta"});
      meta.textContent = (record.imports || []).length + " imports · " +
        (record.local_effects || []).length + " local effects";
      group.appendChild(meta);
      group.addEventListener("click", () => chooseModule(id));
      group.addEventListener("keydown", (event) => {
        if (event.key === "Enter" || event.key === " ") {
          event.preventDefault();
          chooseModule(id);
        }
      });
      nodeElements.set(id, group);
      svg.appendChild(group);
    });
    if (moduleIds.length) chooseModule(entryIds.has(moduleIds[0]) ? moduleIds[0] : moduleIds[0]);
  }

  const search = document.getElementById("module-search");
  const failedOnly = document.getElementById("failed-only");
  function filterGraph() {
    const query = search.value.trim().toLowerCase();
    const failed = failedOnly.getAttribute("aria-pressed") === "true";
    moduleIds.forEach((id) => {
      const record = modules[id];
      const matches = id.toLowerCase().includes(query);
      const visible = matches && (!failed || !record.ok);
      const node = nodeElements.get(id);
      if (node) node.classList.toggle("dim", !visible);
    });
    svg.querySelectorAll(".edge").forEach((edge) => {
      const from = edge.getAttribute("data-from");
      const to = edge.getAttribute("data-to");
      const fromVisible = !nodeElements.get(from)?.classList.contains("dim");
      const toVisible = !nodeElements.get(to)?.classList.contains("dim");
      edge.classList.toggle("dim", !(fromVisible && toVisible));
    });
  }
  search.addEventListener("input", filterGraph);
  failedOnly.addEventListener("click", () => {
    const next = failedOnly.getAttribute("aria-pressed") !== "true";
    failedOnly.setAttribute("aria-pressed", String(next));
    filterGraph();
  });
})();
</script>
</body>
</html>
"""


def _browser_report(report: dict[str, Any]) -> dict[str, Any]:
    """Keep the shareable HTML portable and omit host-specific manifest paths."""
    manifest = report.get("manifest")
    root_text = ""
    if isinstance(manifest, str) and manifest:
        try:
            root_text = str(Path(manifest).expanduser().resolve().parent)
        except OSError:
            root_text = ""

    def redact(value: Any) -> Any:
        if isinstance(value, str):
            return value.replace(root_text, ".") if root_text else value
        if isinstance(value, list):
            return [redact(item) for item in value]
        if isinstance(value, dict):
            return {key: redact(item) for key, item in value.items()}
        return value

    public = {
        key: report.get(key)
        for key in (
            "schema",
            "project",
            "ok",
            "entrypoints",
            "module_count",
            "total_source_bytes",
            "effect_closure",
            "denied_effects",
            "graph_sha256",
            "errors",
            "modules",
        )
    }
    public["modules"] = public.get("modules") or {}
    return redact(public)


def render_atlas(report: dict[str, Any]) -> str:
    """Render a report as an interactive, dependency-free HTML document."""
    if not isinstance(report, dict):
        raise TypeError("project report must be a dictionary")
    payload = json.dumps(
        _browser_report(report),
        ensure_ascii=False,
        sort_keys=True,
        separators=(",", ":"),
    )
    # A JSON script element is safe only after HTML-significant characters are
    # escaped. The page also uses textContent for every untrusted display value.
    payload = (
        payload.replace("&", "\\u0026")
        .replace("<", "\\u003c")
        .replace(">", "\\u003e")
        .replace("\u2028", "\\u2028")
        .replace("\u2029", "\\u2029")
    )
    return _ATLAS_TEMPLATE.replace("__ATLAS_DATA__", payload)


def write_atlas(
    manifest_path: str | Path,
    output_path: str | Path,
) -> tuple[dict[str, Any], Path]:
    """Generate the static project report and atomically replace the chosen output."""
    manifest = Path(manifest_path).expanduser().resolve(strict=True)
    report = check_project(manifest)
    target = Path(output_path).expanduser()
    if target.exists() and target.is_dir():
        raise ValueError(f"atlas output path names a directory: {target}")
    target_identity = target.resolve()
    if target_identity == manifest:
        raise ValueError("atlas output must not overwrite the project manifest")
    for module_id in (report.get("modules") or {}):
        if module_id.startswith("@stdlib/"):
            continue
        source_path = (manifest.parent / module_id).resolve()
        if target_identity == source_path:
            raise ValueError("atlas output must not overwrite a Reaper source module")
    if target.suffix.lower() not in {".html", ".htm"}:
        raise ValueError("atlas output must use the .html or .htm extension")
    target.parent.mkdir(parents=True, exist_ok=True)
    rendered = render_atlas(report)

    descriptor, temporary_name = tempfile.mkstemp(
        prefix="." + target.name + ".",
        suffix=".tmp",
        dir=target.parent,
    )
    temporary_path = Path(temporary_name)
    try:
        with os.fdopen(descriptor, "w", encoding="utf-8", newline="\n") as stream:
            stream.write(rendered)
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary_path, target)
    except OSError:
        try:
            temporary_path.unlink()
        except OSError:
            pass
        raise

    return report, target.resolve()
