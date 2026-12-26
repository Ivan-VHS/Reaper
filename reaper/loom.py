"""Offline workspace atlas for multi-file Reaper projects."""

from __future__ import annotations

import argparse
import html
import json
import os
from pathlib import Path
import sys
import tempfile
from typing import Any

from .project_cli import ProjectCheckError, check_project


_STYLE = """
:root{color-scheme:dark;--bg:#0c0d0f;--panel:#15181a;--panel2:#1b1f20;--line:#303638;--ink:#f3f1e9;--muted:#9ba19f;--acid:#e8f05a;--green:#a8e5a0;--amber:#f1cb76;--red:#ff8f86;font-family:Inter,ui-sans-serif,system-ui,-apple-system,BlinkMacSystemFont,"Segoe UI",sans-serif}
*{box-sizing:border-box}body{margin:0;background:radial-gradient(ellipse at 15% 0%,#20251a 0,transparent 31rem),var(--bg);color:var(--ink)}
.shell{max-width:1240px;margin:0 auto;padding:40px 28px 60px}.topline{display:flex;justify-content:space-between;gap:16px;align-items:center;border-bottom:1px solid var(--line);padding-bottom:18px}
.brand{display:flex;align-items:center;gap:12px;font-size:13px;font-weight:800;letter-spacing:.16em;text-transform:uppercase}.brand-mark{display:grid;place-items:center;width:34px;height:34px;border-radius:10px;background:var(--acid);color:#111;font-weight:950;font-size:18px}
.top-meta,.eyebrow{color:var(--muted);font-size:10px;font-weight:800;letter-spacing:.15em;text-transform:uppercase}.hero{display:grid;grid-template-columns:minmax(0,1fr) auto;gap:26px;align-items:end;padding:48px 0 32px}
h1{font-size:clamp(38px,7vw,76px);letter-spacing:-.065em;line-height:.96;margin:13px 0 15px;overflow-wrap:anywhere}.subtitle{max-width:680px;color:#b5bab8;font-size:15px;line-height:1.65;margin:0}
.hero-state{min-width:180px;border:1px solid var(--line);background:var(--panel);padding:17px 19px;border-radius:16px}.hero-state strong{display:block;font-size:25px;letter-spacing:-.04em;margin:7px 0}.hero-state.pass strong{color:var(--green)}.hero-state.fail strong{color:var(--amber)}
.metrics{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:12px;margin-bottom:38px}.metric{border:1px solid var(--line);background:linear-gradient(145deg,var(--panel2),var(--panel));border-radius:15px;padding:19px;min-height:108px}
.metric strong{display:block;font-size:30px;letter-spacing:-.055em;margin-top:11px}.metric small{color:var(--muted);font-size:11px}
.section-head{display:flex;align-items:end;justify-content:space-between;gap:18px;margin:35px 0 16px}h2{font-size:23px;letter-spacing:-.04em;margin:5px 0 0}.section-note{color:var(--muted);font-size:12px;max-width:380px;text-align:right;line-height:1.5}
.entries{display:grid;grid-template-columns:repeat(auto-fit,minmax(230px,1fr));gap:12px}.entry-card,.panel{background:var(--panel);border:1px solid var(--line);border-radius:16px}.entry-card{padding:19px;min-height:145px}
.entry-top{display:flex;justify-content:space-between;align-items:center}.entry-card h3{font-size:16px;margin:20px 0 6px;overflow-wrap:anywhere}.entry-card p{color:var(--muted);font-size:12px;margin:0 0 15px}
.state{font-size:9px;font-weight:900;letter-spacing:.12em;border-radius:999px;padding:6px 8px;background:#252a2d;color:var(--muted);white-space:nowrap}.state.pass{color:var(--green);background:#1b2b22}.state.fail{color:var(--amber);background:#30291a}
.chips{display:flex;flex-wrap:wrap;gap:6px}.chip{border:1px solid #3a4144;color:#c5cbc7;border-radius:999px;padding:4px 8px;font-size:10px}.chip.effect{border-color:#4d5430;color:var(--acid);background:#242818}.chip.entry{color:var(--acid);border-color:#59602f;background:#292d1a}
.quiet{color:var(--muted);font-size:12px}.panel{padding:21px}.effect-panel{display:flex;flex-wrap:wrap;align-items:center;justify-content:space-between;gap:18px}.effect-copy{max-width:390px}.effect-copy p{color:var(--muted);font-size:12px;line-height:1.55;margin:8px 0 0}
.module-tools{display:flex;align-items:center;gap:12px;margin:15px 0}.module-tools input{width:100%;max-width:420px;border:1px solid var(--line);border-radius:10px;padding:12px 14px;background:#111315;color:var(--ink);font:inherit;outline:none}.module-tools input:focus{border-color:var(--acid)}.module-count{color:var(--muted);font-size:11px;margin-left:auto;white-space:nowrap}
.module-list{display:grid;gap:8px}.module-card{border:1px solid var(--line);border-radius:13px;background:var(--panel);overflow:hidden}.module-card[open]{border-color:#525a3c}
.module-card summary{list-style:none;display:flex;align-items:center;gap:12px;padding:14px 16px;cursor:pointer}.module-card summary::-webkit-details-marker{display:none}.module-mark{display:grid;place-items:center;flex:0 0 32px;height:32px;border-radius:9px;color:var(--acid);background:#292d1a;font-weight:900}
.module-main{display:grid;gap:5px;min-width:0;flex:1}.module-main strong{overflow-wrap:anywhere;font-size:13px}.module-main small{color:var(--muted);font-size:10px}.chevron{color:var(--muted);transition:transform .15s}.module-card[open] .chevron{transform:rotate(180deg)}
.module-detail{border-top:1px solid var(--line);padding:18px 20px 20px 60px;display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:18px}.detail-block{min-width:0}
.imports,.diagnostics,.issues ul{list-style:none;padding:0;margin:9px 0 0}.imports li{margin:6px 0;overflow-wrap:anywhere}code{color:#d8e18a;font-family:ui-monospace,SFMono-Regular,Consolas,monospace;font-size:11px}.digest{display:block;overflow-wrap:anywhere;margin-top:9px;color:#abb4b0}
.diagnostics{grid-column:1/-1;border-top:1px solid var(--line);padding-top:12px}.diagnostic{color:#c6c9c2;font-size:12px;line-height:1.55;margin:5px 0}.diagnostic.error{color:var(--red)}.diagnostic.warning{color:var(--amber)}
.issues{margin-top:24px}.issues ul li{font-size:12px;color:#e0a09b;margin:8px 0;line-height:1.45}.foot{border-top:1px solid var(--line);margin-top:48px;padding-top:20px;display:flex;flex-wrap:wrap;justify-content:space-between;gap:12px;color:var(--muted);font-size:10px;letter-spacing:.06em}.foot strong{color:var(--ink)}
@media(max-width:760px){.shell{padding:24px 16px 44px}.hero{grid-template-columns:1fr;padding-top:38px}.hero-state{width:100%}.metrics{grid-template-columns:repeat(2,minmax(0,1fr))}.module-detail{padding-left:18px;grid-template-columns:1fr}.section-head{align-items:start;flex-direction:column}.section-note{text-align:left}.top-meta{display:none}}
@media(max-width:420px){.metrics{gap:8px}.metric{padding:14px}.metric strong{font-size:25px}.module-card summary{gap:8px;padding:12px}.chip.entry{display:none}}
"""

