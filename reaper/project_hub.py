"""Unified, read-only Reaper project inventory and offline Project Hub report."""

from __future__ import annotations

import argparse
import html
import json
import os
from pathlib import Path
import sys
import tempfile
from typing import Any

from .package_manager import PackageError, inspect_project, verify_project
from .project_cli import ProjectCheckError, check_project

PROJECT_MANIFEST = "reaper.project.json"
PACKAGE_MANIFEST = "reaper.package.json"
LOCKFILE = "reaper.lock.json"
REPORT_SCHEMA = "reaper.project-hub.v1"
MAX_INVENTORY_FILES = 4096
MAX_SCAN_ENTRIES = 50_000
_SKIP_DIRECTORIES = {
    ".git", ".hg", ".svn", ".reaper", "__pycache__", ".pytest_cache",
    ".mypy_cache", ".ruff_cache", ".venv", "venv", "node_modules",
    "build", "dist", "target", "out",
}


def _source_inventory(root: Path) -> tuple[list[dict[str, Any]], bool]:
    """List project-owned .rpr files with entry, file and symlink bounds."""
    records: list[dict[str, Any]] = []
    pending = [root]
    scanned_entries = 0

    while pending:
        base = pending.pop()
        directories: list[Path] = []
        try:
            with os.scandir(base) as entries:
                for entry in entries:
                    scanned_entries += 1
                    if scanned_entries > MAX_SCAN_ENTRIES:
                        records.sort(key=lambda item: item["path"])
                        return records, True
                    if entry.is_symlink():
                        continue
                    if entry.is_dir(follow_symlinks=False):
                        if entry.name not in _SKIP_DIRECTORIES:
                            directories.append(Path(entry.path))
                        continue
                    if not entry.is_file(follow_symlinks=False):
                        continue
                    if Path(entry.name).suffix.casefold() != ".rpr":
                        continue
                    metadata = entry.stat(follow_symlinks=False)
                    if len(records) >= MAX_INVENTORY_FILES:
                        records.sort(key=lambda item: item["path"])
                        return records, True
                    path = Path(entry.path)
                    records.append({
                        "path": path.relative_to(root).as_posix(),
                        "size_bytes": metadata.st_size,
                    })
        except OSError:
            continue
        pending.extend(reversed(sorted(directories)))

    records.sort(key=lambda item: item["path"])
    return records, False


def _project_contract(root: Path) -> dict[str, Any]:
    manifest = root / PROJECT_MANIFEST
    if manifest.is_symlink():
        return {
            "configured": True,
            "status": "invalid",
            "ok": False,
            "errors": [f"{PROJECT_MANIFEST} must be a regular file, not a symlink"],
        }
    if not manifest.exists():
        return {"configured": False, "status": "not-configured", "ok": None}
    if not manifest.is_file():
        return {
            "configured": True,
            "status": "invalid",
            "ok": False,
            "errors": [f"{PROJECT_MANIFEST} must be a regular file"],
        }
    try:
        report = check_project(manifest)
    except (ProjectCheckError, OSError, UnicodeError, ValueError) as error:
        return {
            "configured": True,
            "status": "invalid",
            "ok": False,
            "errors": [f"{type(error).__name__}: {error}"],
        }
    return {
        "configured": True,
        "status": "passed" if report["ok"] else "failed",
        **report,
    }


