"""Read-only workspace inventory and offline Reaper project dashboard."""

from __future__ import annotations

import argparse
import hashlib
import html
import json
import os
from pathlib import Path, PurePosixPath
import re
import sys
import tempfile
from typing import Any

WORKSPACE_FILE = "reaper.workspace.json"
WORKSPACE_SCHEMA = "reaper.workspace/v1"
REPORT_SCHEMA = "reaper.workspace-atlas/v1"

MAX_MANIFEST_BYTES = 256 * 1024
MAX_COMPONENTS = 64
MAX_ROOTS_PER_COMPONENT = 16
MAX_SCAN_FILES = 50_000
MAX_DISPLAY_FILES = 8_000
MAX_PROJECT_MANIFESTS = 128
MAX_PACKAGE_MANIFESTS = 128
MAX_FILE_HASH_BYTES = 32 * 1024 * 1024
MAX_TOTAL_HASH_BYTES = 256 * 1024 * 1024

_TRACKED_SUFFIXES = {
    ".rpr", ".py", ".pyi", ".c", ".h", ".cc", ".cpp", ".hpp",
    ".json", ".toml", ".md", ".yaml", ".yml", ".cmake", ".txt",
    ".sh", ".ps1", ".bat", ".ini", ".cfg", ".lock",
}
_IGNORED_DIRECTORIES = {
    ".git", ".hg", ".svn", ".venv", "venv", "node_modules",
    "__pycache__", ".pytest_cache", ".mypy_cache", ".ruff_cache",
    ".idea", ".vscode", "build", "dist", "target", ".reaper",
}
_COMPONENT_ID = re.compile(r"[a-z][a-z0-9-]{0,63}\Z")


class WorkspaceAtlasError(ValueError):
    """The workspace manifest or its declared composition is invalid."""


