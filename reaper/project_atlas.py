"""Offline HTML projection for a statically checked Reaper project."""

from __future__ import annotations

import html
import json
import os
from pathlib import Path
from typing import Any

ATLAS_SCHEMA = "reaper.project-atlas.v1"


def _module_rows(report: dict[str, Any]) -> list[dict[str, Any]]:
    rows = report.get("modules", [])
    if not isinstance(rows, list):
        raise ValueError("project report modules field must be an array")
    result: list[dict[str, Any]] = []
    seen: set[str] = set()
    for row in rows:
        if not isinstance(row, dict):
            raise ValueError("project report contains a malformed module row")
        path = row.get("path")
        imports = row.get("imports", [])
        effects = row.get("local_effects", [])
        size_bytes = row.get("size_bytes", 0)
        if not isinstance(path, str) or not path or path in seen:
            raise ValueError("project report contains an invalid or duplicate module path")
        if not isinstance(imports, list) or any(not isinstance(x, str) for x in imports):
            raise ValueError(f"module {path!r} has an invalid imports list")
        if not isinstance(effects, list) or any(not isinstance(x, str) for x in effects):
            raise ValueError(f"module {path!r} has an invalid effects list")
        if type(size_bytes) is not int or size_bytes < 0:
            raise ValueError(f"module {path!r} has an invalid size")
        seen.add(path)
        result.append({
            "path": path,
            "imports": sorted(set(imports)),
            "local_effects": sorted(set(effects)),
            "size_bytes": size_bytes,
            "source_sha256": row.get("source_sha256"),
            "ok": row.get("ok") is True,
            "entrypoint": row.get("entrypoint") is True,
        })
    known = {row["path"] for row in result}
    for row in result:
        missing = sorted(set(row["imports"]) - known)
        if missing:
            raise ValueError(
                f"module {row['path']!r} references missing graph node(s): {', '.join(missing)}"
            )
    return sorted(result, key=lambda row: row["path"])


def build_atlas_model(report: dict[str, Any]) -> dict[str, Any]:
    """Normalize a project-check report into the stable Atlas view model."""
    if report.get("schema") != "reaper.project-check-report/v1":
        raise ValueError("unsupported project-check report schema")
    errors = report.get("errors", [])
    entries = report.get("entrypoints", [])
    effects = report.get("effect_closure", [])
    denied = report.get("denied_effects", [])
    if not isinstance(errors, list) or any(not isinstance(x, str) for x in errors):
        raise ValueError("project report contains an invalid errors list")
    if not isinstance(entries, list):
        raise ValueError("project report entrypoints field must be an array")
    if not isinstance(effects, list) or any(not isinstance(x, str) for x in effects):
        raise ValueError("project report contains an invalid effect closure")
    if not isinstance(denied, list) or any(not isinstance(x, str) for x in denied):
        raise ValueError("project report contains an invalid denied-effects list")
    modules = _module_rows(report)
    ok = report.get("ok") is True and not errors
    return {
        "schema": ATLAS_SCHEMA,
        "project": str(report.get("project", "Reaper Project")),
        "state": "READY" if ok else "ATTENTION",
        "ok": ok,
        "entrypoints": entries,
        "modules": modules,
        "module_count": len(modules),
        "entrypoint_count": len(entries),
        "total_source_bytes": report.get("total_source_bytes", 0),
        "effect_closure": sorted(set(effects)),
        "denied_effects": sorted(set(denied)),
        "graph_sha256": report.get("graph_sha256"),
        "errors": errors,
    }