def _package_contract(root: Path) -> dict[str, Any]:
    manifest = root / PACKAGE_MANIFEST
    lockfile = root / LOCKFILE
    if manifest.is_symlink():
        return {
            "configured": True,
            "status": "invalid",
            "errors": [f"{PACKAGE_MANIFEST} must be a regular file, not a symlink"],
        }
    if not manifest.exists():
        return {"configured": False, "status": "not-configured"}
    if not manifest.is_file():
        return {
            "configured": True,
            "status": "invalid",
            "errors": [f"{PACKAGE_MANIFEST} must be a regular file"],
        }
    if lockfile.is_symlink():
        return {
            "configured": True,
            "status": "invalid",
            "errors": [f"{LOCKFILE} must be a regular file, not a symlink"],
        }

    try:
        project = inspect_project(root)
        result: dict[str, Any] = {
            "configured": True,
            "status": "valid-unlocked",
            "name": project.manifest["name"],
            "version": project.manifest["version"],
            "entry": project.manifest["entry"],
            "file_count": len(project.files),
            "dependency_count": len(project.manifest["dependencies"]),
            "dependencies": sorted(project.manifest["dependencies"]),
            "tree_sha256": project.tree_sha256,
            "manifest_sha256": project.manifest_sha256,
        }
        if lockfile.exists():
            if lockfile.is_symlink() or not lockfile.is_file():
                raise PackageError(f"{LOCKFILE} must be a regular file, not a symlink")
            _verified_project, lock, packages = verify_project(root)
            result.update({
                "status": "verified",
                "lock_sha256": lock["lock_sha256"],
                "dependency_count": len(packages),
                "dependencies": sorted(packages),
            })
        return result
    except (PackageError, OSError, UnicodeError, ValueError) as error:
        return {
            "configured": True,
            "status": "invalid",
            "errors": [f"{type(error).__name__}: {error}"],
        }


def build_project_hub(path: str | Path) -> dict[str, Any]:
    """Build a deterministic, non-executing project overview for one checkout."""
    supplied = Path(path).expanduser()
    if supplied.is_symlink():
        raise ValueError("project root may not be a symlink")
    root = supplied.resolve(strict=True)
    if not root.is_dir():
        raise ValueError("project hub path must be a directory")

    sources, inventory_truncated = _source_inventory(root)
    project = _project_contract(root)
    package = _package_contract(root)
    graph_modules = project.get("modules", [])
    graph_edges = project.get("edges", [])
    diagnostics = [
        {"source": "project", "severity": "error", "message": item}
        for item in project.get("errors", [])
    ]
    diagnostics.extend(
        {"source": "package", "severity": "error", "message": item}
        for item in package.get("errors", [])
    )

    if package.get("status") == "invalid":
        state = "attention"
    elif not project["configured"]:
        state = "unconfigured"
    elif project.get("ok") is not True:
        state = "attention"
    elif package.get("status") == "verified":
        state = "verified"
    elif package.get("status") == "valid-unlocked":
        state = "package-unlocked"
    else:
        state = "static-checked"

    return {
        "schema": REPORT_SCHEMA,
        "project": project.get("project") or root.name,
        "root": str(root),
        "state": state,
        "summary": {
            "source_files": len(sources),
            "imported_modules": len(graph_modules),
            "entrypoints": len(project.get("entrypoints", [])),
            "effects": len(project.get("effect_closure", [])),
            "dependencies": package.get("dependency_count", 0),
            "inventory_truncated": inventory_truncated,
        },
        "project_contract": project,
        "package": package,
        "source_files": sources,
        "modules": graph_modules,
        "edges": graph_edges,
        "diagnostics": diagnostics,
    }