def _unique_object(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
    result: dict[str, Any] = {}
    for key, value in pairs:
        if key in result:
            raise WorkspaceAtlasError(f"duplicate JSON object key: {key}")
        result[key] = value
    return result


def _safe_relative_path(value: Any, label: str) -> str:
    if not isinstance(value, str) or not value or len(value) > 512:
        raise WorkspaceAtlasError(f"{label} must be non-empty relative path text")
    if value.startswith("/") or "\\" in value or ":" in value or "\x00" in value:
        raise WorkspaceAtlasError(f"{label} must be a portable relative path: {value!r}")
    path = PurePosixPath(value)
    if path.as_posix() != value or any(part in {"", ".", ".."} for part in path.parts):
        raise WorkspaceAtlasError(f"{label} is not a canonical relative path: {value!r}")
    return value


def _is_inside(path: Path, root: Path) -> bool:
    try:
        path.relative_to(root)
    except ValueError:
        return False
    return True


def _resolve_declared_root(workspace: Path, relative: str) -> Path:
    candidate = workspace
    for part in PurePosixPath(relative).parts:
        candidate = candidate / part
        if candidate.is_symlink():
            raise WorkspaceAtlasError(f"component root may not cross a symlink: {relative}")
    try:
        resolved = candidate.resolve(strict=True)
    except OSError as error:
        raise WorkspaceAtlasError(f"component root does not exist: {relative}") from error
    if not _is_inside(resolved, workspace) or not resolved.is_dir():
        raise WorkspaceAtlasError(f"component root must be a directory inside the workspace: {relative}")
    return resolved


def _load_workspace(workspace: Path) -> tuple[dict[str, Any], str]:
    manifest_path = workspace / WORKSPACE_FILE
    if manifest_path.is_symlink() or not manifest_path.is_file():
        raise WorkspaceAtlasError(f"missing regular {WORKSPACE_FILE} in {workspace}")
    try:
        raw = manifest_path.read_bytes()
    except OSError as error:
        raise WorkspaceAtlasError(f"cannot read {WORKSPACE_FILE}: {error}") from error
    if len(raw) > MAX_MANIFEST_BYTES:
        raise WorkspaceAtlasError(f"{WORKSPACE_FILE} exceeds the {MAX_MANIFEST_BYTES}-byte limit")
    try:
        document = json.loads(raw.decode("utf-8"), object_pairs_hook=_unique_object)
    except (UnicodeError, json.JSONDecodeError) as error:
        raise WorkspaceAtlasError(f"{WORKSPACE_FILE} must be valid UTF-8 JSON: {error}") from error
    if not isinstance(document, dict):
        raise WorkspaceAtlasError("workspace manifest root must be a JSON object")
    expected_keys = {"schema", "name", "version", "components"}
    if set(document) != expected_keys:
        missing = sorted(expected_keys - set(document))
        extra = sorted(set(document) - expected_keys)
        raise WorkspaceAtlasError(f"workspace manifest keys differ from v1 contract; missing={missing}, extra={extra}")
    if document["schema"] != WORKSPACE_SCHEMA:
        raise WorkspaceAtlasError(f"workspace schema must be {WORKSPACE_SCHEMA!r}")
    name = document["name"]
    version = document["version"]
    if not isinstance(name, str) or not name.strip() or len(name) > 128:
        raise WorkspaceAtlasError("workspace name must be non-empty text of at most 128 characters")
    if not isinstance(version, str) or not re.fullmatch(r"[0-9]+\.[0-9]+", version):
        raise WorkspaceAtlasError("workspace version must use MAJOR.MINOR format")

    raw_components = document["components"]
    if not isinstance(raw_components, list) or not 1 <= len(raw_components) <= MAX_COMPONENTS:
        raise WorkspaceAtlasError(f"components must contain between 1 and {MAX_COMPONENTS} entries")

    components: list[dict[str, Any]] = []
    identifiers: set[str] = set()
    owned_roots: list[tuple[str, str]] = []
    for index, raw_component in enumerate(raw_components):
        label = f"components[{index}]"
        if not isinstance(raw_component, dict):
            raise WorkspaceAtlasError(f"{label} must be an object")
        expected = {"id", "title", "role", "roots", "consumes"}
        if set(raw_component) != expected:
            missing = sorted(expected - set(raw_component))
            extra = sorted(set(raw_component) - expected)
            raise WorkspaceAtlasError(f"{label} keys differ from contract; missing={missing}, extra={extra}")

        identifier = raw_component["id"]
        title = raw_component["title"]
        role = raw_component["role"]
        if not isinstance(identifier, str) or not _COMPONENT_ID.fullmatch(identifier):
            raise WorkspaceAtlasError(f"{label}.id must match [a-z][a-z0-9-]{{0,63}}")
        if identifier in identifiers:
            raise WorkspaceAtlasError(f"duplicate component id: {identifier}")
        identifiers.add(identifier)
        if not isinstance(title, str) or not title.strip() or len(title) > 100:
            raise WorkspaceAtlasError(f"{label}.title must be non-empty text of at most 100 characters")
        if not isinstance(role, str) or not role.strip() or len(role) > 500:
            raise WorkspaceAtlasError(f"{label}.role must be non-empty text of at most 500 characters")

        raw_roots = raw_component["roots"]
        if not isinstance(raw_roots, list) or not 1 <= len(raw_roots) <= MAX_ROOTS_PER_COMPONENT:
            raise WorkspaceAtlasError(f"{label}.roots must contain between 1 and {MAX_ROOTS_PER_COMPONENT} paths")
        roots: list[str] = []
        for root_value in raw_roots:
            relative = _safe_relative_path(root_value, f"{label}.roots[]")
            _resolve_declared_root(workspace, relative)
            if relative in roots:
                raise WorkspaceAtlasError(f"{label}.roots contains a duplicate path: {relative}")
            for previous, previous_owner in owned_roots:
                current_parts = PurePosixPath(relative).parts
                previous_parts = PurePosixPath(previous).parts
                if current_parts[:len(previous_parts)] == previous_parts or previous_parts[:len(current_parts)] == current_parts:
                    raise WorkspaceAtlasError(
                        f"overlapping component roots {previous!r} ({previous_owner}) and {relative!r} ({identifier})"
                    )
            roots.append(relative)
            owned_roots.append((relative, identifier))

        raw_consumes = raw_component["consumes"]
        if not isinstance(raw_consumes, list) or any(not isinstance(item, str) for item in raw_consumes):
            raise WorkspaceAtlasError(f"{label}.consumes must be an array of component ids")
        if len(set(raw_consumes)) != len(raw_consumes):
            raise WorkspaceAtlasError(f"{label}.consumes must not contain duplicates")
        if identifier in raw_consumes:
            raise WorkspaceAtlasError(f"component {identifier} cannot consume itself")

        components.append({
            "id": identifier,
            "title": title.strip(),
            "role": role.strip(),
            "roots": roots,
            "consumes": list(raw_consumes),
        })

    known_ids = {item["id"] for item in components}
    for component in components:
        unknown = sorted(set(component["consumes"]) - known_ids)
        if unknown:
            raise WorkspaceAtlasError(
                f"component {component['id']} consumes unknown component(s): {', '.join(unknown)}"
            )

    dependencies = {item["id"]: item["consumes"] for item in components}
    visiting: set[str] = set()
    visited: set[str] = set()

    def visit(identifier: str) -> None:
        if identifier in visiting:
            raise WorkspaceAtlasError(f"workspace component dependency cycle contains {identifier}")
        if identifier in visited:
            return
        visiting.add(identifier)
        for dependency in dependencies[identifier]:
            visit(dependency)
        visiting.remove(identifier)
        visited.add(identifier)

    for identifier in sorted(dependencies):
        visit(identifier)

    normalized = {
        "schema": WORKSPACE_SCHEMA,
        "name": name.strip(),
        "version": version,
        "components": components,
    }
    return normalized, hashlib.sha256(raw).hexdigest()


def _hash_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        while True:
            chunk = stream.read(1024 * 1024)
            if not chunk:
                break
            digest.update(chunk)
    return digest.hexdigest()


def _component_for_path(relative: str, components: list[dict[str, Any]]) -> str:
    parts = PurePosixPath(relative).parts
    for component in components:
        for root in component["roots"]:
            root_parts = PurePosixPath(root).parts
            if parts[:len(root_parts)] == root_parts:
                return component["id"]
    return "unassigned"


def _file_kind(path: Path) -> str:
    suffix = path.suffix.lower()
    if suffix == ".rpr":
        return "Reaper source"
    if suffix in {".c", ".h", ".cc", ".cpp", ".hpp"}:
        return "Native source"
    if suffix in {".py", ".pyi"}:
        return "Tooling source"
    if suffix == ".md":
        return "Documentation"
    if suffix == ".json":
        return "Manifest / contract"
    if suffix in {".toml", ".yaml", ".yml", ".ini", ".cfg", ".cmake", ".txt", ".lock", ".sh", ".ps1", ".bat"}:
        return "Build / configuration"
    return "Source"


def _scan_files(workspace: Path, components: list[dict[str, Any]]) -> tuple[list[dict[str, Any]], list[Path], list[Path], list[str], int, int]:
    records: list[dict[str, Any]] = []
    project_manifests: list[Path] = []
    package_manifests: list[Path] = []
    warnings: list[str] = []
    total_bytes = 0
    hashed_bytes = 0
    file_count = 0
    truncated = False

    for current, directory_names, filenames in os.walk(workspace, topdown=True, followlinks=False):
        current_path = Path(current)
        directory_names[:] = [
            name for name in sorted(directory_names)
            if name not in _IGNORED_DIRECTORIES and not (current_path / name).is_symlink()
        ]
        for filename in sorted(filenames):
            path = current_path / filename
            if path.is_symlink() or not path.is_file() or path.suffix.lower() not in _TRACKED_SUFFIXES:
                continue
            if file_count >= MAX_SCAN_FILES:
                truncated = True
                break
            relative = path.relative_to(workspace).as_posix()
            try:
                size_bytes = path.stat().st_size
            except OSError as error:
                warnings.append(f"cannot inspect {relative}: {error}")
                continue

            file_count += 1
            total_bytes += size_bytes
            if filename == "reaper.project.json":
                project_manifests.append(path)
            elif filename == "reaper.package.json":
                package_manifests.append(path)

            content_digest: str | None = None
            if size_bytes <= MAX_FILE_HASH_BYTES and hashed_bytes + size_bytes <= MAX_TOTAL_HASH_BYTES:
                try:
                    content_digest = _hash_file(path)
                    hashed_bytes += size_bytes
                except OSError as error:
                    warnings.append(f"cannot hash {relative}: {error}")
            records.append({
                "path": relative,
                "component": _component_for_path(relative, components),
                "kind": _file_kind(path),
                "bytes": size_bytes,
                "sha256": content_digest,
            })
        if truncated:
            break

    if truncated:
        warnings.append(f"file scan stopped at the {MAX_SCAN_FILES}-file safety limit")
    if any(record["sha256"] is None for record in records):
        warnings.append("some files were indexed by size only because of the per-file or aggregate hash budget")
    return records, sorted(project_manifests), sorted(package_manifests), warnings, total_bytes, hashed_bytes


def _inspect_projects(workspace: Path, paths: list[Path]) -> list[dict[str, Any]]:
    from .project_cli import check_project

    reports: list[dict[str, Any]] = []
    for manifest_path in paths[:MAX_PROJECT_MANIFESTS]:
        relative = manifest_path.relative_to(workspace).as_posix()
        try:
            report = check_project(manifest_path)
            reports.append({
                "manifest": relative,
                "project": report.get("project", manifest_path.parent.name),
                "ok": bool(report.get("ok")),
                "entrypoints": [item.get("entrypoint") for item in report.get("entrypoints", [])],
                "module_count": report.get("module_count", 0),
                "total_source_bytes": report.get("total_source_bytes", 0),
                "effect_closure": report.get("effect_closure", []),
                "graph_sha256": report.get("graph_sha256"),
                "errors": report.get("errors", [])[:20],
            })
        except Exception as error:
            reports.append({
                "manifest": relative,
                "project": manifest_path.parent.name,
                "ok": False,
                "entrypoints": [],
                "module_count": 0,
                "total_source_bytes": 0,
                "effect_closure": [],
                "graph_sha256": None,
                "errors": [f"{type(error).__name__}: {error}"],
            })
    return reports


def _inspect_packages(workspace: Path, paths: list[Path]) -> list[dict[str, Any]]:
    from .package_manager import inspect_project

    reports: list[dict[str, Any]] = []
    for manifest_path in paths[:MAX_PACKAGE_MANIFESTS]:
        relative = manifest_path.relative_to(workspace).as_posix()
        try:
            package = inspect_project(manifest_path.parent)
            reports.append({
                "manifest": relative,
                "name": package.manifest["name"],
                "version": package.manifest["version"],
                "ok": True,
                "file_count": len(package.files),
                "tree_sha256": package.tree_sha256,
                "errors": [],
            })
        except Exception as error:
            reports.append({
                "manifest": relative,
                "name": manifest_path.parent.name,
                "version": None,
                "ok": False,
                "file_count": 0,
                "tree_sha256": None,
                "errors": [f"{type(error).__name__}: {error}"],
            })
    return reports


def inspect_workspace(root: str | Path) -> dict[str, Any]:
    """Create a deterministic, read-only inventory of one Reaper workspace."""
    input_path = Path(root).expanduser()
    if input_path.is_symlink():
        raise WorkspaceAtlasError("workspace root may not be a symlink")
    try:
        workspace = input_path.resolve(strict=True)
    except OSError as error:
        raise WorkspaceAtlasError(f"workspace directory does not exist: {root}") from error
    if not workspace.is_dir():
        raise WorkspaceAtlasError(f"workspace path is not a directory: {root}")

    manifest, manifest_sha256 = _load_workspace(workspace)
    records, project_paths, package_paths, warnings, total_bytes, hashed_bytes = _scan_files(
        workspace, manifest["components"]
    )

    component_stats: dict[str, dict[str, Any]] = {}
    for component in manifest["components"]:
        component_stats[component["id"]] = {
            **component,
            "file_count": 0,
            "reaper_source_count": 0,
            "source_bytes": 0,
            "_digest_entries": [],
            "_complete": True,
        }

    unassigned_files = 0
    for record in records:
        component_id = record["component"]
        if component_id == "unassigned":
            unassigned_files += 1
            continue
        stats = component_stats[component_id]
        stats["file_count"] += 1
        stats["source_bytes"] += record["bytes"]
        if record["path"].lower().endswith(".rpr"):
            stats["reaper_source_count"] += 1
        if record["sha256"] is None:
            stats["_complete"] = False
        stats["_digest_entries"].append(record)

    components: list[dict[str, Any]] = []
    for component in manifest["components"]:
        stats = component_stats[component["id"]]
        digest = hashlib.sha256()
        for record in sorted(stats["_digest_entries"], key=lambda item: item["path"]):
            digest.update(record["path"].encode("utf-8"))
            digest.update(b"\x00")
            digest.update(str(record["bytes"]).encode("ascii"))
            digest.update(b"\x00")
            digest.update((record["sha256"] or "unhashed").encode("ascii"))
            digest.update(b"\n")
        components.append({
            "id": stats["id"],
            "title": stats["title"],
            "role": stats["role"],
            "roots": stats["roots"],
            "consumes": stats["consumes"],
            "file_count": stats["file_count"],
            "reaper_source_count": stats["reaper_source_count"],
            "source_bytes": stats["source_bytes"],
            "content_sha256": digest.hexdigest() if stats["_complete"] else None,
        })

    projects = _inspect_projects(workspace, project_paths)
    packages = _inspect_packages(workspace, package_paths)
    if len(project_paths) > MAX_PROJECT_MANIFESTS:
        warnings.append(f"project validation stopped at the {MAX_PROJECT_MANIFESTS}-manifest safety limit")
    if len(package_paths) > MAX_PACKAGE_MANIFESTS:
        warnings.append(f"package validation stopped at the {MAX_PACKAGE_MANIFESTS}-manifest safety limit")
    if any(not item["ok"] for item in projects):
        warnings.append("one or more Reaper project manifests failed static validation")
    if any(not item["ok"] for item in packages):
        warnings.append("one or more Reaper package manifests failed validation")

    workspace_digest = hashlib.sha256()
    all_files_hashed = True
    for record in records:
        workspace_digest.update(record["path"].encode("utf-8"))
        workspace_digest.update(b"\x00")
        workspace_digest.update(str(record["bytes"]).encode("ascii"))
        workspace_digest.update(b"\x00")
        if record["sha256"] is None:
            all_files_hashed = False
        workspace_digest.update((record["sha256"] or "unhashed").encode("ascii"))
        workspace_digest.update(b"\n")

    summary = {
        "component_count": len(components),
        "indexed_files": len(records),
        "reaper_sources": sum(1 for item in records if item["path"].lower().endswith(".rpr")),
        "indexed_bytes": total_bytes,
        "hashed_files": sum(1 for item in records if item["sha256"] is not None),
        "unassigned_files": unassigned_files,
        "project_manifests": len(project_paths),
        "verified_projects": sum(1 for item in projects if item["ok"]),
        "package_manifests": len(package_paths),
        "verified_packages": sum(1 for item in packages if item["ok"]),
        "file_index_truncated": len(records) > MAX_DISPLAY_FILES,
    }
    failures = any(not item["ok"] for item in projects) or any(not item["ok"] for item in packages)
    return {
        "schema": REPORT_SCHEMA,
        "ok": not failures,
        "workspace": {
            "name": manifest["name"],
            "version": manifest["version"],
            "manifest": WORKSPACE_FILE,
            "manifest_sha256": manifest_sha256,
        },
        "summary": summary,
        "workspace_index_sha256": workspace_digest.hexdigest(),
        "workspace_content_sha256": workspace_digest.hexdigest() if all_files_hashed else None,
        "components": components,
        "projects": projects,
        "packages": packages,
        "files": records[:MAX_DISPLAY_FILES],
        "warnings": warnings,
    }


def _e(value: Any) -> str:
    return html.escape(str(value), quote=True)


def render_html(report: dict[str, Any]) -> str:
    """Render a single-file, offline dashboard for an Atlas report."""
    workspace = report["workspace"]
    summary = report["summary"]
    state = "CLEAN" if report["ok"] else "NEEDS ATTENTION"

    component_cards: list[str] = []
    for item in report["components"]:
        consumers = "".join(f'<span class="chip">{_e(name)}</span>' for name in item["consumes"])
        if not consumers:
            consumers = '<span class="muted">Root component</span>'
        roots = " · ".join(_e(name) for name in item["roots"])
        component_cards.append(
            f'<article class="component-card"><div class="card-top">'
            f'<span class="eyebrow">{_e(item["id"])}</span>'
            f'<span class="metric">{item["reaper_source_count"]} <small>.rpr</small></span></div>'
            f'<h3>{_e(item["title"])}</h3><p>{_e(item["role"])}</p>'
            f'<div class="stats"><span>{item["file_count"]} files</span>'
            f'<span>{item["source_bytes"]:,} bytes</span></div>'
            f'<div class="roots">{roots}</div>'
            f'<div class="consumes"><span class="muted">Consumes</span>{consumers}</div></article>'
        )

    project_cards: list[str] = []
    for item in report["projects"]:
        status = "good" if item["ok"] else "bad"
        errors = "".join(f"<li>{_e(error)}</li>" for error in item["errors"])
        error_html = f'<ul class="errors">{errors}</ul>' if errors else ""
        effects = ", ".join(item["effect_closure"]) or "no declared effects"
        project_cards.append(
            f'<article class="record-card"><div class="card-top"><strong>{_e(item["project"])}</strong>'
            f'<span class="status {status}">{"PASS" if item["ok"] else "FAIL"}</span></div>'
            f'<p class="mono">{_e(item["manifest"])}</p>'
            f'<div class="stats"><span>{item["module_count"]} modules</span>'
            f'<span>{len(item["entrypoints"])} entrypoints</span></div>'
            f'<p class="muted">Effects: {_e(effects)}</p>{error_html}</article>'
        )
    if not project_cards:
        project_cards.append('<p class="empty">No reaper.project.json manifests were found.</p>')

    package_cards: list[str] = []
    for item in report["packages"]:
        status = "good" if item["ok"] else "bad"
        detail = item["tree_sha256"] or (item["errors"][0] if item["errors"] else "No content hash")
        package_cards.append(
            f'<article class="record-card"><div class="card-top"><strong>{_e(item["name"])}</strong>'
            f'<span class="status {status}">{"VALID" if item["ok"] else "INVALID"}</span></div>'
            f'<p class="mono">{_e(item["manifest"])}</p>'
            f'<div class="stats"><span>{_e(item["version"] or "unknown version")}</span>'
            f'<span>{item["file_count"]} packaged files</span></div>'
            f'<p class="muted mono">{_e(detail)}</p></article>'
        )
    if not package_cards:
        package_cards.append('<p class="empty">No reaper.package.json manifests were found.</p>')

    file_rows: list[str] = []
    for item in report["files"]:
        digest = item["sha256"][:12] if item["sha256"] else "not hashed"
        searchable = f'{item["path"]} {item["component"]} {item["kind"]}'.casefold()
        file_rows.append(
            f'<tr data-search="{_e(searchable)}"><td class="mono">{_e(item["path"])}</td>'
            f'<td>{_e(item["component"])}</td><td>{_e(item["kind"])}</td>'
            f'<td class="num">{item["bytes"]:,}</td><td class="mono hash">{_e(digest)}</td></tr>'
        )
    if not file_rows:
        file_rows.append('<tr><td colspan="5" class="empty">No source files matched the Atlas index.</td></tr>')

    warnings = "".join(f"<li>{_e(item)}</li>" for item in report["warnings"])
    warning_html = f'<section class="notice"><h2>Attention</h2><ul>{warnings}</ul></section>' if warnings else ""
    file_note = (
        f'<p class="muted">Showing the first {len(report["files"]):,} indexed files. Totals include the complete scan.</p>'
        if summary["file_index_truncated"] else ""
    )

    page = """<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="color-scheme" content="dark">
<title>@@NAME@@ — Reaper Workspace Atlas</title>
<style>
:root { color-scheme: dark; --canvas:#101113; --panel:#191b1f; --raised:#202329; --line:#343840; --ink:#f4f2ec; --muted:#a4a7ad; --accent:#f5c542; --good:#8fd3a8; --bad:#ff8888; font-family:Inter,ui-sans-serif,system-ui,-apple-system,"Segoe UI",sans-serif; }
* { box-sizing:border-box; } body { margin:0; background:var(--canvas); color:var(--ink); }
main { width:min(1440px,calc(100% - 48px)); margin:0 auto; padding:44px 0 72px; }
header { display:flex; justify-content:space-between; align-items:flex-start; gap:24px; border-bottom:1px solid var(--line); padding-bottom:30px; }
.eyebrow { color:var(--accent); font:700 11px/1.4 ui-monospace,monospace; letter-spacing:.14em; text-transform:uppercase; }
h1 { font-size:clamp(34px,5vw,62px); line-height:.98; letter-spacing:-.055em; margin:14px 0 12px; max-width:850px; }
h2 { font-size:22px; letter-spacing:-.025em; margin:0 0 16px; } h3 { font-size:18px; letter-spacing:-.025em; margin:8px 0; }
p { color:var(--muted); line-height:1.55; } .lede { max-width:700px; margin:0; font-size:15px; }
.stamp { border:1px solid var(--line); border-radius:12px; padding:13px 16px; min-width:140px; }
.stamp strong { display:block; font:700 12px ui-monospace,monospace; color:@@STATECOLOR@@; } .stamp small { display:block; color:var(--muted); margin-top:7px; }
section { margin-top:34px; } .section-head { display:flex; justify-content:space-between; align-items:baseline; gap:20px; margin-bottom:16px; }
.section-head p { margin:0; font-size:12px; } .metrics { display:grid; grid-template-columns:repeat(4,minmax(0,1fr)); gap:12px; margin-top:24px; }
.metric-card,.component-card,.record-card,.notice { background:var(--panel); border:1px solid var(--line); border-radius:15px; }
.metric-card { padding:18px; } .metric-card strong { display:block; font-size:31px; line-height:1; letter-spacing:-.04em; }
.metric-card span { display:block; margin-top:9px; color:var(--muted); font-size:12px; }
.component-grid,.record-grid { display:grid; grid-template-columns:repeat(3,minmax(0,1fr)); gap:12px; }
.component-card,.record-card { padding:18px; min-width:0; } .card-top { display:flex; justify-content:space-between; align-items:center; gap:12px; }
.component-card p { font-size:13px; min-height:60px; margin:8px 0 16px; } .component-card .metric { color:var(--accent); font-size:23px; font-weight:750; }
.component-card .metric small { font-size:11px; } .stats { display:flex; gap:16px; flex-wrap:wrap; color:var(--ink); font-size:12px; }
.roots { margin-top:14px; color:var(--muted); font:11px/1.6 ui-monospace,monospace; overflow-wrap:anywhere; }
.consumes { display:flex; flex-wrap:wrap; align-items:center; gap:6px; margin-top:14px; }
.chip { border:1px solid #55504a; color:var(--accent); padding:4px 7px; border-radius:5px; font:10px ui-monospace,monospace; }
.muted { color:var(--muted); } .mono { font-family:ui-monospace,SFMono-Regular,Consolas,monospace; font-size:11px; }
.status { border-radius:5px; padding:4px 7px; font:700 10px ui-monospace,monospace; letter-spacing:.08em; }
.status.good { color:var(--good); background:#1d3327; } .status.bad { color:var(--bad); background:#3b2224; }
.errors { color:var(--bad); font-size:12px; line-height:1.5; padding-left:18px; }
.notice { padding:18px; border-color:#765d22; } .notice h2 { color:var(--accent); } .notice li { color:var(--muted); margin:5px 0; }
.table-wrap { border:1px solid var(--line); border-radius:14px; overflow:hidden; background:var(--panel); }
table { width:100%; border-collapse:collapse; text-align:left; font-size:12px; } th { background:var(--raised); color:var(--muted); font:700 10px ui-monospace,monospace; text-transform:uppercase; letter-spacing:.09em; }
th,td { padding:12px 14px; border-bottom:1px solid var(--line); } td { overflow-wrap:anywhere; } tbody tr:last-child td { border-bottom:0; }
.num { text-align:right; font-variant-numeric:tabular-nums; white-space:nowrap; } .hash { color:var(--muted); }
.search { width:min(360px,100%); background:var(--raised); border:1px solid var(--line); color:var(--ink); border-radius:8px; padding:10px 12px; font:inherit; }
.empty { padding:20px; color:var(--muted); } footer { margin-top:42px; border-top:1px solid var(--line); padding-top:18px; display:flex; justify-content:space-between; gap:20px; color:var(--muted); font:11px ui-monospace,monospace; }
@media(max-width:900px) { .component-grid,.record-grid { grid-template-columns:repeat(2,minmax(0,1fr)); } }
@media(max-width:640px) { main { width:min(100% - 28px,1440px); padding-top:26px; } header { display:block; } .stamp { display:inline-block; margin-top:18px; } .metrics { grid-template-columns:repeat(2,minmax(0,1fr)); } .component-grid,.record-grid { grid-template-columns:1fr; } .section-head { display:block; } .search { margin-top:12px; } .table-wrap { overflow-x:auto; } table { min-width:760px; } footer { display:block; line-height:1.8; } }
@media(prefers-reduced-motion:reduce) { *,*::before,*::after { scroll-behavior:auto!important; transition-duration:.01ms!important; } }
</style></head>
<body><main>
<header><div><div class="eyebrow">Reaper / Workspace Intelligence / v1</div>
<h1>@@NAME@@<br><span style="color:var(--accent)">Workspace Atlas</span></h1>
<p class="lede">One index for language sources, compiler surfaces, runtime, Studio, contracts and project packages. Static inspection only — source files are never executed.</p></div>
<div class="stamp"><strong>@@STATE@@</strong><small>Atlas schema v1<br>Workspace @@VERSION@@</small></div></header>
<div class="metrics">
<div class="metric-card"><strong>@@COMPONENTS@@</strong><span>connected components</span></div>
<div class="metric-card"><strong>@@RPR@@</strong><span>.rpr source modules</span></div>
<div class="metric-card"><strong>@@FILES@@</strong><span>indexed source and contract files</span></div>
<div class="metric-card"><strong>@@BYTES@@</strong><span>indexed bytes</span></div></div>
@@WARNINGS@@
<section><div class="section-head"><div><div class="eyebrow">01 / Composition</div><h2>Connected workspace</h2></div><p>Declared ownership and consumption links</p></div>
<div class="component-grid">@@COMPONENT_CARDS@@</div></section>
<section><div class="section-head"><div><div class="eyebrow">02 / Semantic integrity</div><h2>Reaper project manifests</h2></div><p>@@VERIFIED_PROJECTS@@ / @@PROJECTS@@ statically verified</p></div>
<div class="record-grid">@@PROJECT_CARDS@@</div></section>
<section><div class="section-head"><div><div class="eyebrow">03 / Delivery integrity</div><h2>Source packages</h2></div><p>@@VERIFIED_PACKAGES@@ / @@PACKAGES@@ package manifests valid</p></div>
<div class="record-grid">@@PACKAGE_CARDS@@</div></section>
<section><div class="section-head"><div><div class="eyebrow">04 / Source inventory</div><h2>Module index</h2></div><input id="file-search" class="search" type="search" placeholder="Filter by path, component or kind" aria-label="Filter source files"></div>
@@FILE_NOTE@@<div class="table-wrap"><table><thead><tr><th>Path</th><th>Component</th><th>Kind</th><th class="num">Bytes</th><th>SHA-256</th></tr></thead>
<tbody id="file-rows">@@FILE_ROWS@@</tbody></table></div></section>
<footer><span>WORKSPACE INDEX · @@DIGEST@@…</span><span>OFFLINE · READ-ONLY · NO SOURCE EXECUTION</span></footer>
</main><script>
(() => { const field=document.getElementById("file-search"); const rows=Array.from(document.querySelectorAll("#file-rows tr[data-search]")); field.addEventListener("input",()=>{const query=field.value.trim().toLocaleLowerCase();for(const row of rows)row.hidden=!row.dataset.search.includes(query);}); })();
</script></body></html>"""

    replacements = {
        "@@NAME@@": _e(workspace["name"]),
        "@@STATE@@": state,
        "@@STATECOLOR@@": "var(--good)" if report["ok"] else "var(--bad)",
        "@@VERSION@@": _e(workspace["version"]),
        "@@COMPONENTS@@": str(summary["component_count"]),
        "@@RPR@@": f'{summary["reaper_sources"]:,}',
        "@@FILES@@": f'{summary["indexed_files"]:,}',
        "@@BYTES@@": f'{summary["indexed_bytes"]:,}',
        "@@WARNINGS@@": warning_html,
        "@@COMPONENT_CARDS@@": "".join(component_cards),
        "@@VERIFIED_PROJECTS@@": str(summary["verified_projects"]),
        "@@PROJECTS@@": str(summary["project_manifests"]),
        "@@PROJECT_CARDS@@": "".join(project_cards),
        "@@VERIFIED_PACKAGES@@": str(summary["verified_packages"]),
        "@@PACKAGES@@": str(summary["package_manifests"]),
        "@@PACKAGE_CARDS@@": "".join(package_cards),
        "@@FILE_NOTE@@": file_note,
        "@@FILE_ROWS@@": "".join(file_rows),
        "@@DIGEST@@": _e(report["workspace_index_sha256"][:24]),
    }
    for marker, value in replacements.items():
        page = page.replace(marker, value)
    return page


def _atomic_write(path: Path, payload: bytes) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    if path.is_symlink():
        raise WorkspaceAtlasError(f"output file may not be a symlink: {path}")
    temporary_path: Path | None = None
    try:
        with tempfile.NamedTemporaryFile(
            mode="wb", prefix=f".{path.name}.", suffix=".tmp",
            dir=path.parent, delete=False,
        ) as stream:
            temporary_path = Path(stream.name)
            stream.write(payload)
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary_path, path)
    except Exception:
        if temporary_path is not None:
            temporary_path.unlink(missing_ok=True)
        raise


