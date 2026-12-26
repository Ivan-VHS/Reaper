"""Build a deterministic, human-readable map of a Reaper source project."""

from __future__ import annotations

import argparse
import hashlib
import html
import json
import sys
import tempfile
from pathlib import Path
from typing import Any

from .file_formats import file_format
from .project_cli import ProjectCheckError, check_project


ATLAS_SCHEMA = "reaper.project-atlas/v1"


class ProjectAtlasError(ValueError):
    """The requested project atlas cannot be produced safely."""


def _logical_path(path_value: str, project_root: Path, stdlib_root: Path) -> str | None:
    path = Path(path_value).resolve()
    try:
        return path.relative_to(project_root).as_posix()
    except ValueError:
        pass
    try:
        return "reaper-stdlib/" + path.relative_to(stdlib_root).as_posix()
    except ValueError:
        return None


def build_project_atlas(manifest_path: str | Path) -> dict[str, Any]:
    """Compose project checking, module dependencies and file metadata into one record.

    This function reuses the existing project checker and format registry. It
    does not execute source, invoke a compiler, or infer an unregistered backend.
    """
    report = check_project(manifest_path)
    manifest = Path(report["manifest"]).resolve()
    project_root = manifest.parent
    stdlib_root = (Path(__file__).resolve().parent / "stdlib").resolve()
    entrypoint_paths = {
        item["entrypoint"] for item in report.get("entrypoints", [])
    }

    modules: list[dict[str, Any]] = []
    edges: list[dict[str, str]] = []

    for logical_name, record in sorted(report.get("modules", {}).items()):
        imports: list[str] = []
        for imported in record.get("imports", []):
            logical_import = _logical_path(imported, project_root, stdlib_root)
            if logical_import is not None:
                imports.append(logical_import)
        imports = sorted(set(imports))

        node = {
            "path": logical_name,
            "format": file_format(logical_name),
            "entrypoint": logical_name in entrypoint_paths,
            "source_sha256": record["source_sha256"],
            "size_bytes": record["size_bytes"],
            "ok": bool(record["ok"]),
            "local_effects": sorted(set(record.get("local_effects", []))),
            "imports": imports,
            "exports": record.get("exports", []),
            "diagnostics": record.get("diagnostics", []),
        }
        modules.append(node)
        for target in imports:
            edges.append({"from": logical_name, "to": target, "kind": "module-import"})

    edges.sort(key=lambda edge: (edge["from"], edge["to"], edge["kind"]))
    entrypoints = sorted(
        report.get("entrypoints", []),
        key=lambda item: item.get("entrypoint", ""),
    )
    all_effects = sorted(set(report.get("effect_closure", [])))
    denied_effects = sorted(set(report.get("denied_effects", [])))
    diagnostic_count = sum(len(node["diagnostics"]) for node in modules)
    export_count = sum(len(node["exports"]) for node in modules)

    manifest_digest = hashlib.sha256(manifest.read_bytes()).hexdigest()
    atlas: dict[str, Any] = {
        "schema": ATLAS_SCHEMA,
        "project": {
            "name": report["project"],
            "manifest": manifest.name,
            "manifest_schema": "reaper.project/v1",
            "manifest_sha256": manifest_digest,
        },
        "language": {
            "name": "Reaper",
            "canonical_source_extension": ".rpr",
            "additional_registered_source_extensions": [".ka", ".most", ".most-uk", ".rclass", ".rflow"],
            "analysis_pipeline": [
                "source-parse",
                "static-type-check",
                "module-import-closure",
                "effect-policy-check",
                "file-format-classification",
            ],
        },
        "summary": {
            "status": "validated" if report["ok"] else "blocked",
            "entrypoints": len(entrypoints),
            "modules": len(modules),
            "import_edges": len(edges),
            "source_bytes": report.get("total_source_bytes", 0),
            "effects": all_effects,
            "denied_effects": denied_effects,
            "exports": export_count,
            "diagnostics": diagnostic_count,
        },
        "verification": {
            "schema": report["schema"],
            "ok": bool(report["ok"]),
            "graph_sha256": report.get("graph_sha256"),
            "effect_closure": all_effects,
            "denied_effects": denied_effects,
            "errors": report.get("errors", []),
        },
        "entrypoints": entrypoints,
        "modules": modules,
        "edges": edges,
    }
    canonical = json.dumps(
        atlas, ensure_ascii=False, sort_keys=True, separators=(",", ":")
    ).encode("utf-8")
    atlas["atlas_id"] = hashlib.sha256(canonical).hexdigest()[:20]
    return atlas


