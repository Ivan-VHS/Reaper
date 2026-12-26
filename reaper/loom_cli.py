"""Reaper Loom: deterministic project inspection and offline passports."""

from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path, PurePosixPath
from typing import Any

from .project_cli import REPORT_SCHEMA, ProjectCheckError, check_project


def _manifest_path(project: Path) -> Path:
    candidate = project.expanduser()
    if candidate.is_dir():
        return candidate / "reaper.project.json"
    return candidate


def _load_report(project: Path) -> dict[str, Any]:
    manifest = _manifest_path(project)
    try:
        return check_project(manifest)
    except (ProjectCheckError, OSError, UnicodeError, ValueError) as error:
        return {
            "schema": REPORT_SCHEMA,
            "project": manifest.parent.name or "unnamed-project",
            "manifest": str(manifest.resolve(strict=False)),
            "ok": False,
            "entrypoints": [],
            "module_count": 0,
            "total_source_bytes": 0,
            "effect_closure": [],
            "denied_effects": [],
            "graph_sha256": None,
            "modules": {},
            "edges": [],
            "errors": [f"{type(error).__name__}: {error}"],
        }


def _passport_data(report: dict[str, Any]) -> dict[str, Any]:
    modules = report.get("modules", {})
    if isinstance(modules, dict):
        module_items = [modules[name] for name in sorted(modules)]
    else:
        module_items = []
    return {
        "schema": "reaper.loom-passport/v1",
        "project": report.get("project", "unnamed-project"),
        "ok": bool(report.get("ok")),
        "module_count": int(report.get("module_count", len(module_items))),
        "edge_count": len(report.get("edges", [])),
        "total_source_bytes": int(report.get("total_source_bytes", 0)),
        "effect_closure": report.get("effect_closure", []),
        "denied_effects": report.get("denied_effects", []),
        "graph_sha256": report.get("graph_sha256"),
        "entrypoints": report.get("entrypoints", []),
        "modules": module_items,
        "edges": report.get("edges", []),
        "errors": report.get("errors", []),
    }


def _render_passport(report: dict[str, Any]) -> str:
    payload = json.dumps(
        _passport_data(report),
        ensure_ascii=False,
        sort_keys=True,
        separators=(",", ":"),
    )
    # Keep untrusted project labels and paths inert inside the embedded JSON.
    for character, escaped in (
        ("&", r"\u0026"),
        ("<", r"\u003c"),
        (">", r"\u003e"),
        ("\u2028", r"\u2028"),
        ("\u2029", r"\u2029"),
    ):
        payload = payload.replace(character, escaped)

    return _HTML_TEMPLATE.replace("__LOOM_DATA__", payload)


def _build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="reaper loom",
        description="Inspect a Reaper project and create a self-contained project passport.",
    )
    commands = parser.add_subparsers(dest="command", required=True)

    check = commands.add_parser(
        "check",
        help="validate the project and print its module graph and integrity result",
    )
    check.add_argument(
        "project",
        type=Path,
        help="project directory or path to reaper.project.json",
    )
    check.add_argument("--json", action="store_true", help="emit the complete report as JSON")

    passport = commands.add_parser(
        "passport",
        help="generate a self-contained HTML project passport",
    )
    passport.add_argument(
        "project",
        type=Path,
        help="project directory or path to reaper.project.json",
    )
    passport.add_argument(
        "-o",
        "--output",
        required=True,
        type=Path,
        help="destination HTML file",
    )
    passport.add_argument("--json", action="store_true", help="emit a machine-readable result")
    return parser


def _print_check(report: dict[str, Any], as_json: bool) -> None:
    if as_json:
        print(json.dumps(report, ensure_ascii=False, sort_keys=True))
        return

    state = "PASS" if report.get("ok") else "FAIL"
    print(
        f"{report.get('project', 'unnamed-project')}: {state} · "
        f"{report.get('module_count', 0)} module(s) · "
        f"{len(report.get('edges', []))} dependency edge(s) · "
        f"{report.get('total_source_bytes', 0)} source byte(s)"
    )
    if report.get("effect_closure"):
        print("Effects: " + ", ".join(report["effect_closure"]))
    else:
        print("Effects: none")
    print("Graph SHA-256: " + str(report.get("graph_sha256") or "unavailable"))
    for error in report.get("errors", []):
        print("ERROR: " + error)
    print(f"REAPER_LOOM_CHECK_V1:{state}")


