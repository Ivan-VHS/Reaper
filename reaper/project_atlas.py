"""Generate a self-contained, read-only HTML map of a Reaper source project."""

from __future__ import annotations

import argparse
import hashlib
import html
import json
from pathlib import Path
from typing import Any

from .project_cli import REPORT_SCHEMA, check_project

ATLAS_SCHEMA = "reaper.project-atlas/v1"


def _escape(value: Any) -> str:
    return html.escape(str(value), quote=True)


def _anchor(path: str) -> str:
    digest = hashlib.sha256(path.encode("utf-8")).hexdigest()[:12]
    return f"module-{digest}"


def _bytes_label(value: Any) -> str:
    try:
        size = max(0, int(value))
    except (TypeError, ValueError):
        return "—"
    units = ("B", "KB", "MB", "GB")
    amount = float(size)
    for unit in units:
        if amount < 1024 or unit == units[-1]:
            if unit == "B":
                return f"{int(amount)} {unit}"
            return f"{amount:.1f} {unit}"
        amount /= 1024
    return f"{size} B"


def build_atlas_report(manifest_path: str | Path) -> dict[str, Any]:
    """Return the existing static project-check report for Atlas rendering."""
    try:
        return check_project(manifest_path)
    except (OSError, UnicodeError, ValueError) as error:
        path = Path(manifest_path).expanduser()
        return {
            "schema": REPORT_SCHEMA,
            "project": path.parent.name or "Reaper project",
            "manifest": str(path),
            "ok": False,
            "entrypoints": [],
            "module_count": 0,
            "total_source_bytes": 0,
            "effect_closure": [],
            "denied_effects": [],
            "graph_sha256": None,
            "modules": {},
            "errors": [f"{type(error).__name__}: {error}"],
        }