def render_project_atlas_html(atlas: dict[str, Any]) -> str:
    """Render a self-contained, searchable HTML project overview."""
    escape = html.escape
    summary = atlas["summary"]
    verification = atlas["verification"]
    status = summary["status"]
    status_label = "VALIDATED" if status == "validated" else "NEEDS ATTENTION"
    status_class = "good" if status == "validated" else "bad"

    module_rows: list[str] = []
    for node in atlas["modules"]:
        file_info = node["format"]
        file_label = file_info.get("format_id", "unknown")
        backend = file_info.get("backend", "none")
        imports = " ".join(node["imports"]) or "—"
        effects = ", ".join(node["local_effects"]) or "none"
        exports = ", ".join(item.get("name", "") for item in node["exports"]) or "—"
        row_status = "OK" if node["ok"] else "CHECK"
        searchable = " ".join((
            node["path"], file_label, backend, imports, effects, exports
        )).casefold()
        module_rows.append(
            '<tr data-module data-search="' + escape(searchable, quote=True) + '">'
            '<td><span class="file-path">' + escape(node["path"]) + '</span>'
            + ('<span class="tag entry">ENTRY</span>' if node["entrypoint"] else '')
            + '</td><td><span class="tag">' + escape(file_label) + '</span>'
            + '<small>' + escape(backend) + '</small></td>'
            + '<td>' + escape(imports) + '</td>'
            + '<td>' + escape(effects) + '</td>'
            + '<td>' + escape(exports) + '</td>'
            + '<td><span class="state ' + ('good' if node["ok"] else 'bad') + '">'
            + row_status + '</span></td></tr>'
        )

    edge_items = [
        '<li><code>' + escape(edge["from"]) + '</code><span class="arrow">→</span><code>'
        + escape(edge["to"]) + '</code></li>'
        for edge in atlas["edges"]
    ]
    error_items = [
        '<li>' + escape(str(error)) + '</li>'
        for error in verification.get("errors", [])
    ]
    diagnostic_items: list[str] = []
    for node in atlas["modules"]:
        for diagnostic in node["diagnostics"]:
            if not isinstance(diagnostic, dict):
                continue
            severity = str(diagnostic.get("severity", "info")).upper()
            severity_class = "bad" if severity == "ERROR" else "good"
            location = (
                node["path"] + ":" + str(diagnostic.get("line", 1))
                + ":" + str(diagnostic.get("column", 1))
            )
            code = str(diagnostic.get("code", ""))
            message = str(diagnostic.get("message", "Diagnostic"))
            diagnostic_items.append(
                '<li><span class="state ' + severity_class + '">' + escape(severity)
                + '</span> <code>' + escape(location) + '</code> '
                + (('<span class="tag">' + escape(code) + '</span> ') if code else "")
                + escape(message) + '</li>'
            )
    effect_items = [
        '<span class="tag effect">' + escape(effect) + '</span>'
        for effect in summary["effects"]
    ]
    denied_items = [
        '<span class="tag denied">' + escape(effect) + '</span>'
        for effect in summary["denied_effects"]
    ]

    template = """<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="color-scheme" content="light">
<title>__TITLE__ · Reaper Project Atlas</title>
<style>
:root{--ink:#171717;--paper:#f5f5f0;--panel:#fff;--line:#deded5;--muted:#6d6d66;--accent:#f2d33d;--good:#246b45;--bad:#a13e32}
*{box-sizing:border-box}
body{margin:0;background:var(--paper);color:var(--ink);font:14px/1.5 Inter,Segoe UI,Arial,sans-serif}
main{max-width:1440px;margin:0 auto;padding:34px 28px 64px}
header{display:flex;justify-content:space-between;align-items:flex-start;gap:24px;border-bottom:2px solid var(--ink);padding-bottom:22px}
.kicker{font-size:11px;letter-spacing:.16em;font-weight:800;text-transform:uppercase;color:var(--muted)}
h1{font-size:clamp(32px,5vw,56px);line-height:1.02;letter-spacing:-.055em;margin:8px 0 10px}
.sub{color:var(--muted);max-width:760px}
.status{display:inline-flex;align-items:center;gap:8px;border:1px solid var(--ink);padding:9px 12px;font-weight:800;font-size:11px;letter-spacing:.08em;white-space:nowrap}
.status:before{content:"";width:8px;height:8px;border-radius:50%;background:var(--good)}
.status.bad:before{background:var(--bad)}
.grid{display:grid;grid-template-columns:repeat(6,minmax(0,1fr));gap:10px;margin:22px 0}
.metric{background:var(--panel);border:1px solid var(--line);padding:16px;min-height:90px}
.metric strong{display:block;font-size:28px;line-height:1.1;letter-spacing:-.04em}
.metric span{display:block;color:var(--muted);font-size:11px;letter-spacing:.09em;text-transform:uppercase;margin-top:7px}
section{background:var(--panel);border:1px solid var(--line);margin-top:16px;padding:20px}
.section-head{display:flex;justify-content:space-between;align-items:end;gap:16px;margin-bottom:14px}
h2{font-size:17px;letter-spacing:-.02em;margin:0}
.hint{font-size:12px;color:var(--muted)}
.pills{display:flex;gap:7px;flex-wrap:wrap;margin-top:12px}
.tag{display:inline-block;background:#efefe8;border:1px solid #deded5;border-radius:3px;padding:3px 7px;font-size:10px;font-weight:700;letter-spacing:.03em;white-space:nowrap}
.tag.entry{background:var(--accent);border-color:#d4b92f;color:var(--ink);margin-left:8px}
.tag.effect{background:#f4f0db}
.tag.denied{background:#f8e5e1;border-color:#e5b9b0;color:var(--bad)}
.state{font-weight:800;font-size:10px;letter-spacing:.08em}
.good{color:var(--good)}.bad{color:var(--bad)}
table{width:100%;border-collapse:collapse;font-size:12px}
th{text-align:left;font-size:10px;text-transform:uppercase;letter-spacing:.09em;color:var(--muted);padding:10px;border-bottom:1px solid var(--line)}
td{vertical-align:top;padding:12px 10px;border-bottom:1px solid #ecece5}
tr:last-child td{border-bottom:0}
.file-path{font-family:ui-monospace,Consolas,monospace;font-weight:700;overflow-wrap:anywhere}
td small{display:block;color:var(--muted);margin-top:4px}
.search{width:min(320px,100%);border:1px solid var(--line);background:#fbfbf8;padding:9px 11px;font:inherit}
.map{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:8px}
.map li{list-style:none;border:1px solid var(--line);padding:10px;display:flex;gap:9px;align-items:center;min-width:0}
.map code{font-size:11px;overflow-wrap:anywhere}
.arrow{color:#9b8210;font-weight:900}
.empty{color:var(--muted);margin:0}
.errors{margin:12px 0 0;padding-left:20px;color:var(--bad)}
footer{display:flex;justify-content:space-between;gap:16px;flex-wrap:wrap;padding-top:18px;color:var(--muted);font-size:11px}
code,.hash{font-family:ui-monospace,Consolas,monospace}
@media(max-width:900px){.grid{grid-template-columns:repeat(2,minmax(0,1fr))}header{display:block}.status{margin-top:14px}section{overflow-x:auto}.map{grid-template-columns:1fr}}
@media(max-width:560px){main{padding:22px 14px 44px}.grid{grid-template-columns:1fr 1fr}.metric strong{font-size:23px}.section-head{display:block}.search{margin-top:10px}}
</style>
</head>
<body>
<main>
<header>
<div><div class="kicker">Reaper / Language Platform / Project Artifact</div>
<h1>__TITLE__</h1>
<div class="sub">A deterministic project map built from the existing Reaper project manifest, static analysis and file-format registry. Source code is inspected, never executed.</div></div>
<div class="status __STATUS_CLASS__">__STATUS_LABEL__</div>
</header>
<div class="grid" aria-label="Project summary">
<div class="metric"><strong>__ENTRYPOINTS__</strong><span>Entrypoints</span></div>
<div class="metric"><strong>__MODULES__</strong><span>Modules</span></div>
<div class="metric"><strong>__EDGES__</strong><span>Import links</span></div>
<div class="metric"><strong>__BYTES__</strong><span>Source bytes</span></div>
<div class="metric"><strong>__EXPORTS__</strong><span>Exports</span></div>
<div class="metric"><strong>__DIAGNOSTIC_COUNT__</strong><span>Diagnostics</span></div>
</div>
<section>
<div class="section-head"><div><h2>Module inventory</h2><div class="hint">Every discovered module, its registered format, local effects and exported symbols.</div></div>
<input id="filter" class="search" type="search" placeholder="Filter modules, imports, effects..." aria-label="Filter modules"></div>
<table><thead><tr><th>Source</th><th>Format / backend</th><th>Imports</th><th>Local effects</th><th>Exports</th><th>Check</th></tr></thead>
<tbody>__MODULE_ROWS__</tbody></table>
<p id="no-results" class="empty" hidden>No modules match this filter.</p>
</section>
<section>
<div class="section-head"><div><h2>Dependency map</h2><div class="hint">Directed module relationships discovered by the Reaper parser.</div></div><span class="hint">__EDGE_COUNT__ links</span></div>
__EDGE_MAP__
</section>
<section>
<h2>Effect perimeter</h2><div class="hint">The transitive statically inferred effect closure is informational; project-denied effects remain visible.</div>
<div class="pills">__EFFECTS__ __DENIED_EFFECTS__</div>
</section>
<section>
<h2>Verification</h2><div class="hint">Static parse/type-check status and policy findings. This does not imply a successful native build, test run or runtime execution.</div>
__ERRORS__
<div class="diagnostics"><h2>Module diagnostics</h2>
__DIAGNOSTICS__
</div>
</section>
<footer><span>Atlas ID: <span class="hash">__ATLAS_ID__</span></span><span>Manifest digest: <span class="hash">__MANIFEST_DIGEST__</span></span><span>Generated by Reaper Project Atlas v1 · Offline / self-contained</span></footer>
</main>
<script>
const filter = document.getElementById('filter');
const rows = Array.from(document.querySelectorAll('[data-module]'));
const empty = document.getElementById('no-results');
filter.addEventListener('input', () => {
  const query = filter.value.trim().toLowerCase();
  let visible = 0;
  for (const row of rows) {
    const match = row.dataset.search.includes(query);
    row.hidden = !match;
    if (match) visible += 1;
  }
  empty.hidden = visible !== 0;
});
</script>
</body>
</html>
"""
    edge_map = (
        '<ul class="map">' + "".join(edge_items) + '</ul>'
        if edge_items else '<p class="empty">No cross-file imports were discovered.</p>'
    )
    errors_block = (
        '<ul class="errors">' + "".join(error_items) + '</ul>'
        if error_items else '<p class="good">No static project errors reported.</p>'
    )
    replacements = {
        "__TITLE__": escape(atlas["project"]["name"]),
        "__STATUS_CLASS__": status_class,
        "__STATUS_LABEL__": status_label,
        "__ENTRYPOINTS__": str(summary["entrypoints"]),
        "__MODULES__": str(summary["modules"]),
        "__EDGES__": str(summary["import_edges"]),
        "__BYTES__": f'{summary["source_bytes"]:,}',
        "__EXPORTS__": str(summary["exports"]),
        "__DIAGNOSTIC_COUNT__": str(summary["diagnostics"]),
        "__MODULE_ROWS__": "".join(module_rows) or '<tr><td colspan="6">No modules were discovered.</td></tr>',
        "__EDGE_COUNT__": str(summary["import_edges"]),
        "__EDGE_MAP__": edge_map,
        "__EFFECTS__": "".join(effect_items) or '<span class="hint">No effects inferred</span>',
        "__DENIED_EFFECTS__": "".join(denied_items),
        "__ERRORS__": errors_block,
        "__DIAGNOSTICS__": (
            '<ul class="errors">' + "".join(diagnostic_items) + '</ul>'
            if diagnostic_items else '<p class="empty">No module diagnostics reported.</p>'
        ),
        "__ATLAS_ID__": escape(atlas["atlas_id"]),
        "__MANIFEST_DIGEST__": escape(atlas["project"]["manifest_sha256"]),
    }
    for token, value in replacements.items():
        template = template.replace(token, value)
    return template