def build_workspace_atlas(root: str | Path, output: str | Path | None = None) -> dict[str, str]:
    """Write the portable JSON report and its offline HTML presentation."""
    report = inspect_workspace(root)
    workspace = Path(root).expanduser().resolve(strict=True)
    output_path = Path(output) if output is not None else Path("build/reaper-workspace-atlas")
    if not output_path.is_absolute():
        output_path = workspace / output_path
    if output_path.is_symlink():
        raise WorkspaceAtlasError("Atlas output directory may not be a symlink")
    output_path.mkdir(parents=True, exist_ok=True)

    json_payload = (json.dumps(report, ensure_ascii=False, sort_keys=True, indent=2) + "\n").encode("utf-8")
    html_payload = render_html(report).encode("utf-8")
    json_path = output_path / "atlas.json"
    html_path = output_path / "index.html"
    _atomic_write(json_path, json_payload)
    _atomic_write(html_path, html_payload)
    return {
        "output_directory": str(output_path.resolve()),
        "html": str(html_path.resolve()),
        "json": str(json_path.resolve()),
    }


def _print_summary(report: dict[str, Any]) -> None:
    summary = report["summary"]
    print(
        f'{report["workspace"]["name"]}: {summary["component_count"]} component(s), '
        f'{summary["reaper_sources"]} .rpr source(s), {summary["indexed_files"]} indexed file(s)'
    )
    print(
        f'Projects: {summary["verified_projects"]}/{summary["project_manifests"]} verified; '
        f'packages: {summary["verified_packages"]}/{summary["package_manifests"]} valid'
    )
    for warning in report["warnings"]:
        print(f"WARNING: {warning}")
    for project in report["projects"]:
        for error in project["errors"]:
            print(f'PROJECT {project["manifest"]}: {error}')
    for package in report["packages"]:
        for error in package["errors"]:
            print(f'PACKAGE {package["manifest"]}: {error}')
    print(f'REAPER_WORKSPACE_ATLAS_V1:{"PASS" if report["ok"] else "FAIL"}')


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="reaper workspace",
        description="Index connected Reaper components and build an offline workspace dashboard.",
    )
    commands = parser.add_subparsers(dest="command", required=True)
    inspect = commands.add_parser("inspect", help="inspect the workspace and print its integrity summary")
    inspect.add_argument("root", nargs="?", type=Path, default=Path("."))
    inspect.add_argument("--json", action="store_true", help="emit the complete Atlas report as JSON")
    build = commands.add_parser("build", help="write atlas.json and a self-contained HTML dashboard")
    build.add_argument("root", nargs="?", type=Path, default=Path("."))
    build.add_argument("-o", "--output", type=Path, help="output directory (default: build/reaper-workspace-atlas)")
    args = parser.parse_args(argv)

    try:
        report = inspect_workspace(args.root)
        if args.command == "inspect":
            if args.json:
                print(json.dumps(report, ensure_ascii=False, sort_keys=True, indent=2))
            else:
                _print_summary(report)
        else:
            outputs = build_workspace_atlas(args.root, args.output)
            _print_summary(report)
            print(f'HTML: {outputs["html"]}')
            print(f'JSON: {outputs["json"]}')
        return 0 if report["ok"] else 1
    except (WorkspaceAtlasError, OSError, UnicodeError, ValueError) as error:
        print(f"reaper workspace: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