_SCRIPT = """
(() => {
  const input = document.getElementById("module-filter");
  const cards = Array.from(document.querySelectorAll(".module-card"));
  const count = document.getElementById("module-count");
  if (!input || !count) return;
  input.addEventListener("input", () => {
    const term = input.value.trim().toLowerCase();
    let visible = 0;
    for (const card of cards) {
      const match = !term || (card.dataset.search || "").includes(term);
      card.hidden = !match;
      if (match) visible += 1;
    }
    count.textContent = visible + " / " + cards.length + " modules";
  });
})();
"""


def _escape(value: Any) -> str:
    return html.escape(str(value), quote=True)


def _format_bytes(value: Any) -> str:
    try:
        amount = max(0, int(value))
    except (TypeError, ValueError):
        amount = 0
    if amount < 1024:
        return f"{amount} B"
    if amount < 1024 * 1024:
        return f"{amount / 1024:.1f} KB"
    return f"{amount / (1024 * 1024):.2f} MB"


def _module_key(source: str, root: Path) -> str:
    path = Path(source).resolve()
    try:
        return path.relative_to(root).as_posix()
    except ValueError:
        stdlib = (Path(__file__).resolve().parent / "stdlib").resolve()
        try:
            return "reaper-stdlib/" + path.relative_to(stdlib).as_posix()
        except ValueError:
            return "unresolved/" + path.name