def render_project_hub(report: dict[str, Any]) -> str:
    """Render a self-contained HTML view; all project-controlled text is escaped."""
    project_name = html.escape(str(report.get("project", "Untitled project")))
    state = html.escape(str(report.get("state", "unknown")).replace("-", " "))
    root = html.escape(str(report.get("root", "")))
    summary = report.get("summary", {})
    project = report.get("project_contract", {})
    package = report.get("package", {})
    modules = report.get("modules", [])
    sources = report.get("source_files", [])
    diagnostics = report.get("diagnostics", [])
    edges = report.get("edges", [])

    metric_cards = "".join(
        '<article class="metric"><span class="metric-value">{}</span><span class="metric-label">{}</span></article>'.format(
            html.escape(str(summary.get(key, 0))), html.escape(label)
        )
        for key, label in (
            ("source_files", "SOURCE FILES"),
            ("imported_modules", "IMPORTED MODULES"),
            ("entrypoints", "ENTRY POINTS"),
            ("dependencies", "DEPENDENCIES"),
        )
    )

    module_rows = []
    for module in modules:
        imports = module.get("imports", [])
        effects = module.get("local_effects", [])
        errors = module.get("diagnostics", [])
        status = "clean" if module.get("ok") else "issues"
        module_rows.append(
            '<article class="module-row" data-search="{}"><div><strong>{}</strong>'
            '<small>{} bytes · {}</small></div><div class="module-meta">'
            '<span class="tag {}">{}</span><span class="muted">{} import(s)</span>'
            '<span class="muted">{}</span></div></article>'.format(
                html.escape(str(module.get("path", ""))).lower(),
                html.escape(str(module.get("path", ""))),
                html.escape(str(module.get("size_bytes", 0))),
                html.escape(str(module.get("source_sha256", ""))[:12]),
                "good" if module.get("ok") else "bad",
                status.upper(),
                len(imports),
                html.escape(", ".join(effects) if effects else "no local effects"),
            )
        )
        for diagnostic in errors:
            message = diagnostic.get("message", "diagnostic")
            module_rows.append(
                '<p class="module-diagnostic">{}</p>'.format(html.escape(str(message)))
            )

    source_rows = "".join(
        '<div class="file-row"><span>{}</span><small>{} bytes</small></div>'.format(
            html.escape(str(item.get("path", ""))),
            html.escape(str(item.get("size_bytes", 0))),
        )
        for item in sources
    ) or '<p class="empty">No .rpr source files found.</p>'

    edge_rows = "".join(
        '<div class="edge-row"><span>{}</span><span class="edge-arrow">→</span><span>{}</span></div>'.format(
            html.escape(str(edge.get("from", ""))),
            html.escape(str(edge.get("to", ""))),
        )
        for edge in edges
    ) or '<p class="empty">No import edges in the checked graph.</p>'

    diagnostic_rows = "".join(
        '<div class="diagnostic"><span class="tag bad">{}</span><span>{}</span></div>'.format(
            html.escape(str(item.get("source", "project")).upper()),
            html.escape(str(item.get("message", ""))),
        )
        for item in diagnostics
    ) or '<p class="empty">No project or package validation errors.</p>'

    project_state = html.escape(str(project.get("status", "not-configured")).replace("-", " "))
    package_state = html.escape(str(package.get("status", "not-configured")).replace("-", " "))
    package_identity = "Not configured"
    if package.get("configured") and package.get("status") != "invalid":
        package_identity = "{} @ {}".format(
            html.escape(str(package.get("name", "package"))),
            html.escape(str(package.get("version", ""))),
        )
    integrity = html.escape(str(package.get("tree_sha256", "—")))

    return """<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="color-scheme" content="dark">
<title>Reaper Project Hub — {name}</title>
<style>
:root{{--bg:#090a0b;--panel:#111315;--panel2:#171a1d;--line:#292d31;--text:#f4f4f1;--muted:#969da2;--yellow:#f2cf3a;--green:#9ed7a7;--red:#ff8c82;--mono:ui-monospace,SFMono-Regular,Consolas,monospace}}
*{{box-sizing:border-box}}body{{margin:0;background:radial-gradient(ellipse at 82% -20%,#34301b 0,transparent 38%),var(--bg);color:var(--text);font:14px/1.5 Inter,Segoe UI,Arial,sans-serif}}
main{{max-width:1280px;margin:0 auto;padding:36px 28px 64px}}header{{display:flex;justify-content:space-between;align-items:flex-start;gap:24px;border-bottom:1px solid var(--line);padding-bottom:28px}}
.kicker{{color:var(--yellow);font:700 11px var(--mono);letter-spacing:.16em;text-transform:uppercase}}h1{{font-size:clamp(28px,4vw,46px);letter-spacing:-.045em;line-height:1.08;margin:10px 0 9px}}.root{{color:var(--muted);font:12px var(--mono);overflow-wrap:anywhere}}
.state{{border:1px solid var(--line);border-radius:999px;padding:8px 13px;font:700 11px var(--mono);letter-spacing:.08em;text-transform:uppercase;white-space:nowrap}}.state:before{{content:"";display:inline-block;width:7px;height:7px;border-radius:50%;background:var(--yellow);margin-right:8px}}
.metrics{{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:12px;margin:22px 0 30px}}.metric,.panel{{background:linear-gradient(145deg,var(--panel2),var(--panel));border:1px solid var(--line);border-radius:15px}}
.metric{{padding:16px 18px}}.metric-value{{display:block;font-size:30px;font-weight:750;letter-spacing:-.04em}}.metric-label{{color:var(--muted);font:10px var(--mono);letter-spacing:.12em}}
.columns{{display:grid;grid-template-columns:minmax(0,1.45fr) minmax(300px,.8fr);gap:14px;align-items:start}}.stack{{display:grid;gap:14px}}.panel{{padding:19px 20px}}h2{{font-size:14px;letter-spacing:.01em;margin:0 0 15px}}.section-note{{color:var(--muted);font:11px var(--mono);margin:-7px 0 13px}}
.contract-grid{{display:grid;grid-template-columns:1fr 1fr;gap:10px}}.contract{{background:#0b0d0e;border:1px solid var(--line);border-radius:10px;padding:13px}}.contract-label{{display:block;color:var(--muted);font:10px var(--mono);letter-spacing:.12em;margin-bottom:7px}}.contract strong{{display:block;font-size:14px}}.tag{{font:700 10px var(--mono);letter-spacing:.08em;border:1px solid var(--line);padding:4px 7px;border-radius:5px;display:inline-block}}.tag.good{{color:var(--green);border-color:#315a3b}}.tag.bad{{color:var(--red);border-color:#653b39}}.muted,small{{color:var(--muted)}}small{{display:block;font:10px var(--mono);margin-top:3px}}
.search{{width:100%;background:#0b0d0e;border:1px solid var(--line);color:var(--text);padding:10px 12px;border-radius:8px;margin-bottom:12px;outline-color:var(--yellow)}.module-row,.file-row,.edge-row{{border-top:1px solid var(--line);padding:10px 0;display:flex;justify-content:space-between;gap:12px;align-items:center}}.module-row strong{{font:600 12px var(--mono);overflow-wrap:anywhere}}.module-meta{{display:flex;gap:9px;align-items:center;flex-wrap:wrap;justify-content:flex-end;font:10px var(--mono)}}.edge-row{{font:11px var(--mono);overflow-wrap:anywhere}}.edge-arrow{{color:var(--yellow);font-size:18px}}.file-row span{{font:11px var(--mono);overflow-wrap:anywhere}}.file-row small{{white-space:nowrap}}.module-diagnostic{{font-size:11px;color:var(--red);margin:0 0 8px 0;padding-left:12px}}
.diagnostic{{display:flex;gap:10px;align-items:flex-start;border-top:1px solid var(--line);padding:10px 0;font-size:12px}}.empty{{color:var(--muted);font-size:12px}}.hash{{font:10px var(--mono);overflow-wrap:anywhere;color:var(--muted)}}.accent{{color:var(--yellow)}}footer{{margin-top:28px;padding-top:15px;border-top:1px solid var(--line);color:var(--muted);font:10px var(--mono);display:flex;justify-content:space-between;gap:16px;flex-wrap:wrap}}
@media(max-width:850px){{.columns{{grid-template-columns:1fr}}}}@media(max-width:620px){{main{{padding:22px 14px 42px}}header{{display:block}}.state{{display:inline-block;margin-top:15px}}.metrics{{grid-template-columns:1fr 1fr}}.contract-grid{{grid-template-columns:1fr}}.module-row{{align-items:flex-start;flex-direction:column}}.module-meta{{justify-content:flex-start}}}}
</style>
</head>
<body>
<main>
<header><div><div class="kicker">Reaper · Project Hub / v1</div><h1>{name}</h1><div class="root">{root}</div></div><div class="state">{state}</div></header>
<section class="metrics">{metrics}</section>
<div class="columns">
<div class="stack">
<section class="panel"><h2>Project contracts</h2><div class="contract-grid">
<div class="contract"><span class="contract-label">STATIC IMPORT CHECK</span><strong>{project_state}</strong></div>
<div class="contract"><span class="contract-label">PACKAGE / LOCK</span><strong>{package_state}</strong></div>
<div class="contract"><span class="contract-label">PACKAGE IDENTITY</span><strong>{package_identity}</strong></div>
<div class="contract"><span class="contract-label">SOURCE TREE SHA-256</span><div class="hash">{integrity}</div></div>
</div></section>
<section class="panel"><h2>Module constellation <span class="accent">·</span> {module_count} node(s)</h2><p class="section-note">Resolved import closure from the existing non-executing checker</p><input class="search" id="moduleSearch" type="search" placeholder="Filter modules, effects, or paths…" aria-label="Filter modules">{module_rows}</section>
<section class="panel"><h2>Import edges <span class="accent">·</span> {edge_count} link(s)</h2>{edge_rows}</section>
</div>
<div class="stack">
<section class="panel"><h2>Source inventory</h2><p class="section-note">Workspace .rpr files · no source execution</p>{source_rows}{truncated_note}</section>
<section class="panel"><h2>Validation signals</h2>{diagnostic_rows}</section>
<section class="panel"><h2>Effect closure</h2><p>{effects}</p><p class="section-note">Observed by static analysis; not a host capability grant.</p></section>
</div>
</div>
<footer><span>REAPER PROJECT HUB · OFFLINE SNAPSHOT</span><span>Read-only inspection · no code execution</span></footer>
</main>
<script>
const search=document.getElementById("moduleSearch");
search.addEventListener("input",()=>{{
 const query=search.value.trim().toLowerCase();
 document.querySelectorAll(".module-row").forEach(row=>{{
  row.hidden=!row.dataset.search.includes(query)||!row.textContent.toLowerCase().includes(query);
 }});
}});
</script>
</body>
</html>
""".format(
        name=project_name,
        root=root,
        state=state,
        metrics=metric_cards,
        project_state=project_state,
        package_state=package_state,
        package_identity=package_identity,
        integrity=integrity,
        module_count=len(modules),
        module_rows="".join(module_rows) or '<p class="empty">No checked import graph. Add reaper.project.json to enable graph validation.</p>',
        edge_count=len(edges),
        edge_rows=edge_rows,
        source_rows=source_rows,
        truncated_note='<p class="empty">Inventory capped at 4096 source files.</p>' if summary.get("inventory_truncated") else "",
        diagnostics=diagnostic_rows,
        effects=html.escape(", ".join(project.get("effect_closure", [])) or "No effects observed."),
    )