def main(argv: list[str] | None = None) -> int:
    parser = _build_parser()
    args = parser.parse_args(argv)
    report = _load_report(args.project)

    if args.command == "check":
        _print_check(report, args.json)
        return 0 if report.get("ok") else 1

    manifest = _manifest_path(args.project).resolve(strict=False)
    destination = args.output.expanduser().resolve(strict=False)
    if destination == manifest or (destination.exists() and destination.suffix.casefold() == ".rpr"):
        print(
            "reaper loom: refusing to overwrite a project manifest or Reaper source file",
            file=sys.stderr,
        )
        return 2

    try:
        destination.parent.mkdir(parents=True, exist_ok=True)
        destination.write_text(_render_passport(report), encoding="utf-8", newline="\n")
    except OSError as error:
        print(f"reaper loom: cannot write passport: {error}", file=sys.stderr)
        return 2

    result = {
        "ok": bool(report.get("ok")),
        "project": report.get("project"),
        "output": str(destination),
        "module_count": report.get("module_count", 0),
        "edge_count": len(report.get("edges", [])),
        "graph_sha256": report.get("graph_sha256"),
        "errors": report.get("errors", []),
    }
    if args.json:
        print(json.dumps(result, ensure_ascii=False, sort_keys=True))
    else:
        state = "verified" if report.get("ok") else "contains findings"
        print(f"Reaper Loom passport {state}: {destination}")
        print(
            f"{result['module_count']} module(s) · {result['edge_count']} edge(s) · "
            f"SHA-256 {result['graph_sha256'] or 'unavailable'}"
        )
    return 0 if report.get("ok") else 1