def _render_effects(effects: Any) -> str:
    if not isinstance(effects, list) or not effects:
        return '<span class="quiet">no inferred effects</span>'
    return "".join(
        f'<span class="chip effect">{_escape(effect)}</span>'
        for effect in sorted({str(item) for item in effects})
    )


def _render_diagnostics(diagnostics: Any) -> str:
    if not isinstance(diagnostics, list):
        return ""
    items: list[str] = []
    for diagnostic in diagnostics:
        if not isinstance(diagnostic, dict):
            continue
        severity = str(diagnostic.get("severity", "warning")).casefold()
        code = diagnostic.get("code") or "diagnostic"
        message = diagnostic.get("message") or "No diagnostic message was supplied."
        line = diagnostic.get("line")
        location = f" · line {_escape(line)}" if line is not None else ""
        kind = "error" if severity == "error" else "warning"
        items.append(
            f'<li class="diagnostic {kind}"><strong>{_escape(code)}</strong>'
            f'{location} — {_escape(message)}</li>'
        )
    return '<ul class="diagnostics">' + "".join(items) + "</ul>" if items else ""


def render_loom_html(report: dict[str, Any]) -> str:
    """Render a self-contained, deterministic HTML atlas from a project report."""
    manifest = Path(str(report.get("manifest", "reaper.project.json")))
    root = manifest.parent.resolve()
    modules = report.get("modules", {})
    if not isinstance(modules, dict):
        modules = {}
    entrypoints = report.get("entrypoints", [])
    if not isinstance(entrypoints, list):
        entrypoints = []

    entrypoint_names = {
        str(item.get("entrypoint"))
        for item in entrypoints
        if isinstance(item, dict) and item.get("entrypoint")
    }
    ok = bool(report.get("ok"))
    project_name = str(report.get("project") or root.name or "Reaper project")
    module_count = int(report.get("module_count", len(modules)) or 0)
    effects = report.get("effect_closure", [])
    effect_count = len(effects) if isinstance(effects, list) else 0
    status = "PASS" if ok else "REVIEW"
    status_label = "All static checks passed" if ok else "Issues need attention"

    entry_cards: list[str] = []
    for item in entrypoints:
        if not isinstance(item, dict):
            continue
        entry = str(item.get("entrypoint", "unknown entrypoint"))
        entry_ok = bool(item.get("ok"))
        entry_state = "pass" if entry_ok else "fail"
        entry_status = "PASS" if entry_ok else "REVIEW"
        entry_effects = _render_effects(item.get("effect_closure", []))
        entry_cards.append(
            '<article class="entry-card"><div class="entry-top">'
            '<span class="eyebrow">ENTRY POINT</span>'
            f'<span class="state {entry_state}">{entry_status}</span></div>'
            f'<h3>{_escape(entry)}</h3>'
            f'<p>{int(item.get("module_count", 0) or 0)} modules in this import closure</p>'
            f'<div class="chips">{entry_effects}</div></article>'
        )
    if not entry_cards:
        entry_cards.append('<p class="quiet">No entrypoint summary is available.</p>')

    module_cards: list[str] = []
    for name, raw_record in sorted(modules.items(), key=lambda pair: str(pair[0]).casefold()):
        record = raw_record if isinstance(raw_record, dict) else {}
        label = str(name)
        imports = record.get("imports", [])
        if not isinstance(imports, list):
            imports = []
        import_names = sorted({_module_key(str(item), root) for item in imports})
        if import_names:
            imports_markup = "".join(
                f'<li><code>{_escape(item)}</code></li>' for item in import_names
            )
        else:
            imports_markup = '<li class="quiet">No imports · standalone module</li>'

        local_effects = record.get("local_effects", [])
        state_ok = bool(record.get("ok"))
        state_class = "pass" if state_ok else "fail"
        state_text = "PASS" if state_ok else "REVIEW"
        entry_badge = '<span class="chip entry">ENTRY</span>' if label in entrypoint_names else ""
        source_hash = str(record.get("source_sha256") or "unavailable")
        size_label = _format_bytes(record.get("size_bytes", 0))
        search_text = " ".join(
            [label, *import_names, *[str(item) for item in local_effects]]
        ).casefold()
        diagnostics = _render_diagnostics(record.get("diagnostics", []))

        module_cards.append(
            f'<details class="module-card" data-search="{_escape(search_text)}">'
            '<summary><span class="module-mark">R</span>'
            '<span class="module-main">'
            f'<strong>{_escape(label)}</strong>'
            f'<small>{size_label} · {len(import_names)} import(s) · '
            f'SHA-256 { _escape(source_hash[:12]) }</small></span>'
            f'<span class="state {state_class}">{state_text}</span>'
            f'{entry_badge}<span class="chevron">⌄</span></summary>'
            '<div class="module-detail">'
            '<div class="detail-block"><span class="eyebrow">IMPORTS</span>'
            f'<ul class="imports">{imports_markup}</ul></div>'
            '<div class="detail-block"><span class="eyebrow">LOCAL EFFECTS</span>'
            f'<div class="chips">{_render_effects(local_effects)}</div></div>'
            '<div class="detail-block"><span class="eyebrow">SOURCE FINGERPRINT</span>'
            f'<code class="digest">{_escape(source_hash)}</code></div>'
            f'{diagnostics}</div></details>'
        )
    if not module_cards:
        module_cards.append('<p class="quiet">No source modules were indexed.</p>')

    errors = report.get("errors", [])
    if not isinstance(errors, list):
        errors = []
    issue_markup = ""
    if errors:
        issue_items = "".join(f'<li>{_escape(item)}</li>' for item in errors)
        issue_markup = (
            '<section class="panel issues"><div class="section-head">'
            '<div><span class="eyebrow">CHECK RESULTS</span><h2>Attention points</h2></div>'
            f'<span class="state fail">{len(errors)} item(s)</span></div><ul>'
            f'{issue_items}</ul></section>'
        )

    effect_markup = _render_effects(effects)
    return f"""<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="color-scheme" content="dark">
<meta http-equiv="Content-Security-Policy" content="default-src 'none'; style-src 'unsafe-inline'; script-src 'unsafe-inline'; base-uri 'none'; form-action 'none'">
<meta name="description" content="Offline Reaper Loom workspace atlas.">
<title>{_escape(project_name)} · Reaper Loom</title>
<style>{_STYLE}</style>
</head>
<body>
<main class="shell">
  <div class="topline">
    <div class="brand"><span class="brand-mark">R</span><span>Reaper Loom</span></div>
    <div class="top-meta">Workspace atlas / v1 · generated offline</div>
  </div>
  <header class="hero">
    <div>
      <span class="eyebrow">One project · one visible system</span>
      <h1>{_escape(project_name)}</h1>
      <p class="subtitle">A single map of the Reaper source workspace: entry points, imported modules, local effects and content fingerprints. This atlas is a static analysis artifact — it does not execute project code.</p>
    </div>
    <div class="hero-state {"pass" if ok else "fail"}">
      <span class="eyebrow">Project integrity</span>
      <strong>{status}</strong>
      <span class="quiet">{_escape(status_label)}</span>
    </div>
  </header>
  <section class="metrics" aria-label="Project metrics">
    <article class="metric"><span class="eyebrow">Entry points</span><strong>{len(entrypoints)}</strong><small>declared in the manifest</small></article>
    <article class="metric"><span class="eyebrow">Modules</span><strong>{module_count}</strong><small>transitive source closure</small></article>
    <article class="metric"><span class="eyebrow">Source footprint</span><strong>{_escape(_format_bytes(report.get("total_source_bytes", 0)))}</strong><small>bounded source bytes</small></article>
    <article class="metric"><span class="eyebrow">Effect surface</span><strong>{effect_count}</strong><small>distinct inferred effects</small></article>
  </section>

  <div class="section-head"><div><span class="eyebrow">01 / composition</span><h2>Entry points</h2></div><p class="section-note">Every declared start point is checked with its transitive import closure.</p></div>
  <section class="entries">{"".join(entry_cards)}</section>

  <div class="section-head"><div><span class="eyebrow">02 / capability map</span><h2>Effect surface</h2></div><p class="section-note">Inferred static effects are visible here; policy-denied effects are reported below.</p></div>
  <section class="panel effect-panel">
    <div class="effect-copy"><span class="eyebrow">Project-wide closure</span><p>Combined effects reachable from the declared entry points. An empty set means no effect was inferred by this analysis.</p></div>
    <div class="chips">{effect_markup}</div>
  </section>

  <div class="section-head"><div><span class="eyebrow">03 / source graph</span><h2>Module atlas</h2></div><p class="section-note">Expand any module to inspect its imports, effects and exact source fingerprint.</p></div>
  <div class="module-tools"><input id="module-filter" type="search" placeholder="Filter modules, imports or effects…" aria-label="Filter modules"><span class="module-count" id="module-count">{len(modules)} modules</span></div>
  <section class="module-list" id="module-list">{"".join(module_cards)}</section>

  {issue_markup}

  <footer class="foot">
    <span><strong>REAPER LOOM / V1</strong> · READ-ONLY SOURCE ATLAS</span>
    <span>Graph SHA-256 · <code>{_escape(str(report.get("graph_sha256") or "unavailable"))}</code></span>
    <span>No network · No code execution · Local artifact</span>
  </footer>
</main>
<script>{_SCRIPT}</script>
</body>
</html>
"""