def render_atlas_html(report: dict[str, Any]) -> str:
    """Render an accessible, dependency-free project dashboard."""
    project = _escape(report.get("project") or "Untitled Reaper project")
    status_ok = bool(report.get("ok"))
    status_text = "PASS" if status_ok else "NEEDS ATTENTION"
    status_class = "pass" if status_ok else "fail"
    modules = report.get("modules") or {}
    if not isinstance(modules, dict):
        modules = {}

    effects = sorted({
        str(effect)
        for module in modules.values()
        if isinstance(module, dict)
        for effect in module.get("local_effects", [])
    })
    total_bytes = report.get("total_source_bytes", 0)
    entrypoints = report.get("entrypoints") or []
    errors = report.get("errors") or []

    entry_cards: list[str] = []
    for entry in entrypoints:
        if not isinstance(entry, dict):
            continue
        entry_name = str(entry.get("entrypoint", "unknown"))
        entry_ok = bool(entry.get("ok"))
        entry_effects = entry.get("effect_closure") or []
        entry_cards.append(
            '<article class="entry-card">'
            '<div class="entry-top"><span class="eyebrow">ENTRY POINT</span>'
            f'<span class="pill {"pass" if entry_ok else "fail"}">'
            f'{"PASS" if entry_ok else "CHECK"}</span></div>'
            f'<a class="entry-name mono" href="#{_anchor(entry_name)}">'
            f'{_escape(entry_name)}</a>'
            f'<div class="entry-meta">{int(entry.get("module_count", 0) or 0)} modules'
            f' <span>·</span> {len(entry_effects)} effects</div>'
            f'<div class="chip-row">{_effect_chips(entry_effects)}</div>'
            '</article>'
        )

    module_cards: list[str] = []
    for module_path, record in sorted(modules.items()):
        if not isinstance(record, dict):
            continue
        module_ok = bool(record.get("ok"))
        imports = record.get("imports") or []
        local_effects = record.get("local_effects") or []
        module_type = "stdlib" if str(module_path).startswith("reaper-stdlib/") else "project"
        import_links = []
        for imported in imports:
            imported_text = str(imported)
            import_links.append(
                '<a class="dependency-link mono" '
                f'href="#{_anchor(imported_text)}">{_escape(imported_text)}</a>'
            )
        if not import_links:
            import_html = '<span class="quiet">No imports</span>'
        else:
            import_html = '<div class="dependency-list">' + "".join(import_links) + "</div>"

        diagnostics = record.get("diagnostics") or []
        error_diagnostics = [
            item for item in diagnostics
            if isinstance(item, dict) and item.get("severity") == "error"
        ]
        search_text = " ".join([
            str(module_path),
            " ".join(map(str, imports)),
            " ".join(map(str, local_effects)),
            module_type,
        ]).casefold()
        module_cards.append(
            f'<article class="module-card" id="{_anchor(str(module_path))}" '
            f'data-module-card data-ok="{"true" if module_ok else "false"}" '
            f'data-search="{_escape(search_text)}">'
            '<div class="module-head">'
            '<div class="module-title-wrap">'
            f'<span class="file-mark">{ "LIB" if module_type == "stdlib" else "RPR" }</span>'
            f'<h3 class="mono">{_escape(module_path)}</h3>'
            '</div>'
            f'<span class="pill {"pass" if module_ok else "fail"}">'
            f'{"VALID" if module_ok else "ISSUES"}</span>'
            '</div>'
            '<div class="module-meta">'
            f'<span>{_bytes_label(record.get("size_bytes"))}</span>'
            f'<span>{len(imports)} imports</span>'
            f'<span>{len(error_diagnostics)} errors</span>'
            '</div>'
            f'<div class="chip-row">{_effect_chips(local_effects)}</div>'
            '<div class="module-links"><span class="eyebrow">IMPORTS</span>'
            f'{import_html}</div>'
            f'<details class="fingerprint"><summary>Source fingerprint</summary>'
            f'<code>{_escape(record.get("source_sha256") or "not available")}</code>'
            '</details>'
            '</article>'
        )

    if not entry_cards:
        entry_html = '<div class="empty-state">No entrypoints were available in the project manifest.</div>'
    else:
        entry_html = '<div class="entry-grid">' + "".join(entry_cards) + "</div>"

    if not module_cards:
        modules_html = '<div class="empty-state">No source modules were collected. Check the manifest and entrypoint paths.</div>'
    else:
        modules_html = '<div class="module-grid">' + "".join(module_cards) + "</div>"

    if errors:
        error_items = "".join(f"<li>{_escape(item)}</li>" for item in errors)
        diagnostics_html = (
            '<div class="diagnostic-panel">'
            '<div class="diagnostic-heading"><span class="status-dot fail"></span>'
            f'<strong>{len(errors)} diagnostic(s) require attention</strong></div>'
            f'<ul>{error_items}</ul></div>'
        )
    else:
        diagnostics_html = (
            '<div class="diagnostic-panel clean">'
            '<div class="diagnostic-heading"><span class="status-dot pass"></span>'
            '<strong>No project-check errors reported.</strong></div>'
            '<p>The source graph passed the configured static checks. This is not a runtime or native-build certification.</p>'
            '</div>'
        )

    graph_digest = _escape(report.get("graph_sha256") or "unavailable")
    denied_effects = report.get("denied_effects") or []
    effect_summary = ", ".join(map(str, report.get("effect_closure") or [])) or "none"
    denied_summary = ", ".join(map(str, denied_effects)) or "none"
    manifest = _escape(report.get("manifest") or "not resolved")
    module_count = int(report.get("module_count", len(modules)) or 0)
    entry_count = len(entrypoints)
    effect_count = len(report.get("effect_closure") or [])
    pass_label = "Static checks passed" if status_ok else "Static checks need attention"

    return f"""<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="color-scheme" content="dark">
<title>Reaper Nexus · {project}</title>
<style>
:root {{
  color-scheme: dark;
  --bg: #090b0d;
  --surface: #111519;
  --surface-2: #171d22;
  --line: #283139;
  --text: #f3f5f6;
  --muted: #98a3ac;
  --yellow: #f4d229;
  --green: #8bd7a7;
  --red: #ff8c80;
  --radius: 15px;
  font-family: Inter, ui-sans-serif, system-ui, -apple-system, BlinkMacSystemFont, "Segoe UI", sans-serif;
}}
* {{ box-sizing: border-box; }}
html {{ scroll-behavior: smooth; }}
body {{ margin: 0; background: var(--bg); color: var(--text); }}
a {{ color: inherit; }}
.shell {{ width: min(1320px, calc(100% - 48px)); margin: 0 auto; }}
.topbar {{ display: flex; align-items: center; justify-content: space-between; padding: 22px 0; border-bottom: 1px solid var(--line); }}
.brand {{ display: flex; align-items: center; gap: 12px; text-decoration: none; font-weight: 800; letter-spacing: -.04em; }}
.brand-mark {{ display: grid; place-items: center; width: 34px; height: 34px; background: var(--yellow); color: #111; border-radius: 10px; font-size: 15px; font-weight: 950; }}
.brand-name {{ font-size: 15px; }}
.brand-sub {{ margin-left: 8px; color: var(--muted); font-size: 11px; letter-spacing: .14em; font-weight: 650; }}
.top-meta {{ color: var(--muted); font: 11px/1.4 ui-monospace, SFMono-Regular, Menlo, monospace; text-align: right; }}
.hero {{ display: flex; justify-content: space-between; align-items: flex-end; gap: 28px; padding: 58px 0 34px; }}
.eyebrow {{ color: var(--muted); font: 700 10px/1.4 ui-monospace, SFMono-Regular, Menlo, monospace; letter-spacing: .16em; }}
.hero h1 {{ margin: 13px 0 10px; font-size: clamp(34px, 5vw, 61px); line-height: .98; letter-spacing: -.065em; overflow-wrap: anywhere; }}
.hero p {{ max-width: 650px; color: var(--muted); line-height: 1.65; margin: 0; font-size: 14px; }}
.status-card {{ min-width: 205px; padding: 17px 19px; border: 1px solid var(--line); border-radius: var(--radius); background: var(--surface); }}
.status-card .pill {{ margin-top: 10px; }}
.pill {{ display: inline-flex; align-items: center; gap: 7px; border-radius: 100px; padding: 5px 9px; border: 1px solid var(--line); color: var(--muted); font: 750 9px/1 ui-monospace, SFMono-Regular, Menlo, monospace; letter-spacing: .08em; white-space: nowrap; }}
.pill.pass {{ color: var(--green); border-color: #315743; background: #102218; }}
.pill.fail {{ color: var(--red); border-color: #67403c; background: #291715; }}
.stats {{ display: grid; grid-template-columns: repeat(4, minmax(0, 1fr)); gap: 12px; margin: 4px 0 54px; }}
.stat {{ min-width: 0; padding: 19px; background: var(--surface); border: 1px solid var(--line); border-radius: var(--radius); }}
.stat-value {{ font: 750 29px/1.1 ui-monospace, SFMono-Regular, Menlo, monospace; letter-spacing: -.06em; }}
.stat-label {{ margin-top: 8px; color: var(--muted); font-size: 11px; }}
.section {{ margin: 0 0 52px; scroll-margin-top: 24px; }}
.section-head {{ display: flex; align-items: flex-end; justify-content: space-between; gap: 20px; margin-bottom: 18px; }}
.section h2 {{ margin: 5px 0 0; font-size: 23px; letter-spacing: -.045em; }}
.section-note {{ color: var(--muted); font-size: 12px; }}
.entry-grid {{ display: grid; grid-template-columns: repeat(auto-fit, minmax(235px, 1fr)); gap: 12px; }}
.entry-card {{ padding: 17px; background: var(--surface); border: 1px solid var(--line); border-radius: var(--radius); min-width: 0; }}
.entry-top {{ display: flex; justify-content: space-between; align-items: center; }}
.entry-name {{ display: block; margin: 18px 0 9px; text-decoration: none; overflow-wrap: anywhere; font-size: 13px; font-weight: 700; }}
.entry-name:hover {{ color: var(--yellow); }}
.entry-meta {{ color: var(--muted); font-size: 11px; }}
.entry-meta span {{ padding: 0 5px; color: #59646c; }}
.chip-row {{ display: flex; flex-wrap: wrap; gap: 6px; margin-top: 12px; }}
.chip {{ padding: 4px 7px; border-radius: 5px; background: #242b30; color: #d3d9dd; font: 10px/1.25 ui-monospace, SFMono-Regular, Menlo, monospace; }}
.toolbar {{ display: flex; align-items: center; gap: 9px; }}
.search {{ width: min(340px, 48vw); min-height: 38px; padding: 0 12px; color: var(--text); background: var(--surface); border: 1px solid var(--line); border-radius: 9px; outline: none; }}
.search:focus, .filter:focus {{ border-color: var(--yellow); }}
.filter {{ min-height: 38px; padding: 0 10px; color: var(--text); background: var(--surface); border: 1px solid var(--line); border-radius: 9px; }}
.module-grid {{ display: grid; grid-template-columns: repeat(auto-fit, minmax(310px, 1fr)); gap: 12px; }}
.module-card {{ min-width: 0; padding: 17px; background: var(--surface); border: 1px solid var(--line); border-radius: var(--radius); scroll-margin-top: 24px; }}
.module-card[hidden] {{ display: none; }}
.module-head {{ display: flex; align-items: flex-start; justify-content: space-between; gap: 12px; }}
.module-title-wrap {{ display: flex; min-width: 0; gap: 10px; align-items: flex-start; }}
.file-mark {{ display: grid; place-items: center; flex: 0 0 36px; height: 29px; border-radius: 7px; background: var(--yellow); color: #101010; font: 900 9px/1 ui-monospace, SFMono-Regular, Menlo, monospace; }}
.module-card h3 {{ margin: 5px 0 0; font-size: 12px; line-height: 1.45; overflow-wrap: anywhere; }}
.module-meta {{ display: flex; flex-wrap: wrap; gap: 14px; margin-top: 14px; color: var(--muted); font: 10px/1.4 ui-monospace, SFMono-Regular, Menlo, monospace; }}
.module-links {{ margin-top: 17px; border-top: 1px solid var(--line); padding-top: 14px; }}
.dependency-list {{ display: flex; flex-wrap: wrap; gap: 6px; margin-top: 9px; }}
.dependency-link {{ display: inline-flex; max-width: 100%; padding: 5px 7px; border: 1px solid #303b43; border-radius: 6px; color: #dce1e4; text-decoration: none; font-size: 10px; overflow-wrap: anywhere; }}
.dependency-link:hover {{ border-color: var(--yellow); color: var(--yellow); }}
.quiet {{ display: inline-block; margin-top: 9px; color: var(--muted); font-size: 11px; }}
.fingerprint {{ margin-top: 13px; color: var(--muted); font-size: 10px; }}
.fingerprint summary {{ cursor: pointer; }}
.fingerprint code {{ display: block; margin-top: 8px; padding: 9px; border-radius: 7px; background: #090d10; color: #c6d0d6; overflow-wrap: anywhere; font-size: 10px; }}
.diagnostic-panel {{ padding: 19px; border: 1px solid #67403c; background: #211514; border-radius: var(--radius); }}
.diagnostic-panel.clean {{ border-color: #315743; background: #101b15; }}
.diagnostic-heading {{ display: flex; align-items: center; gap: 9px; font-size: 13px; }}
.status-dot {{ width: 8px; height: 8px; border-radius: 50%; }}
.status-dot.pass {{ background: var(--green); }}
.status-dot.fail {{ background: var(--red); }}
.diagnostic-panel ul {{ margin: 14px 0 0; padding-left: 19px; color: #e7c5c1; font: 11px/1.7 ui-monospace, SFMono-Regular, Menlo, monospace; overflow-wrap: anywhere; }}
.diagnostic-panel p {{ color: #bbd3c2; font-size: 12px; line-height: 1.6; margin: 10px 0 0; }}
.integrity {{ display: grid; grid-template-columns: 1fr 1fr; gap: 12px; }}
.integrity-card {{ min-width: 0; background: var(--surface); border: 1px solid var(--line); border-radius: var(--radius); padding: 18px; }}
.integrity-card p {{ margin: 8px 0 0; color: var(--muted); line-height: 1.6; font-size: 12px; }}
.integrity-card code {{ display: block; margin-top: 10px; color: var(--yellow); font: 10px/1.6 ui-monospace, SFMono-Regular, Menlo, monospace; overflow-wrap: anywhere; }}
.empty-state {{ padding: 28px; border: 1px dashed var(--line); border-radius: var(--radius); color: var(--muted); text-align: center; font-size: 12px; }}
.footer {{ display: flex; justify-content: space-between; gap: 20px; padding: 22px 0 34px; border-top: 1px solid var(--line); color: var(--muted); font-size: 10px; line-height: 1.6; }}
.mono {{ font-family: ui-monospace, SFMono-Regular, Menlo, Consolas, monospace; }}
@media (max-width: 760px) {{
  .shell {{ width: min(100% - 28px, 1320px); }}
  .hero {{ align-items: flex-start; flex-direction: column; padding-top: 40px; }}
  .status-card {{ width: 100%; }}
  .stats {{ grid-template-columns: repeat(2, minmax(0, 1fr)); margin-bottom: 42px; }}
  .section-head {{ align-items: flex-start; flex-direction: column; }}
  .toolbar {{ width: 100%; }}
  .search {{ width: 100%; }}
  .module-grid {{ grid-template-columns: 1fr; }}
  .integrity {{ grid-template-columns: 1fr; }}
  .footer {{ flex-direction: column; }}
}}
</style>
</head>
<body>
<div class="shell">
<header class="topbar">
  <a class="brand" href="#top" aria-label="Reaper Nexus home">
    <span class="brand-mark">R/</span>
    <span class="brand-name">REAPER <span class="brand-sub">NEXUS / ATLAS</span></span>
  </a>
  <div class="top-meta">PROJECT MAP · V1<br>READ-ONLY STATIC ANALYSIS</div>
</header>

<main id="top">
<section class="hero">
  <div>
    <div class="eyebrow">LANGUAGE WORKSPACE / PROJECT INTELLIGENCE</div>
    <h1>{project}</h1>
    <p>One view of the source project: entrypoints, transitive imports, module health, declared effects and content fingerprints — assembled from the existing Reaper checker.</p>
  </div>
  <div class="status-card">
    <div class="eyebrow">PROJECT STATE</div>
    <div class="pill {status_class}">{status_text}</div>
    <div class="section-note" style="margin-top:10px">{_escape(pass_label)}</div>
  </div>
</section>

<section class="stats" aria-label="Project summary">
  <div class="stat"><div class="stat-value">{module_count}</div><div class="stat-label">Modules in import closure</div></div>
  <div class="stat"><div class="stat-value">{entry_count}</div><div class="stat-label">Entrypoints</div></div>
  <div class="stat"><div class="stat-value">{_escape(_bytes_label(total_bytes))}</div><div class="stat-label">Source bytes scanned</div></div>
  <div class="stat"><div class="stat-value">{effect_count}</div><div class="stat-label">Effects in closure</div></div>
</section>

<section class="section" id="entrypoints">
  <div class="section-head">
    <div><div class="eyebrow">01 / STARTING POINTS</div><h2>Entrypoints</h2></div>
    <div class="section-note">Each route is checked with its transitive import closure.</div>
  </div>
  {entry_html}
</section>

<section class="section" id="modules">
  <div class="section-head">
    <div><div class="eyebrow">02 / SOURCE GRAPH</div><h2>Module atlas</h2></div>
    <div class="toolbar">
      <input class="search" id="module-search" type="search" placeholder="Find module, import or effect…" aria-label="Search modules">
      <select class="filter" id="module-filter" aria-label="Filter module state">
        <option value="all">All modules</option>
        <option value="valid">Valid</option>
        <option value="issues">With issues</option>
      </select>
    </div>
  </div>
  {modules_html}
  <p class="section-note" id="module-count" aria-live="polite" style="margin-top:12px">{len(modules)} module(s) shown.</p>
</section>

<section class="section" id="diagnostics">
  <div class="section-head">
    <div><div class="eyebrow">03 / QUALITY GATE</div><h2>Diagnostics</h2></div>
    <div class="section-note">Static checker output; no source execution.</div>
  </div>
  {diagnostics_html}
</section>

<section class="section" id="integrity">
  <div class="section-head">
    <div><div class="eyebrow">04 / INTEGRITY</div><h2>Project fingerprints</h2></div>
  </div>
  <div class="integrity">
    <article class="integrity-card">
      <div class="eyebrow">IMPORT GRAPH SHA-256</div>
      <code>{graph_digest}</code>
      <p>Deterministic digest of the checked entrypoints and module graph. Use it to compare project graph snapshots.</p>
    </article>
    <article class="integrity-card">
      <div class="eyebrow">EFFECT POLICY</div>
      <p><strong>Observed:</strong> {_escape(effect_summary)}</p>
      <p><strong>Denied:</strong> {_escape(denied_summary)}</p>
      <p>Effect declarations describe static requirements; they do not grant host capabilities.</p>
    </article>
  </div>
</section>
</main>

<footer class="footer">
  <span>REAPER NEXUS · PROJECT ATLAS<br>Generated from {manifest}</span>
  <span>Self-contained HTML · No network assets · No program execution</span>
</footer>
</div>
<script>
(() => {
  const search = document.getElementById("module-search");
  const filter = document.getElementById("module-filter");
  const cards = Array.from(document.querySelectorAll("[data-module-card]"));
  const count = document.getElementById("module-count");
  const apply = () => {
    const query = search.value.trim().toLocaleLowerCase();
    const mode = filter.value;
    let visible = 0;
    for (const card of cards) {
      const matchesText = !query || card.dataset.search.includes(query);
      const matchesState = mode === "all"
        || (mode === "valid" && card.dataset.ok === "true")
        || (mode === "issues" && card.dataset.ok !== "true");
      const show = matchesText && matchesState;
      card.hidden = !show;
      if (show) visible += 1;
    }
    count.textContent = visible + " of " + cards.length + " module(s) shown.";
  };
  search.addEventListener("input", apply);
  filter.addEventListener("change", apply);
  apply();
})();
</script>
</body>
</html>
"""