def write_project_hub(report: dict[str, Any], output: str | Path) -> Path:
    destination = Path(output).expanduser()
    if destination.is_symlink():
        raise ValueError("Project Hub output may not be a symlink")
    destination.parent.mkdir(parents=True, exist_ok=True)
    payload = render_project_hub(report)
    descriptor, temporary_name = tempfile.mkstemp(
        prefix=".reaper-project-hub-", dir=destination.parent
    )
    try:
        with os.fdopen(descriptor, "w", encoding="utf-8", newline="\n") as stream:
            stream.write(payload)
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary_name, destination)
    except OSError:
        try:
            os.unlink(temporary_name)
        except OSError:
            pass
        raise
    return destination


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="reaper project hub",
        description="Build an offline, read-only overview of a Reaper project and its modules.",
    )
    parser.add_argument("path", nargs="?", type=Path, default=Path("."))
    parser.add_argument(
        "--json", action="store_true",
        help="emit the complete Project Hub report as JSON",
    )
    parser.add_argument(
        "--html", nargs="?", const="",
        help="write an offline HTML dashboard (default: .reaper/project-hub.html)",
    )
    args = parser.parse_args(argv)

    try:
        report = build_project_hub(args.path)
        if args.html is not None:
            output = Path(args.html) if args.html else Path(report["root"]) / ".reaper" / "project-hub.html"
            destination = write_project_hub(report, output)
            report["html"] = str(destination.resolve())
        if args.json:
            print(json.dumps(report, ensure_ascii=False, sort_keys=True))
        else:
            summary = report["summary"]
            print(f"Reaper Project Hub · {report['project']}")
            print(f"State: {report['state']}")
            print(
                f"Sources: {summary['source_files']} · "
                f"Imported modules: {summary['imported_modules']} · "
                f"Entrypoints: {summary['entrypoints']} · "
                f"Dependencies: {summary['dependencies']}"
            )
            print(
                "Project check: " + str(report["project_contract"].get("status", "not-configured"))
            )
            print("Package: " + str(report["package"].get("status", "not-configured")))
            if report.get("html"):
                print("Dashboard: " + report["html"])
            for item in report["diagnostics"]:
                print("ERROR: " + item["message"])
            if report["state"] == "unconfigured":
                print(f"INFO: add {PROJECT_MANIFEST} to activate import-graph validation")
        return 1 if report["state"] == "attention" else 0
    except (OSError, ValueError) as error:
        print(f"reaper project hub: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
