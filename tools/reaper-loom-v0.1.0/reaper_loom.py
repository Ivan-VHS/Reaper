#!/usr/bin/env python3
"""Reaper Loom: a dependency atlas and workspace integrity tool for Reaper projects.

The tool is intentionally read-only with respect to source and .rpr files. It writes
only its own index and generated dashboard files.
"""
from __future__ import annotations

import argparse
import fnmatch
import hashlib
import html
import json
import os
import re
import sys
import time
from collections import defaultdict
from pathlib import Path
from typing import Any, Iterable

VERSION = "0.1.0"
CONFIG_NAME = "reaper-loom.json"
DEFAULT_CONFIG: dict[str, Any] = {
    "schema_version": 1,
    "workspace_name": "Reaper Workspace",
    "roots": ["src", "modules", "projects", "assets"],
    "source_globs": ["**/*.reaper", "**/*.rpl", "**/*.rp"],
    "project_globs": ["**/*.rpr"],
    "asset_globs": [
        "**/*.wav", "**/*.flac", "**/*.ogg", "**/*.mp3", "**/*.aif", "**/*.aiff",
        "**/*.dll", "**/*.so", "**/*.dylib", "**/*.a", "**/*.lib", "**/*.json",
        "**/*.toml", "**/*.yaml", "**/*.yml", "**/*.bin", "**/*.dat"
    ],
    "exclude_dirs": [".git", ".loom", "build", "dist", "node_modules", "__pycache__"],
    "max_file_bytes": 2000000
}

# Import forms deliberately cover common language spellings without claiming to
# define the complete Reaper grammar. They can be extended once the real grammar
# is available.
IMPORT_PATTERNS = [
    re.compile(r"^\\s*(?:import|use|include|require)\\s+(?:[\\\"']([^\\\"']+)[\\\"']|([A-Za-z_][\\w.:/\\\\-]*))", re.M),
    re.compile(r"^\\s*from\\s+[\\\"']?([A-Za-z_][\\w.:/\\\\-]*)[\\\"']?\\s+import\\b", re.M),
    re.compile(r"^\\s*#\\s*include\\s+[\\\"']([^\\\"']+)[\\\"']", re.M),
]
PROJECT_REF_RE = re.compile(
    r"^\\s*(?:FILE|SOURCE|IMPORT|INCLUDE|MODULE|RESOURCE|ASSET)\\s+"
    r"(?:\\\"([^\\\"]+)\\\"|'([^']+)'|([^\\s#]+))", re.I | re.M
)


def rel_posix(path: Path, root: Path) -> str:
    return path.relative_to(root).as_posix()


def read_text_safely(path: Path, max_bytes: int) -> tuple[str | None, str | None]:
    try:
        size = path.stat().st_size
        if size > max_bytes:
            return None, f"File exceeds scan limit ({size} bytes > {max_bytes})"
        raw = path.read_bytes()
        if b"\\x00" in raw[:8192]:
            return None, "Binary file; text parsing skipped"
        try:
            return raw.decode("utf-8-sig"), None
        except UnicodeDecodeError:
            return raw.decode("utf-8", errors="replace"), "Invalid UTF-8; replacement characters used"
    except OSError as exc:
        return None, f"Cannot read file: {exc}"