def _effect_chips(values: Any) -> str:
    effects = sorted({str(value) for value in (values or [])})
    if not effects:
        return '<span class="chip">no effects</span>'
    return "".join(f'<span class="chip">{_escape(effect)}</span>' for effect in effects)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="reaper project atlas",
        description="Generate a self-contained visual map of a Reaper project without executing source.",
    )
    parser.add_argument("manifest", type=Path, help="path to reaper.project.json")
    parser.add_argument(
        "--output", type=Path,
        help="HTML destination (default: reaper-atlas.html beside the manifest)",
    )
    parser.add_argument("--json", action="store_true", help="print the static project report as JSON")
    args = parser.parse_args(argv)

    report = build_atlas_report(args.manifest)
    if args.json:
        print(json.dumps(report, ensure_ascii=False, sort_keys=True, indent=2))
        return 0 if report.get("ok") else 1

    output = args.output or args.manifest.expanduser().resolve().parent / "reaper-atlas.html"
    try:
        output.parent.mkdir(parents=True, exist_ok=True)
        temporary = output.with_name(output.name + ".tmp")
        temporary.write_text(render_atlas_html(report), encoding="utf-8", newline="\n")
        temporary.replace(output)
    except OSError as error:
        parser.exit(2, f"reaper project atlas: cannot write {output}: {error}\n")

    print(f"Reaper Nexus Atlas: {output}")
    print(f"Project: {report.get('project', args.manifest.parent.name)}")
    print(f"Modules: {report.get('module_count', 0)} · Entrypoints: {len(report.get('entrypoints') or [])}")
    print("REAPER_PROJECT_ATLAS_V1:" + ("PASS" if report.get("ok") else "FAIL"))
    return 0 if report.get("ok") else 1


if __name__ == "__main__":
    raise SystemExit(main())