def render_atlas_html(model: dict[str, Any]) -> str:
    """Render a self-contained dashboard with no remote assets or requests."""
    title = html.escape(str(model.get("project", "Reaper Project")), quote=True)
    payload = json.dumps(model, ensure_ascii=False, sort_keys=True, separators=(",", ":"))
    payload = payload.replace("&", "\\u0026").replace("<", "\\u003c").replace(">", "\\u003e")
    modules = model.get("modules", [])
    cards = []
    for index, row in enumerate(modules):
        search_text = " ".join([row["path"], *row["imports"], *row["local_effects"]]).lower()
        cards.append(
            '<button type="button" class="module" data-index="' + str(index) +
            '" data-search="' + html.escape(search_text, quote=True) +
            '" data-state="' + ("clean" if row["ok"] else "issues") +
            '" data-entrypoint="' + ("yes" if row["entrypoint"] else "no") + '">' +
            '<span><strong>' + html.escape(row["path"]) + '</strong>' +
            '<small>' + str(len(row["imports"])) + ' imports · ' +
            format(row["size_bytes"], ",") + ' bytes · ' +
            ("entrypoint" if row["entrypoint"] else "dependency") + '</small></span>' +
            '<em class="' + ("clean" if row["ok"] else "issues") + '">' +
            ("CLEAN" if row["ok"] else "ISSUES") + '</em></button>'
        )
    if not cards:
        cards.append('<p class="empty">No module records were returned.</p>')
    effects = "".join('<span class="chip">' + html.escape(x) + '</span>' for x in model["effect_closure"])
    if not effects:
        effects = '<p class="empty">No effects observed in the checked import closure.</p>'
    errors = "".join('<p class="error">' + html.escape(x) + '</p>' for x in model["errors"])
    if not errors:
        errors = '<p class="empty">No project-check errors.</p>'
    state = model["state"]
    fingerprint = html.escape(str(model.get("graph_sha256") or "unavailable")[:16])
    return f"""<!doctype html>
<html lang="en"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="color-scheme" content="dark">
<meta name="description" content="Offline dependency atlas for a checked Reaper project">
<title>Reaper Atlas · {title}</title>
<style>
:root{{--bg:#090a0c;--panel:#14161a;--panel2:#1b1e23;--line:#2b3038;--ink:#f2f1eb;--muted:#9da2ab;--yellow:#f2d34f;--green:#c7e68b;--red:#ff8888}}
*{{box-sizing:border-box}}body{{margin:0;background:radial-gradient(ellipse at 10% 0%,#24242a 0,transparent 35%),var(--bg);color:var(--ink);font:14px/1.5 Inter,system-ui,-apple-system,"Segoe UI",sans-serif}}
.shell{{max-width:1380px;margin:auto;padding:28px clamp(16px,3vw,42px) 52px}}
header{{display:flex;justify-content:space-between;align-items:center;padding-bottom:22px;border-bottom:1px solid var(--line);gap:16px}}
.brand{{display:flex;align-items:center;gap:11px;font-size:11px;font-weight:850;letter-spacing:.17em;text-transform:uppercase}}
.mark{{display:grid;place-items:center;width:35px;height:35px;border-radius:10px;background:var(--yellow);color:#151515;font-weight:950;font-size:16px}}
.muted,.eyebrow{{color:var(--muted);font-size:10px;font-weight:800;letter-spacing:.14em;text-transform:uppercase}}
.hero{{display:flex;justify-content:space-between;align-items:flex-end;gap:24px;padding:42px 0 30px}}
h1{{margin:8px 0;font-size:clamp(40px,6vw,70px);line-height:.96;letter-spacing:-.065em}}
h2{{margin:0;font-size:20px;letter-spacing:-.035em}}
.subtitle{{max-width:680px;margin:0;color:var(--muted);font-size:15px}}
.status{{display:inline-flex;align-items:center;gap:8px;border:1px solid var(--line);border-radius:999px;padding:8px 12px;color:var(--green);font-size:10px;font-weight:850;letter-spacing:.12em}}
.status.bad{{color:var(--yellow)}}.dot{{width:7px;height:7px;border-radius:50%;background:currentColor;box-shadow:0 0 12px currentColor}}
button,input,select{{font:inherit}}button{{cursor:pointer}}button:focus-visible,input:focus-visible,select:focus-visible{{outline:2px solid var(--yellow);outline-offset:3px}}
.actions{{display:flex;align-items:center;gap:9px;flex-wrap:wrap}}
.action{{border:1px solid var(--line);border-radius:10px;padding:10px 13px;background:var(--panel2);color:var(--ink);font-size:11px;font-weight:800}}
.action.primary{{background:var(--yellow);border-color:var(--yellow);color:#151515}}
.metrics{{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:12px;margin-bottom:32px}}
.metric{{min-height:110px;padding:17px;border:1px solid var(--line);border-radius:17px;background:linear-gradient(145deg,#1a1c21,var(--panel))}}
.metric strong{{display:block;font-size:30px;letter-spacing:-.05em;line-height:1.1}}
.metric span{{display:block;margin-top:10px;color:var(--muted);font-size:10px;font-weight:800;letter-spacing:.13em;text-transform:uppercase}}
.section-head{{display:flex;justify-content:space-between;align-items:flex-end;gap:15px;margin:28px 0 13px}}
.workspace{{display:grid;grid-template-columns:minmax(0,1.25fr) minmax(290px,.75fr);gap:14px;align-items:start}}
.panel{{min-width:0;overflow:hidden;border:1px solid var(--line);border-radius:17px;background:var(--panel)}}
.panel-head{{display:flex;justify-content:space-between;align-items:center;gap:12px;padding:15px 17px;border-bottom:1px solid var(--line)}}
.controls{{display:flex;gap:8px;flex-wrap:wrap}}input,select{{min-width:0;width:min(245px,46vw);padding:9px 10px;border:1px solid var(--line);border-radius:9px;background:#0c0e11;color:var(--ink);font-size:11px}}select{{width:auto}}
.modules{{display:grid;gap:8px;max-height:680px;overflow:auto;padding:12px}}
.module{{display:flex;justify-content:space-between;align-items:flex-start;gap:12px;width:100%;padding:13px;border:1px solid transparent;border-radius:11px;background:#1a1d22;color:var(--ink);text-align:left}}
.module:hover,.module[aria-pressed="true"]{{border-color:#655b30;background:#202226}}
.module strong{{display:block;overflow-wrap:anywhere;font-size:12px}}.module small{{display:block;margin-top:6px;color:var(--muted);font-size:10px}}
.module em,.pill{{flex:none;padding:4px 7px;border-radius:999px;background:#293120;color:var(--green);font-size:9px;font-style:normal;font-weight:900;letter-spacing:.08em}}
.module em.issues,.pill.issues{{background:#352f1e;color:var(--yellow)}}
.detail{{padding:18px}}.detail-path{{margin:8px 0 16px;overflow-wrap:anywhere;font:700 14px/1.5 ui-monospace,Consolas,monospace}}
.label{{margin:17px 0 7px;color:var(--muted);font-size:10px;font-weight:850;letter-spacing:.13em;text-transform:uppercase}}
.chips{{display:flex;flex-wrap:wrap;gap:6px}}.chip{{padding:5px 8px;border:1px solid var(--line);border-radius:8px;background:#1b1e23;color:#e2e0d8;font:10px ui-monospace,Consolas,monospace;overflow-wrap:anywhere}}
.hash{{color:var(--muted);overflow-wrap:anywhere;font:10px/1.5 ui-monospace,Consolas,monospace}}
.empty{{padding:20px;color:var(--muted);text-align:center;font-size:12px}}.error{{margin:7px 0;padding:10px 12px;border-left:3px solid var(--red);border-radius:8px;background:#1e1b1d;font-size:11px;overflow-wrap:anywhere}}
.footer{{display:flex;justify-content:space-between;flex-wrap:wrap;gap:12px;margin-top:24px;padding-top:16px;border-top:1px solid var(--line);color:var(--muted);font-size:10px}}
@media(max-width:880px){{.workspace{{grid-template-columns:1fr}}}}@media(max-width:620px){{.hero{{display:block}}.actions{{margin-top:18px}}.metrics{{grid-template-columns:repeat(2,minmax(0,1fr))}}header .muted{{display:none}}.section-head{{align-items:flex-start;flex-direction:column}}}}
@media(prefers-reduced-motion:reduce){{*{{scroll-behavior:auto!important;transition:none!important;animation:none!important}}}}
</style></head><body><main class="shell">
<header><div class="brand"><span class="mark">R/</span><span>Reaper · Project Atlas</span></div><span class="muted">Offline project intelligence / v1</span></header>
<section class="hero"><div><div class="eyebrow">One project · one dependency map · one source of truth</div><h1>Project Atlas</h1><p class="subtitle">A readable view of the checked .rpr module closure: entrypoints, imports, effects, diagnostics and source provenance in one place.</p></div>
<div class="actions"><span class="status {'bad' if state != 'READY' else ''}"><span class="dot"></span>{state}</span><button class="action primary" id="copy-report">Copy report JSON</button></div></section>
<section class="metrics" aria-label="Project metrics">
<div class="metric"><strong>{model['module_count']}</strong><span>Modules in closure</span></div>
<div class="metric"><strong>{model['entrypoint_count']}</strong><span>Entrypoints</span></div>
<div class="metric"><strong>{model['total_source_bytes']:,}</strong><span>Source bytes</span></div>
<div class="metric"><strong>{len(model['effect_closure'])}</strong><span>Observed effects</span></div>
</section>
<div class="section-head"><div><div class="eyebrow">01 / Composition</div><h2>{title}</h2></div><span class="muted">Graph fingerprint · {fingerprint}</span></div>
<section class="workspace"><div class="panel"><div class="panel-head"><div><div class="eyebrow">Module graph</div><strong>Import closure</strong></div>
<div class="controls"><input type="search" id="module-search" placeholder="Find module or effect…" aria-label="Find module or effect"><select id="module-filter" aria-label="Filter modules"><option value="all">All modules</option><option value="clean">Clean</option><option value="issues">With issues</option><option value="entrypoint">Entrypoints</option></select></div></div>
<div class="modules" id="module-list">{''.join(cards)}</div></div>
<aside class="panel" aria-live="polite"><div class="panel-head"><div><div class="eyebrow">Selected module</div><strong id="detail-status">Module detail</strong></div></div><div class="detail" id="module-detail"><p class="empty">Select a module to inspect imports, effects and its source fingerprint.</p></div></aside></section>
<div class="section-head"><div><div class="eyebrow">02 / Runtime boundary</div><h2>Effects & diagnostics</h2></div><span class="muted">Static analysis only · source is not executed</span></div>
<section class="workspace"><div class="panel"><div class="panel-head"><strong>Observed effect closure</strong></div><div class="detail"><div class="chips">{effects}</div></div></div>
<div class="panel"><div class="panel-head"><strong>Diagnostics</strong><span class="pill {'issues' if model['errors'] else ''}">{len(model['errors'])} issues</span></div><div class="detail">{errors}</div></div></section>
<footer class="footer"><span>REAPER PROJECT ATLAS · {ATLAS_SCHEMA}</span><span>Generated from a static project-check report · no network requests</span></footer>
</main>
<script id="atlas-data" type="application/json">{payload}</script>
<script>
(() => {{
 const data = JSON.parse(document.getElementById('atlas-data').textContent);
 const list = document.getElementById('module-list');
 const detail = document.getElementById('module-detail');
 const search = document.getElementById('module-search');
 const filter = document.getElementById('module-filter');
 const make = (tag, cls, value) => {{ const node=document.createElement(tag); if(cls) node.className=cls; if(value!==undefined) node.textContent=String(value); return node; }};
 function selected(module) {{
   detail.replaceChildren();
   document.getElementById('detail-status').textContent = module.ok ? 'CLEAN' : 'ISSUES';
   detail.append(make('div','eyebrow',module.entrypoint ? 'Project entrypoint' : 'Imported module'));
   detail.append(make('div','detail-path',module.path));
   for (const [label,values,empty] of [['Imports',module.imports,'No imports · leaf module'],['Local effects',module.local_effects,'No local effects reported']]) {{
     detail.append(make('div','label',label));
     const chips=make('div','chips');
     if(!values.length) chips.append(make('span','muted',empty));
     for(const value of values) chips.append(make('span','chip',value));
     detail.append(chips);
   }}
   detail.append(make('div','label','Source fingerprint'));
   detail.append(make('div','hash',module.source_sha256 || 'unavailable'));
   detail.append(make('div','label','Source size'));
   detail.append(make('div','hash',module.size_bytes.toLocaleString()+' bytes'));
 }}
 function refresh() {{
   const query=search.value.trim().toLowerCase(), mode=filter.value;
   for(const button of list.querySelectorAll('.module')) {{
     const text=button.dataset.search || '';
     const state=button.dataset.state, entry=button.dataset.entrypoint;
     const modeOk=mode==='all' || (mode==='clean'&&state==='clean') || (mode==='issues'&&state==='issues') || (mode==='entrypoint'&&entry==='yes');
     button.hidden=!modeOk || !text.includes(query);
   }}
 }}
 for(const button of list.querySelectorAll('.module')) {{
   button.addEventListener('click',() => {{
     for(const sibling of list.querySelectorAll('.module')) sibling.setAttribute('aria-pressed','false');
     button.setAttribute('aria-pressed','true');
     selected(data.modules[Number(button.dataset.index)]);
   }});
 }}
 search.addEventListener('input',refresh); filter.addEventListener('change',refresh);
 document.getElementById('copy-report').addEventListener('click',async () => {{
   const button=document.getElementById('copy-report');
   try {{ await navigator.clipboard.writeText(JSON.stringify(data,null,2)); button.textContent='Copied'; }}
   catch (_) {{ button.textContent='Clipboard unavailable'; }}
 }});
 if(data.modules.length) {{ const first=list.querySelector('.module'); if(first) {{ first.setAttribute('aria-pressed','true'); selected(data.modules[0]); }} }}
}})();
</script></body></html>
"""


def write_project_atlas(report: dict[str, Any], output_dir: str | Path) -> dict[str, str]:
    """Write the normalized report and offline dashboard."""
    model = build_atlas_model(report)
    destination = Path(output_dir).expanduser().resolve()
    destination.mkdir(parents=True, exist_ok=True)
    outputs = {"html": destination / "index.html", "json": destination / "report.json"}
    contents = {
        outputs["html"]: render_atlas_html(model),
        outputs["json"]: json.dumps(model, ensure_ascii=False, sort_keys=True, indent=2) + "\n",
    }
    for path, content in contents.items():
        temporary = path.with_name(path.name + ".tmp")
        try:
            temporary.write_text(content, encoding="utf-8", newline="\n")
            os.replace(temporary, path)
        finally:
            if temporary.exists():
                temporary.unlink()
    return {name: str(path) for name, path in outputs.items()}