def load_config(root: Path) -> dict[str, Any]:
    config_path = root / CONFIG_NAME
    if not config_path.exists():
        return dict(DEFAULT_CONFIG)
    try:
        loaded = json.loads(config_path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise ValueError(f"Invalid {CONFIG_NAME}: {exc}") from exc
    if not isinstance(loaded, dict):
        raise ValueError(f"{CONFIG_NAME} must contain a JSON object")
    config = dict(DEFAULT_CONFIG)
    config.update(loaded)
    for key in ("roots", "source_globs", "project_globs", "asset_globs", "exclude_dirs"):
        if not isinstance(config.get(key), list) or not all(isinstance(x, str) for x in config[key]):
            raise ValueError(f"{CONFIG_NAME}: '{key}' must be an array of strings")
    if not isinstance(config.get("max_file_bytes"), int) or config["max_file_bytes"] < 1:
        raise ValueError(f"{CONFIG_NAME}: 'max_file_bytes' must be a positive integer")
    return config


def matches_any(rel: str, patterns: Iterable[str]) -> bool:
    return any(fnmatch.fnmatch(rel, pattern) or fnmatch.fnmatch(Path(rel).name, pattern) for pattern in patterns)


def classify(rel: str, config: dict[str, Any]) -> str | None:
    # Projects win if a user intentionally configures overlapping patterns.
    if matches_any(rel, config["project_globs"]):
        return "project"
    if matches_any(rel, config["source_globs"]):
        return "source"
    if matches_any(rel, config["asset_globs"]):
        return "asset"
    return None


def strip_comments(text: str) -> str:
    """Mask common comments while preserving offsets and line breaks."""
    # Keep quoted strings intact; support //, /* */, and line-leading # comments.
    out = list(text)
    i = 0
    quote: str | None = None
    escaped = False
    while i < len(text):
        ch = text[i]
        nxt = text[i + 1] if i + 1 < len(text) else ""
        if quote:
            if escaped:
                escaped = False
            elif ch == "\\\\":
                escaped = True
            elif ch == quote:
                quote = None
            i += 1
            continue
        if ch in ("'", '"'):
            quote = ch
            i += 1
            continue
        if ch == "/" and nxt == "/":
            j = i
            while j < len(text) and text[j] != "\\n":
                out[j] = " "
                j += 1
            i = j
            continue
        if ch == "/" and nxt == "*":
            j = i
            while j < len(text):
                if text[j] == "\\n":
                    j += 1
                    continue
                out[j] = " "
                if text[j:j + 2] == "*/":
                    out[j + 1] = " "
                    j += 2
                    break
                j += 1
            i = j
            continue
        if ch == "#" and (i == 0 or text[text.rfind("\\n", 0, i) + 1:i].strip() == ""):
            line_end = text.find("\\n", i)
            if line_end < 0:
                line_end = len(text)
            directive = text[i:line_end]
            if not re.match(r"#\\s*include\\b", directive):
                for j in range(i, line_end):
                    out[j] = " "
                i = line_end
                continue
        i += 1
    return "".join(out)


def normalize_module_name(name: str) -> str:
    cleaned = name.strip().replace("\\\\", "/")
    if cleaned.endswith((".reaper", ".rpl", ".rp")):
        return cleaned
    return cleaned.replace(".", "/")


def resolve_reference(source_rel: str, raw_ref: str, root: Path, source_files: set[str]) -> str | None:
    ref = raw_ref.strip().replace("\\\\", "/")
    if not ref or ref.startswith(("http://", "https://", "$", "${")):
        return None
    candidates: list[Path] = []
    ref_path = Path(ref)
    source_parent = Path(source_rel).parent
    candidates.append(source_parent / ref_path)
    candidates.append(ref_path)
    module_path = normalize_module_name(ref)
    candidates.append(Path(module_path))
    for base in list(candidates):
        if not base.suffix:
            candidates.extend(base.with_suffix(ext) for ext in (".reaper", ".rpl", ".rp"))
    for candidate in candidates:
        normalized = candidate.as_posix().lstrip("./")
        if normalized in source_files:
            return normalized
    # Last-chance basename match for import aliases.
    wanted = Path(module_path).name
    matches = sorted(p for p in source_files if Path(p).stem == wanted or Path(p).name == wanted)
    return matches[0] if len(matches) == 1 else None


def resolve_project_reference(project_rel: str, raw_ref: str, root: Path, known_files: set[str]) -> str | None:
    ref = raw_ref.strip().replace("\\\\", "/")
    if not ref or ref.startswith(("http://", "https://")):
        return None
    candidate = (Path(project_rel).parent / ref).as_posix()
    candidate = os.path.normpath(candidate).replace("\\\\", "/")
    if candidate in known_files:
        return candidate
    candidate = os.path.normpath(ref).replace("\\\\", "/")
    if candidate in known_files:
        return candidate
    # Common project formats store media paths relative to project root.
    suffix_matches = sorted(p for p in known_files if Path(p).name == Path(ref).name)
    return suffix_matches[0] if len(suffix_matches) == 1 else None


def scan_workspace(root: Path) -> dict[str, Any]:
    root = root.resolve()
    if not root.is_dir():
        raise ValueError(f"Workspace directory does not exist: {root}")
    config = load_config(root)
    excluded = set(config["exclude_dirs"])
    all_files: list[Path] = []
    for base, dirs, files in os.walk(root):
        dirs[:] = sorted(d for d in dirs if d not in excluded and not d.startswith("."))
        for filename in sorted(files):
            path = Path(base) / filename
            try:
                if path.is_symlink() or not path.is_file():
                    continue
                all_files.append(path)
            except OSError:
                continue

    classified: dict[str, str] = {}
    ignored_count = 0
    for path in all_files:
        rel = rel_posix(path, root)
        kind = classify(rel, config)
        if kind:
            classified[rel] = kind
        else:
            ignored_count += 1

    source_files = {p for p, kind in classified.items() if kind == "source"}
    known_files = set(classified)
    nodes: list[dict[str, Any]] = []
    edges: list[dict[str, str]] = []
    diagnostics: list[dict[str, Any]] = []
    ext_counts: dict[str, int] = defaultdict(int)
    total_bytes = 0

    for rel, kind in sorted(classified.items()):
        path = root / rel
        try:
            stat = path.stat()
            size = stat.st_size
            mtime = int(stat.st_mtime)
            digest = hashlib.sha256(path.read_bytes()).hexdigest()[:16] if size <= config["max_file_bytes"] else None
        except OSError as exc:
            size, mtime, digest = 0, 0, None
            diagnostics.append({"code": "LOOM-E002", "severity": "error", "file": rel, "message": f"Cannot stat/read file: {exc}"})
        total_bytes += size
        ext_counts[path.suffix.lower() or "(no extension)"] += 1
        nodes.append({"id": rel, "name": path.name, "path": rel, "kind": kind, "size": size, "mtime": mtime, "hash": digest})

    for rel, kind in sorted(classified.items()):
        if kind not in ("source", "project"):
            continue
        text, warning = read_text_safely(root / rel, config["max_file_bytes"])
        if warning:
            diagnostics.append({"code": "LOOM-W003" if text is not None else "LOOM-I001", "severity": "warning" if text is not None else "info", "file": rel, "message": warning})
        if text is None:
            continue
        if kind == "source":
            masked = strip_comments(text)
            refs: list[str] = []
            for pattern in IMPORT_PATTERNS:
                for match in pattern.finditer(masked):
                    refs.append(next((group for group in match.groups() if group), ""))
            # Stable de-duplication preserves source order.
            seen: set[str] = set()
            for raw_ref in refs:
                if not raw_ref or raw_ref in seen:
                    continue
                seen.add(raw_ref)
                target = resolve_reference(rel, raw_ref, root, source_files)
                if target:
                    edges.append({"from": rel, "to": target, "kind": "imports", "label": raw_ref})
                else:
                    diagnostics.append({"code": "LOOM-W001", "severity": "warning", "file": rel, "message": f"Unresolved import: {raw_ref}"})
        else:
            for match in PROJECT_REF_RE.finditer(text):
                raw_ref = next((group for group in match.groups() if group), "")
                if not raw_ref:
                    continue
                # Avoid treating format-specific source-type tokens such as WAVE as paths.
                if raw_ref.upper() in {"WAVE", "MIDI", "VIDEO", "VST", "AU", "JS"}:
                    continue
                target = resolve_project_reference(rel, raw_ref, root, known_files)
                if target:
                    edges.append({"from": rel, "to": target, "kind": "references", "label": raw_ref})
                elif Path(raw_ref).suffix:
                    diagnostics.append({"code": "LOOM-W002", "severity": "warning", "file": rel, "message": f"Project reference not found: {raw_ref}"})

    incoming: dict[str, int] = defaultdict(int)
    outgoing: dict[str, int] = defaultdict(int)
    for edge in edges:
        outgoing[edge["from"]] += 1
        incoming[edge["to"]] += 1
    for node in nodes:
        node["incoming"] = incoming[node["id"]]
        node["outgoing"] = outgoing[node["id"]]

    counts = {kind: sum(1 for node in nodes if node["kind"] == kind) for kind in ("source", "project", "asset")}
    severity_counts = {sev: sum(1 for d in diagnostics if d["severity"] == sev) for sev in ("error", "warning", "info")}
    now = int(time.time())
    return {
        "schema_version": 1,
        "loom_version": VERSION,
        "workspace": {"name": config.get("workspace_name", root.name), "root": str(root), "scanned_at": now},
        "summary": {"files": len(nodes), "sources": counts["source"], "projects": counts["project"], "assets": counts["asset"], "edges": len(edges), "bytes": total_bytes, "ignored_files": ignored_count, "diagnostics": severity_counts},
        "extensions": dict(sorted(ext_counts.items())),
        "nodes": nodes,
        "edges": edges,
        "diagnostics": diagnostics,
    }


def write_index(root: Path, data: dict[str, Any]) -> Path:
    out_dir = root / ".loom"
    out_dir.mkdir(parents=True, exist_ok=True)
    target = out_dir / "index.json"
    target.write_text(json.dumps(data, ensure_ascii=False, indent=2) + "\\n", encoding="utf-8")
    return target


def dashboard_html(data: dict[str, Any]) -> str:
    payload = json.dumps(data, ensure_ascii=False).replace("</", "<\\\\/")
    return r'''<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Reaper Loom · Workspace Atlas</title>
<style>
:root{color-scheme:dark;--bg:#090a0b;--panel:#111315;--panel2:#171a1d;--line:#292d30;--text:#f2f3f1;--muted:#92999c;--yellow:#f3d21b;--green:#8bd6a4;--red:#ff7777;--blue:#91b8ee}
*{box-sizing:border-box}body{margin:0;background:radial-gradient(ellipse at 85% -20%,#252719 0,transparent 35%),var(--bg);color:var(--text);font:14px/1.5 Inter,ui-sans-serif,system-ui,-apple-system,Segoe UI,sans-serif}
header{height:72px;border-bottom:1px solid var(--line);display:flex;align-items:center;justify-content:space-between;padding:0 30px;position:sticky;top:0;background:#0a0c0def;backdrop-filter:blur(16px);z-index:5}
.brand{display:flex;align-items:center;gap:13px;font-weight:800;letter-spacing:.14em}.mark{width:34px;height:34px;border:1px solid var(--yellow);border-radius:10px;display:grid;place-items:center;color:var(--yellow);font-weight:900;font-size:19px}.brand small{display:block;color:var(--muted);font-size:10px;letter-spacing:.22em;font-weight:600;margin-top:-2px}.meta{color:var(--muted);font-size:12px}
main{max-width:1440px;margin:0 auto;padding:30px}.hero{display:flex;justify-content:space-between;align-items:flex-end;gap:20px;margin:10px 0 24px}.eyebrow{color:var(--yellow);letter-spacing:.2em;text-transform:uppercase;font-size:10px}.hero h1{font-size:clamp(30px,4vw,48px);line-height:1.05;letter-spacing:-.05em;margin:8px 0}.hero p{color:var(--muted);margin:0;max-width:650px}.status{border:1px solid var(--line);border-radius:999px;padding:8px 13px;font-size:11px;color:var(--green);white-space:nowrap}.status.warn{color:var(--yellow)}
.stats{display:grid;grid-template-columns:repeat(5,minmax(0,1fr));gap:12px;margin-bottom:16px}.stat,.panel{background:linear-gradient(145deg,#15181a,#101214);border:1px solid var(--line);border-radius:15px}.stat{padding:17px 18px}.stat label{color:var(--muted);font-size:11px;letter-spacing:.1em;text-transform:uppercase}.stat strong{display:block;font-size:30px;letter-spacing:-.05em;margin-top:5px}.stat span{font-size:11px;color:var(--muted)}
.layout{display:grid;grid-template-columns:minmax(0,1.5fr) minmax(330px,.8fr);gap:15px}.panel{padding:19px;min-width:0}.panel-head{display:flex;justify-content:space-between;align-items:center;margin-bottom:15px}.panel h2{font-size:13px;letter-spacing:.13em;text-transform:uppercase;margin:0}.panel-head small{color:var(--muted);font-size:11px}.graph{min-height:330px;position:relative;overflow:hidden;background-image:radial-gradient(#292e30 1px,transparent 1px);background-size:22px 22px;border:1px solid #24292b;border-radius:11px;padding:15px}.graph-inner{display:grid;grid-template-columns:1fr 1fr;gap:10px;align-content:start}.node{border:1px solid #343a3d;background:#111517;border-radius:10px;padding:11px 12px;min-width:0;cursor:pointer;transition:.15s}.node:hover,.node.active{border-color:var(--yellow);background:#1b1b13}.node .kind{font-size:9px;color:var(--yellow);letter-spacing:.16em;text-transform:uppercase}.node b{display:block;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;margin:4px 0;font-size:12px}.node small{color:var(--muted);font-size:10px}.node .counts{float:right;color:#c8c9c1;font-size:10px}.legend{display:flex;gap:16px;flex-wrap:wrap;margin-top:12px;color:var(--muted);font-size:10px}.dot{display:inline-block;width:7px;height:7px;border-radius:50%;background:var(--yellow);margin-right:6px}.dot.project{background:var(--blue)}.dot.asset{background:var(--green)}
.search{width:100%;border:1px solid var(--line);background:#0b0d0e;color:var(--text);border-radius:9px;padding:10px 12px;outline:none;margin-bottom:10px}.search:focus{border-color:var(--yellow)}.filters{display:flex;gap:6px;margin-bottom:10px;flex-wrap:wrap}.filter{border:1px solid var(--line);border-radius:999px;background:transparent;color:var(--muted);padding:5px 10px;font-size:10px;cursor:pointer}.filter.active{border-color:var(--yellow);color:var(--yellow);background:#28240a}.file-list{max-height:390px;overflow:auto}.file{padding:10px 8px;border-bottom:1px solid #24282a;display:flex;justify-content:space-between;gap:12px;cursor:pointer}.file:hover{background:#1b1e1f}.file b{display:block;font-size:11px;overflow-wrap:anywhere}.file small{color:var(--muted);font-size:10px}.tag{font-size:9px;padding:3px 7px;border:1px solid var(--line);border-radius:99px;height:max-content;color:var(--muted)}
.diag{padding:10px 0;border-bottom:1px solid #24282a}.diag b{font-size:11px}.diag small{display:block;color:var(--muted);font-size:10px;margin-top:3px}.code{font-size:9px;color:var(--yellow);letter-spacing:.1em}.empty{padding:20px;color:var(--green);font-size:12px}.detail{margin-top:14px;border:1px solid var(--line);background:#0b0d0e;border-radius:10px;padding:12px;min-height:80px}.detail h3{margin:0 0 6px;font-size:12px}.detail p{margin:3px 0;color:var(--muted);font-size:11px;overflow-wrap:anywhere}.footer{color:#666f72;text-align:center;font-size:10px;padding:25px 0 10px}
@media(max-width:900px){.layout{grid-template-columns:1fr}.stats{grid-template-columns:repeat(3,1fr)}}@media(max-width:560px){header{padding:0 16px}main{padding:20px 14px}.hero{display:block}.status{display:inline-block;margin-top:15px}.stats{grid-template-columns:repeat(2,1fr)}.graph-inner{grid-template-columns:1fr}}
</style></head><body>
<header><div class="brand"><div class="mark">R</div><div>REAPER LOOM<small>WORKSPACE ATLAS / ''' + VERSION + r'''</small></div></div><div class="meta" id="scanTime"></div></header>
<main><section class="hero"><div><div class="eyebrow">Connected development environment</div><h1 id="workspaceName">Workspace Atlas</h1><p>A living index of Reaper source modules, RPR projects, assets and their relationships. Original files remain untouched.</p></div><div class="status" id="health">● SYSTEM INDEXED</div></section>
<section class="stats" id="stats"></section>
<div class="layout"><div class="panel"><div class="panel-head"><h2>Dependency atlas</h2><small id="edgeCount"></small></div><div class="graph"><div class="graph-inner" id="graph"></div></div><div class="legend"><span><i class="dot"></i>Source module</span><span><i class="dot project"></i>RPR project</span><span><i class="dot asset"></i>Asset / resource</span></div><div class="detail" id="detail"><h3>Selection inspector</h3><p>Select a node to inspect its incoming and outgoing links.</p></div></div>
<div style="display:grid;gap:15px;align-content:start"><div class="panel"><div class="panel-head"><h2>Workspace files</h2><small id="fileCount"></small></div><input class="search" id="search" placeholder="Search modules, projects, assets…"><div class="filters" id="filters"><button class="filter active" data-kind="all">All</button><button class="filter" data-kind="source">Sources</button><button class="filter" data-kind="project">Projects</button><button class="filter" data-kind="asset">Assets</button></div><div class="file-list" id="files"></div></div>
<div class="panel"><div class="panel-head"><h2>Integrity checks</h2><small id="diagCount"></small></div><div id="diagnostics"></div></div></div></div><div class="footer">REAPER LOOM · READ-ONLY INDEXING · GENERATED LOCALLY</div></main>
<script>
const DATA = ''' + payload + r''';
const $=id=>document.getElementById(id);const esc=s=>String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const fmt=n=>{if(n<1024)return n+' B';if(n<1048576)return (n/1024).toFixed(1)+' KB';return (n/1048576).toFixed(1)+' MB'};
$('workspaceName').textContent=DATA.workspace.name;$('scanTime').textContent='SCANNED '+new Date(DATA.workspace.scanned_at*1000).toLocaleString();
const s=DATA.summary;const cards=[['Indexed files',s.files,'files tracked'],['Source modules',s.sources,'language units'],['RPR projects',s.projects,'project documents'],['Assets',s.assets,'linked resources'],['Relationships',s.edges,'resolved links']];
$('stats').innerHTML=cards.map(c=>`<div class="stat"><label>${c[0]}</label><strong>${c[1]}</strong><span>${c[2]}</span></div>`).join('');
$('edgeCount').textContent=DATA.edges.length+' resolved links';$('fileCount').textContent=DATA.nodes.length+' indexed';
const warn=DATA.diagnostics.filter(d=>d.severity!=='info').length;$('health').textContent=warn?`● ${warn} ITEMS NEED REVIEW`:'● SYSTEM INDEXED';if(warn)$('health').classList.add('warn');
const byId=new Map(DATA.nodes.map(n=>[n.id,n]));let selected=null,kind='all';
function select(id){selected=id;document.querySelectorAll('.node').forEach(el=>el.classList.toggle('active',el.dataset.id===id));const n=byId.get(id);if(!n)return;const ins=DATA.edges.filter(e=>e.to===id),outs=DATA.edges.filter(e=>e.from===id);const links=[...ins.map(e=>`← ${e.kind}: ${e.from}`),...outs.map(e=>`→ ${e.kind}: ${e.to}`)];$('detail').innerHTML=`<h3>${esc(n.name)}</h3><p>${esc(n.path)}</p><p>TYPE ${esc(n.kind.toUpperCase())} · SIZE ${fmt(n.size)} · IN ${ins.length} · OUT ${outs.length}</p><p>${n.hash?'SHA-256 '+esc(n.hash):'Fingerprint unavailable'}</p>${links.length?`<p>${links.map(esc).join('<br>')}</p>`:'<p>No linked files detected.</p>'}`}
const important=DATA.nodes.slice().sort((a,b)=>(b.incoming+b.outgoing)-(a.incoming+a.outgoing)).slice(0,12);
$('graph').innerHTML=important.length?important.map(n=>`<div class="node" data-id="${esc(n.id)}"><span class="counts">↙ ${n.incoming} · ↗ ${n.outgoing}</span><div class="kind">${esc(n.kind)}</div><b>${esc(n.name)}</b><small>${esc(n.path)}</small></div>`).join(''):'<div class="empty">No indexed files. Add source or project files, then run loom scan.</div>';
document.querySelectorAll('.node').forEach(el=>el.addEventListener('click',()=>select(el.dataset.id)));
function renderFiles(){const q=$('search').value.toLowerCase();const rows=DATA.nodes.filter(n=>(kind==='all'||n.kind===kind)&&(`${n.path} ${n.name}`.toLowerCase().includes(q))).sort((a,b)=>a.path.localeCompare(b.path));$('files').innerHTML=rows.length?rows.map(n=>`<div class="file" data-id="${esc(n.id)}"><div><b>${esc(n.name)}</b><small>${esc(n.path)} · ${fmt(n.size)}</small></div><span class="tag">${esc(n.kind)}</span></div>`).join(''):'<div class="empty">No matching files.</div>';document.querySelectorAll('.file').forEach(el=>el.addEventListener('click',()=>select(el.dataset.id)));}
$('search').addEventListener('input',renderFiles);document.querySelectorAll('.filter').forEach(b=>b.addEventListener('click',()=>{kind=b.dataset.kind;document.querySelectorAll('.filter').forEach(x=>x.classList.toggle('active',x===b));renderFiles()}));renderFiles();
$('diagCount').textContent=DATA.diagnostics.length+' findings';$('diagnostics').innerHTML=DATA.diagnostics.length?DATA.diagnostics.slice(0,30).map(d=>`<div class="diag"><span class="code">${esc(d.code)} · ${esc(d.severity.toUpperCase())}</span><b>${esc(d.message)}</b><small>${esc(d.file||'workspace')}</small></div>`).join(''):'<div class="empty">✓ No unresolved references found in the configured scan scope.</div>';
</script></body></html>'''


def write_dashboard(root: Path, data: dict[str, Any], output: Path | None = None) -> Path:
    target = output or (root / "loom-dashboard.html")
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text(dashboard_html(data), encoding="utf-8")
    return target


def command_init(path: Path) -> int:
    path = path.resolve()
    path.mkdir(parents=True, exist_ok=True)
    config_path = path / CONFIG_NAME
    if config_path.exists():
        print(f"Config already exists: {config_path}")
    else:
        config_path.write_text(json.dumps(DEFAULT_CONFIG, ensure_ascii=False, indent=2) + "\\n", encoding="utf-8")
        print(f"Created: {config_path}")
    for folder in DEFAULT_CONFIG["roots"]:
        (path / folder).mkdir(parents=True, exist_ok=True)
    print(f"\\nReaper Loom workspace initialized at {path}")
    print("Next: python reaper_loom.py scan .")
    return 0


def command_scan(root: Path, output: Path | None = None) -> int:
    data = scan_workspace(root)
    index_path = write_index(root.resolve(), data)
    dashboard_path = write_dashboard(root.resolve(), data, output)
    s = data["summary"]
    print(f"Reaper Loom · {data['workspace']['name']}")
    print(f"Indexed {s['files']} files · {s['sources']} sources · {s['projects']} projects · {s['assets']} assets")
    print(f"Resolved relationships: {s['edges']}")
    print(f"Diagnostics: {s['diagnostics']['error']} errors / {s['diagnostics']['warning']} warnings")
    print(f"Index: {index_path}")
    print(f"Dashboard: {dashboard_path}")
    return 0


def command_check(root: Path) -> int:
    data = scan_workspace(root)
    diagnostics = data["diagnostics"]
    for item in diagnostics:
        print(f"{item['severity'].upper():7} {item['code']:10} {item.get('file','')}: {item['message']}")
    if not diagnostics:
        print("LOOM OK · no integrity findings in configured scan scope")
    else:
        print(f"\\n{len(diagnostics)} finding(s): {data['summary']['diagnostics']['error']} error(s), {data['summary']['diagnostics']['warning']} warning(s)")
    write_index(root.resolve(), data)
    return 1 if data["summary"]["diagnostics"]["error"] else (2 if data["summary"]["diagnostics"]["warning"] else 0)


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="reaper-loom", description="Workspace dependency atlas for the Reaper language and RPR projects")
    parser.add_argument("--version", action="version", version=f"Reaper Loom {VERSION}")
    sub = parser.add_subparsers(dest="command", required=True)
    init = sub.add_parser("init", help="Initialize a workspace and default configuration")
    init.add_argument("path", nargs="?", type=Path, default=Path.cwd())
    scan = sub.add_parser("scan", help="Index sources, RPR projects and configured assets")
    scan.add_argument("path", nargs="?", type=Path, default=Path.cwd())
    scan.add_argument("--output", type=Path, help="Dashboard output path")
    check = sub.add_parser("check", help="Report unresolved and unsafe references")
    check.add_argument("path", nargs="?", type=Path, default=Path.cwd())
    return parser


def main(argv: list[str] | None = None) -> int:
    args = build_parser().parse_args(argv)
    try:
        if args.command == "init":
            return command_init(args.path)
        if args.command == "scan":
            return command_scan(args.path, args.output)
        if args.command == "check":
            return command_check(args.path)
    except (OSError, ValueError) as exc:
        print(f"reaper-loom: error: {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