def _write_atomically(destination: Path, content: str) -> None:
    destination.parent.mkdir(parents=True, exist_ok=True)
    temporary_path: Path | None = None
    try:
        with tempfile.NamedTemporaryFile(
            "w",
            encoding="utf-8",
            newline="\n",
            dir=destination.parent,
            prefix=destination.name + ".",
            suffix=".tmp",
            delete=False,
        ) as stream:
            temporary_path = Path(stream.name)
            stream.write(content)
        temporary_path.replace(destination)
    finally:
        if temporary_path is not None and temporary_path.exists():
            temporary_path.unlink()


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="reaper project atlas",
        description="Create one deterministic overview of a Reaper multi-file project.",
    )
    parser.add_argument("manifest", type=Path, help="path to reaper.project.json")
    parser.add_argument(
        "--output",
        type=Path,
        default=Path("build/project-atlas.html"),
        help="destination for the generated artifact (default: build/project-atlas.html)",
    )
    parser.add_argument(
        "--format",
        choices=("html", "json"),
        default="html",
        help="artifact format; HTML is a self-contained searchable overview",
    )
    args = parser.parse_args(argv)

    try:
        manifest = args.manifest.expanduser().resolve(strict=True)
        atlas = build_project_atlas(manifest)
        destination = args.output.expanduser()
        if destination.is_symlink():
            raise ProjectAtlasError("output path must not be a symbolic link")
        resolved_destination = destination.resolve(strict=False)
        protected_paths = {manifest}
        project_root = manifest.parent
        stdlib_root = Path(__file__).resolve().parent / "stdlib"
        for node in atlas["modules"]:
            if node["path"].startswith("reaper-stdlib/"):
                relative_stdlib_path = node["path"].removeprefix("reaper-stdlib/")
                protected_paths.add((stdlib_root / relative_stdlib_path).resolve())
            else:
                protected_paths.add((project_root / node["path"]).resolve())
        if resolved_destination in protected_paths:
            raise ProjectAtlasError("output must not overwrite the project manifest or a source module")

        if args.format == "html":
            content = render_project_atlas_html(atlas)
        else:
            content = json.dumps(atlas, ensure_ascii=False, sort_keys=True, indent=2) + "\n"
        _write_atomically(resolved_destination, content)
    except (ProjectCheckError, ProjectAtlasError, OSError, UnicodeError, ValueError) as error:
        print(f"reaper project atlas: {error}", file=sys.stderr)
        return 2

    state = "PASS" if atlas["verification"]["ok"] else "FAIL"
    print(
        f"Project Atlas written to {resolved_destination} · {state} · "
        f'{atlas["summary"]["modules"]} module(s) · {atlas["summary"]["import_edges"]} import link(s)'
    )
    return 0 if atlas["verification"]["ok"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