_HTML_TEMPLATE = r"""<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="color-scheme" content="dark">
<title>Reaper Loom — Project Passport</title>
<style>
:root{color-scheme:dark;--bg:#090909;--panel:#111;--panel2:#171717;--line:#2b2b2b;--text:#f4f4f0;--muted:#989891;--accent:#f2df45;--bad:#ff7777;--good:#d9e77a;font-family:Inter,ui-sans-serif,system-ui,-apple-system,"Segoe UI",sans-serif}
*{box-sizing:border-box}body{margin:0;background:radial-gradient(ellipse at 80% 0%,#202015 0,transparent 34%),var(--bg);color:var(--text);min-height:100vh}
.shell{max-width:1180px;margin:0 auto;padding:40px 28px 64px}.topline{display:flex;align-items:center;justify-content:space-between;gap:16px;border-bottom:1px solid var(--line);padding-bottom:18px}
.brand{font-size:12px;letter-spacing:.18em;color:var(--accent);font-weight:800}.format{color:var(--muted);font:11px ui-monospace,monospace;letter-spacing:.08em}
.hero{display:flex;align-items:flex-end;justify-content:space-between;gap:24px;padding:42px 0 28px}.eyebrow{font:11px ui-monospace,monospace;color:var(--muted);letter-spacing:.14em;text-transform:uppercase}
h1{font-size:clamp(34px,6vw,58px);line-height:1.02;letter-spacing:-.055em;margin:10px 0 12px}.intro{max-width:650px;color:var(--muted);font-size:15px;line-height:1.65;margin:0}
.status{border:1px solid var(--line);padding:10px 14px;border-radius:2px;font:700 11px ui-monospace,monospace;letter-spacing:.12em;white-space:nowrap}.status.good{border-color:#606c25;color:var(--good);background:#171b0c}.status.bad{border-color:#6a3636;color:var(--bad);background:#1d1010}
.metrics{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:10px;margin:10px 0 32px}.metric{background:linear-gradient(145deg,var(--panel2),var(--panel));border:1px solid var(--line);padding:18px;min-height:100px}.metric span{display:block;color:var(--muted);font:10px ui-monospace,monospace;letter-spacing:.12em;text-transform:uppercase}.metric strong{display:block;font-size:29px;letter-spacing:-.04em;margin-top:10px}
.section{margin:34px 0}.section-head{display:flex;justify-content:space-between;align-items:center;gap:12px;border-bottom:1px solid var(--line);padding-bottom:12px;margin-bottom:14px}.section h2{font-size:14px;letter-spacing:.08em;text-transform:uppercase;margin:0}.count{font:11px ui-monospace,monospace;color:var(--muted)}
.search{width:min(300px,50%);background:#0d0d0d;border:1px solid var(--line);color:var(--text);padding:10px 12px;font:12px ui-monospace,monospace;outline:none}.search:focus{border-color:var(--accent)}
.modules{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:10px}.module{border:1px solid var(--line);background:var(--panel);padding:16px;min-width:0}.module-top{display:flex;justify-content:space-between;gap:12px;align-items:flex-start}.module-name{font:700 13px ui-monospace,monospace;overflow-wrap:anywhere}.module-state{font:10px ui-monospace,monospace;color:var(--good);white-space:nowrap}.module-meta{color:var(--muted);font:11px ui-monospace,monospace;line-height:1.65;margin-top:12px;overflow-wrap:anywhere}.chips{display:flex;flex-wrap:wrap;gap:6px;margin-top:12px}.chip{font:10px ui-monospace,monospace;border:1px solid #45452d;color:#d6ca66;padding:4px 7px}
.edges{list-style:none;padding:0;margin:0;display:grid;gap:7px}.edge{display:flex;align-items:center;gap:12px;background:var(--panel);border:1px solid var(--line);padding:12px 14px;font:12px ui-monospace,monospace;overflow-wrap:anywhere}.edge .arrow{color:var(--accent)}.edge code{color:var(--text)}
.fingerprint{border:1px solid var(--line);background:var(--panel);padding:16px;overflow-wrap:anywhere;font:11px ui-monospace,monospace;color:var(--muted);line-height:1.8}.fingerprint strong{color:var(--accent);font-weight:600}
.entry-list,.issue-list{padding-left:20px;color:var(--muted);font:12px ui-monospace,monospace;line-height:1.9}.empty{border:1px dashed var(--line);padding:18px;color:var(--muted);font-size:12px}
footer{border-top:1px solid var(--line);padding-top:16px;margin-top:48px;display:flex;justify-content:space-between;gap:12px;color:var(--muted);font:10px ui-monospace,monospace;letter-spacing:.07em}
@media(max-width:760px){.shell{padding:24px 16px 44px}.hero{align-items:flex-start;flex-direction:column}.metrics{grid-template-columns:repeat(2,minmax(0,1fr))}.modules{grid-template-columns:1fr}.section-head{align-items:flex-start;flex-direction:column}.search{width:100%}footer{flex-direction:column}}
</style>
</head>
<body>
<main class="shell">
  <div class="topline"><div class="brand">REAPER LOOM / PROJECT SYSTEM</div><div class="format">PASSPORT FORMAT 1.0</div></div>
  <header class="hero">
    <div><div class="eyebrow">Project identity / canonical descriptor</div><h1 id="project-name">Project</h1><p class="intro">One project. One dependency graph. One verifiable view of the source that connects it.</p></div>
    <div id="status" class="status">CHECKING</div>
  </header>
  <section class="metrics" aria-label="Project metrics">
    <div class="metric"><span>Declared modules</span><strong id="metric-modules">0</strong></div>
    <div class="metric"><span>Dependency edges</span><strong id="metric-edges">0</strong></div>
    <div class="metric"><span>Source footprint</span><strong id="metric-bytes">0 B</strong></div>
    <div class="metric"><span>Effect surface</span><strong id="metric-effects">0</strong></div>
  </section>
  <section class="section">
    <div class="section-head"><h2>Module fabric</h2><input class="search" id="module-filter" type="search" placeholder="Filter modules, imports, effects…"><span class="count" id="module-count">0 MODULES</span></div>
    <div class="modules" id="module-list"></div>
  </section>
  <section class="section">
    <div class="section-head"><h2>Dependency flow</h2><span class="count" id="edge-count">0 EDGES</span></div>
    <ol class="edges" id="edge-list"></ol>
  </section>
  <section class="section">
    <div class="section-head"><h2>Entrypoints</h2><span class="count">PROJECT ROOTS</span></div>
    <ul class="entry-list" id="entry-list"></ul>
  </section>
  <section class="section">
    <div class="section-head"><h2>Integrity report</h2><span class="count" id="issue-count">0 FINDINGS</span></div>
    <div class="fingerprint"><div>GRAPH FINGERPRINT</div><strong id="fingerprint">Unavailable</strong><div style="margin-top:10px">EFFECT CLOSURE: <span id="effect-list">none</span></div><div>DENIED EFFECTS: <span id="denied-list">none</span></div></div>
    <ul class="issue-list" id="issue-list"></ul>
  </section>
  <footer><span>GENERATED BY REAPER LOOM</span><span>OFFLINE / SELF-CONTAINED / NO CODE EXECUTION</span></footer>
</main>
<script id="loom-data" type="application/json">__LOOM_DATA__</script>
<script>
(() => {
  "use strict";
  const data = JSON.parse(document.getElementById("loom-data").textContent);
  const byId = (id) => document.getElementById(id);
  const setText = (id, value) => { byId(id).textContent = value; };
  const modules = Array.isArray(data.modules) ? data.modules : [];
  const edges = Array.isArray(data.edges) ? data.edges : [];
  const effects = Array.isArray(data.effect_closure) ? data.effect_closure : [];
  const denied = Array.isArray(data.denied_effects) ? data.denied_effects : [];
  const errors = Array.isArray(data.errors) ? data.errors : [];
  const entries = Array.isArray(data.entrypoints) ? data.entrypoints : [];
  const status = byId("status");
  setText("project-name", data.project || "Unnamed project");
  status.textContent = data.ok ? "PROJECT VERIFIED" : "NEEDS ATTENTION";
  status.className = "status " + (data.ok ? "good" : "bad");
  setText("metric-modules", String(data.module_count ?? modules.length));
  setText("metric-edges", String(data.edge_count ?? edges.length));
  setText("metric-bytes", formatBytes(data.total_source_bytes || 0));
  setText("metric-effects", String(effects.length));
  setText("module-count", modules.length + " MODULES");
  setText("edge-count", edges.length + " EDGES");
  setText("issue-count", errors.length + " FINDINGS");
  setText("fingerprint", data.graph_sha256 || "Unavailable");
  setText("effect-list", effects.length ? effects.join(", ") : "none");
  setText("denied-list", denied.length ? denied.join(", ") : "none");

  function formatBytes(value) {
    if (value < 1024) return value + " B";
    if (value < 1024 * 1024) return (value / 1024).toFixed(1) + " KiB";
    return (value / (1024 * 1024)).toFixed(2) + " MiB";
  }
  function addChip(parent, value) {
    const chip = document.createElement("span");
    chip.className = "chip";
    chip.textContent = value;
    parent.appendChild(chip);
  }
  function renderModules() {
    const query = byId("module-filter").value.trim().toLowerCase();
    const list = byId("module-list");
    list.replaceChildren();
    const visible = modules.filter((module) => {
      const haystack = [module.path, ...(module.imports || []), ...(module.local_effects || [])].join(" ").toLowerCase();
      return haystack.includes(query);
    });
    setText("module-count", visible.length + " / " + modules.length + " MODULES");
    if (!visible.length) {
      const empty = document.createElement("div");
      empty.className = "empty";
      empty.textContent = "No modules match this filter.";
      list.appendChild(empty);
      return;
    }
    for (const module of visible) {
      const card = document.createElement("article");
      card.className = "module";
      const top = document.createElement("div");
      top.className = "module-top";
      const name = document.createElement("div");
      name.className = "module-name";
      name.textContent = module.path || "unnamed module";
      const state = document.createElement("div");
      state.className = "module-state";
      state.textContent = module.ok ? "ANALYZED" : "REVIEW";
      top.append(name, state);
      const meta = document.createElement("div");
      meta.className = "module-meta";
      const digest = module.source_sha256 || "unavailable";
      meta.textContent = formatBytes(module.size_bytes || 0) + " · SHA-256 " + digest.slice(0, 16) + "… · " + ((module.imports || []).length) + " import(s)";
      const chips = document.createElement("div");
      chips.className = "chips";
      for (const effect of (module.local_effects || [])) addChip(chips, effect);
      if (!(module.local_effects || []).length) addChip(chips, "pure / no inferred effects");
      card.append(top, meta, chips);
      list.appendChild(card);
    }
  }
  renderModules();
  byId("module-filter").addEventListener("input", renderModules);

  const edgeList = byId("edge-list");
  if (!edges.length) {
    const empty = document.createElement("li");
    empty.className = "empty";
    empty.textContent = "No dependency edges declared.";
    edgeList.appendChild(empty);
  } else {
    for (const edge of edges) {
      const item = document.createElement("li");
      item.className = "edge";
      const from = document.createElement("code");
      from.textContent = edge.from;
      const arrow = document.createElement("span");
      arrow.className = "arrow";
      arrow.textContent = "→";
      const to = document.createElement("code");
      to.textContent = edge.to;
      item.append(from, arrow, to);
      edgeList.appendChild(item);
    }
  }

  const entryList = byId("entry-list");
  if (!entries.length) {
    const item = document.createElement("li");
    item.textContent = "No valid entrypoint was resolved.";
    entryList.appendChild(item);
  } else {
    for (const entry of entries) {
      const item = document.createElement("li");
      const label = entry.ok ? "PASS" : "FAIL";
      item.textContent = label + " · " + (entry.entrypoint || "unknown entrypoint") + " · " + (entry.module_count || 0) + " module(s)";
      entryList.appendChild(item);
    }
  }

  const issueList = byId("issue-list");
  if (!errors.length) {
    const item = document.createElement("li");
    item.textContent = "All project integrity checks passed.";
    issueList.appendChild(item);
  } else {
    for (const message of errors) {
      const item = document.createElement("li");
      item.textContent = message;
      issueList.appendChild(item);
    }
  }
})();
</script>
</body>
</html>
"""


if __name__ == "__main__":
    raise SystemExit(main())