def create_loom_artifact(
    manifest_path: str | Path,
    output_path: str | Path | None = None,
) -> dict[str, Any]:
    """Check a project and atomically write its offline HTML atlas."""
    report = check_project(manifest_path)
    root = Path(report["manifest"]).parent.resolve()
    destination = (
        Path(output_path).expanduser()
        if output_path is not None
        else root / "reaper.loom.html"
    )
    if destination.suffix.casefold() not in {".html", ".htm"}:
        raise ProjectCheckError("Loom output path must use the .html or .htm extension")

    destination = destination.resolve()
    if destination.suffix.casefold() not in {".html", ".htm"}:
        raise ProjectCheckError("resolved Loom output must still be an HTML file")
    protected_paths = {Path(report["manifest"]).resolve()}
    for entry in report.get("entrypoints", []):
        if isinstance(entry, dict) and entry.get("entrypoint"):
            protected_paths.add((root / Path(str(entry["entrypoint"]))).resolve())
    for module_name in report.get("modules", {}):
        name = str(module_name)
        if not name.startswith("reaper-stdlib/"):
            protected_paths.add((root / Path(name)).resolve())
    if destination in protected_paths:
        raise ProjectCheckError("Loom output must not overwrite the manifest or a project source file")
    if destination.exists() and not destination.is_file():
        raise ProjectCheckError("Loom output path must name a regular file")

    destination.parent.mkdir(parents=True, exist_ok=True)
    document = render_loom_html(report)
    temporary_name: str | None = None
    try:
        with tempfile.NamedTemporaryFile(
            mode="w",
            encoding="utf-8",
            newline="\n",
            dir=destination.parent,
            prefix=f".{destination.name}.",
            suffix=".tmp",
            delete=False,
        ) as temporary:
            temporary_name = temporary.name
            temporary.write(document)
            temporary.flush()
            os.fsync(temporary.fileno())
        os.replace(temporary_name, destination)
        temporary_name = None
    finally:
        if temporary_name is not None:
            try:
                os.unlink(temporary_name)
            except FileNotFoundError:
                pass

    return {
        "schema": "reaper.loom-artifact/v1",
        "ok": bool(report.get("ok")),
        "project": report.get("project"),
        "artifact": str(destination),
        "entrypoint_count": len(report.get("entrypoints", [])),
        "module_count": int(report.get("module_count", 0) or 0),
        "total_source_bytes": int(report.get("total_source_bytes", 0) or 0),
        "graph_sha256": report.get("graph_sha256"),
        "errors": list(report.get("errors", [])),
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="reaper loom",
        description="Build an offline, read-only atlas for a multi-file Reaper project.",
    )
    parser.add_argument("manifest", type=Path, help="path to reaper.project.json")
    parser.add_argument("-o", "--output", type=Path, help="HTML output path (default: <project>/reaper.loom.html)")
    parser.add_argument("--json", action="store_true", help="emit a machine-readable build summary")
    args = parser.parse_args(argv)

    try:
        result = create_loom_artifact(args.manifest, args.output)
    except (ProjectCheckError, OSError, UnicodeError, ValueError) as error:
        result = {
            "schema": "reaper.loom-artifact/v1",
            "ok": False,
            "project": args.manifest.parent.name,
            "errors": [f"{type(error).__name__}: {error}"],
        }

    if args.json:
        print(json.dumps(result, ensure_ascii=False, sort_keys=True))
    else:
        if result.get("artifact"):
            print(f"Reaper Loom · {result.get('project', args.manifest.parent.name)}")
            print(f"Artifact: {result['artifact']}")
            print(
                f"Composition: {result.get('entrypoint_count', 0)} entry point(s), "
                f"{result.get('module_count', 0)} module(s), "
                f"{_format_bytes(result.get('total_source_bytes', 0))}"
            )
            print(f"REAPER_LOOM_V1:{'PASS' if result['ok'] else 'REVIEW'}")
        for error in result.get("errors", []):
            print(f"ERROR: {error}", file=sys.stderr)
    return 0 if result.get("ok") else 1


if __name__ == "__main__":
    raise SystemExit(main())
