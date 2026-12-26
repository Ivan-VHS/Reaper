"""Self-contained, evidence-backed visual map for Reaper projects.

Project Atlas consumes the existing static project checker. It never executes
source, invokes a compiler, launches tests, or downloads project dependencies.
"""
from __future__ import annotations

import html
import json
import os
import re
import tempfile
from pathlib import Path, PurePosixPath
from typing import Any
from urllib.parse import quote

from .project_cli import (
    MANIFEST_SCHEMA,
    MAX_MANIFEST_BYTES,
    ProjectCheckError,
    check_project,
)
from .syntax_profiles import supported_source_extensions

STUDIO_PROJECT_SCHEMA = "reaper.studio-project.v1"
PROJECT_ATLAS_SCHEMA = "reaper.project-atlas.v1"
_STUDIO_PROJECT_ID = re.compile(r"^[a-z0-9](?:[a-z0-9._-]{0,62}[a-z0-9])?$")
_MAX_NAME_LENGTH = 96

_REPOSITORY_ATLAS_SCHEMA = "project-atlas.v1"


class ProjectAtlasError(ValueError):
    """A project could not be admitted to the Project Atlas workflow."""


def _no_duplicate_keys(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
    result: dict[str, Any] = {}
    for key, value in pairs:
        if key in result:
            raise ProjectAtlasError(f"project manifest contains duplicate key: {key}")
        result[key] = value
    return result


def _read_json_manifest(path: Path) -> dict[str, Any]:
    try:
        raw = path.read_bytes()
    except OSError as error:
        raise ProjectAtlasError(f"cannot read project manifest: {error}") from error
    if len(raw) > MAX_MANIFEST_BYTES:
        raise ProjectAtlasError(
            f"project manifest exceeds the {MAX_MANIFEST_BYTES}-byte limit"
        )
    try:
        document = json.loads(
            raw.decode("utf-8"),
            object_pairs_hook=_no_duplicate_keys,
        )
    except ProjectAtlasError:
        raise
    except (UnicodeError, json.JSONDecodeError) as error:
        raise ProjectAtlasError(f"project manifest is not valid UTF-8 JSON: {error}") from error
    if not isinstance(document, dict):
        raise ProjectAtlasError("project manifest root must be a JSON object")
    return document



def _require_text(value: Any, label: str, *, maximum: int = 1024) -> str:
    if not isinstance(value, str) or not value.strip() or len(value) > maximum:
        raise ProjectAtlasError(f"{label} must be non-empty text within {maximum} characters")
    if any(ord(char) < 32 and char not in "\t\n" for char in value):
        raise ProjectAtlasError(f"{label} contains a control character")
    return value.strip()


def _validate_repository_path(root: Path, value: Any, label: str) -> str:
    if (
        not isinstance(value, str)
        or not value
        or len(value) > 512
        or "\\" in value
        or ":" in value
        or "\x00" in value
    ):
        raise ProjectAtlasError(f"{label} must be a clean repository-relative path of at most 512 characters")
    relative = PurePosixPath(value)
    if relative.is_absolute() or any(part in {"", ".", ".."} for part in relative.parts):
        raise ProjectAtlasError(f"{label} must stay inside the repository root")
    if relative.as_posix() != value:
        raise ProjectAtlasError(f"{label} must be normalized")
    candidate = root.joinpath(*relative.parts)
    if candidate.is_symlink():
        raise ProjectAtlasError(f"{label} must not be a symbolic link")
    try:
        resolved = candidate.resolve(strict=True)
        resolved.relative_to(root)
    except (OSError, ValueError) as error:
        raise ProjectAtlasError(f"{label} does not resolve inside the repository: {value}") from error
    if not resolved.is_file():
        raise ProjectAtlasError(f"{label} must reference an existing file: {value}")
    return relative.as_posix()


def _validate_repository_atlas(
    manifest_path: Path,
) -> tuple[Path, dict[str, Any]]:
    root = manifest_path.parent.parent.resolve(strict=True)
    document = _read_json_manifest(manifest_path)
    expected = {
        "schema", "version", "repository", "summary", "flow",
        "modules", "sources", "verification", "boundaries", "ecosystem",
    }
    if set(document) != expected:
        unknown = sorted(set(document) - expected)
        missing = sorted(expected - set(document))
        detail = []
        if unknown:
            detail.append("unknown: " + ", ".join(unknown))
        if missing:
            detail.append("missing: " + ", ".join(missing))
        raise ProjectAtlasError("repository atlas manifest shape is invalid (" + "; ".join(detail) + ")")
    if document.get("schema") != _REPOSITORY_ATLAS_SCHEMA or type(document.get("version")) is not int or document["version"] != 1:
        raise ProjectAtlasError("repository atlas manifest must use project-atlas.v1 version 1")

    repository = document["repository"]
    repository_fields = {"name", "full_name", "kind", "subtitle"}
    if not isinstance(repository, dict) or set(repository) != repository_fields:
        raise ProjectAtlasError("repository atlas repository identity is malformed")
    repository = {
        key: _require_text(repository[key], "repository." + key)
        for key in sorted(repository_fields)
    }
    summary = _require_text(document["summary"], "summary", maximum=4000)

    def records(
        field: str,
        fields: set[str],
        text_fields: set[str],
        *,
        path_field: str | None = None,
        unique_field: str | None = None,
        allow_empty: bool = False,
    ) -> list[dict[str, Any]]:
        values = document[field]
        if not isinstance(values, list) or len(values) > 128 or (not allow_empty and not values):
            raise ProjectAtlasError(f"{field} must be a {'possibly empty ' if allow_empty else 'non-empty '}array of at most 128 records")
        output: list[dict[str, Any]] = []
        seen: set[str] = set()
        for index, raw in enumerate(values):
            if not isinstance(raw, dict) or set(raw) != fields:
                raise ProjectAtlasError(f"{field}[{index}] has an invalid record shape")
            item = dict(raw)
            for key in text_fields:
                item[key] = _require_text(item[key], f"{field}[{index}].{key}")
            if path_field is not None:
                item[path_field] = _validate_repository_path(root, item[path_field], f"{field}[{index}].{path_field}")
            if unique_field is not None:
                token = item[unique_field]
                if token in seen:
                    raise ProjectAtlasError(f"{field} contains duplicate {unique_field}: {token}")
                seen.add(token)
            output.append(item)
        return output

    flow = records("flow", {"label", "detail"}, {"label", "detail"}, unique_field="label")
    modules = records(
        "modules", {"id", "title", "layer", "description", "path"},
        {"id", "title", "layer", "description"}, path_field="path", unique_field="id",
    )
    sources = records(
        "sources", {"label", "path", "kind", "note"},
        {"label", "kind", "note"}, path_field="path", unique_field="path",
    )
    verification = records(
        "verification", {"label", "command", "scope"},
        {"label", "command", "scope"},
    )
    boundaries = records(
        "boundaries", {"title", "detail"}, {"title", "detail"}, unique_field="title",
    )
    ecosystem = records(
        "ecosystem", {"name", "full_name", "role"},
        {"name", "full_name", "role"}, unique_field="full_name", allow_empty=True,
    )
    architecture = {
        "schema": _REPOSITORY_ATLAS_SCHEMA,
        "version": 1,
        "root": str(root),
        "manifest": str(manifest_path.resolve()),
        "repository": repository,
        "summary": summary,
        "flow": flow,
        "modules": modules,
        "sources": sources,
        "verification": verification,
        "boundaries": boundaries,
        "ecosystem": ecosystem,
    }
    return root, architecture


def _find_repository_atlas(root: Path) -> Path | None:
    resolved_root = root.resolve()
    candidates = [resolved_root, *list(resolved_root.parents)[:12]]
    for candidate_root in candidates:
        candidate = candidate_root / "project-atlas" / "atlas.json"
        if candidate.is_file() and not candidate.is_symlink():
            try:
                return candidate.resolve(strict=True)
            except OSError:
                continue
    return None


def _repository_atlas_report(manifest_path: Path) -> tuple[Path, dict[str, Any]]:
    root, architecture = _validate_repository_atlas(manifest_path)
    repository = architecture["repository"]
    report = {
        "schema": "reaper.project-atlas-report/v1",
        "project": repository["name"],
        "project_id": repository["full_name"],
        "revision": None,
        "manifest_schema": architecture["schema"],
        "manifest": architecture["manifest"],
        "ok": True,
        "static_check": False,
        "atlas_kind": "repository",
        "architecture": architecture,
        "entrypoints": [],
        "modules": [],
        "edges": [],
        "module_count": 0,
        "project_module_count": 0,
        "total_source_bytes": 0,
        "effect_closure": [],
        "denied_effects": [],
        "graph_sha256": None,
        "errors": [],
    }
    return root, report


def _attach_repository_atlas(report: dict[str, Any], root: Path) -> None:
    manifest_path = _find_repository_atlas(root)
    if manifest_path is None:
        return
    _, architecture = _validate_repository_atlas(manifest_path)
    report["architecture"] = architecture



def _validate_studio_manifest(document: dict[str, Any]) -> dict[str, Any]:
    expected = {"schema", "project_id", "name", "revision", "entrypoint"}
    if set(document) != expected:
        unknown = sorted(set(document) - expected)
        missing = sorted(expected - set(document))
        details = []
        if unknown:
            details.append("unknown: " + ", ".join(unknown))
        if missing:
            details.append("missing: " + ", ".join(missing))
        raise ProjectAtlasError("Studio project manifest shape is invalid (" + "; ".join(details) + ")")

    project_id = document["project_id"]
    if not isinstance(project_id, str) or not _STUDIO_PROJECT_ID.fullmatch(project_id):
        raise ProjectAtlasError("Studio project_id must be 1..64 lowercase ASCII letters, digits, dots, underscores or hyphens")

    name = document["name"]
    if (
        not isinstance(name, str)
        or not name.strip()
        or len(name.strip()) > _MAX_NAME_LENGTH
        or any(ord(char) < 32 or ord(char) == 127 for char in name)
    ):
        raise ProjectAtlasError("Studio project name must contain 1..96 printable characters")

    revision = document["revision"]
    if isinstance(revision, bool) or not isinstance(revision, int) or not 1 <= revision <= 2_147_483_647:
        raise ProjectAtlasError("Studio project revision must be a positive 32-bit integer")

    entrypoint = document["entrypoint"]
    if (
        not isinstance(entrypoint, str)
        or not entrypoint
        or len(entrypoint) > 512
        or "\\" in entrypoint
        or ":" in entrypoint
        or "\x00" in entrypoint
        or "//" in entrypoint
    ):
        raise ProjectAtlasError("Studio entrypoint must be a clean project-relative path of at most 512 characters")
    relative = PurePosixPath(entrypoint)
    if relative.is_absolute() or any(part in {"", ".", ".."} for part in relative.parts):
        raise ProjectAtlasError("Studio entrypoint must stay inside the project root")
    if relative.as_posix() != entrypoint:
        raise ProjectAtlasError("Studio entrypoint path must be normalized")
    if Path(entrypoint).suffix.casefold() not in set(supported_source_extensions()):
        raise ProjectAtlasError("Studio entrypoint uses an unsupported Reaper source extension")

    return {
        "schema": MANIFEST_SCHEMA,
        "name": name.strip(),
        "entrypoints": [entrypoint],
        "policy": {"deny_effects": []},
        "limits": {},
    }


def _manifest_for_source(source_path: Path) -> dict[str, Any]:
    relative = source_path.relative_to(source_path.parent).as_posix()
    return {
        "schema": MANIFEST_SCHEMA,
        "name": source_path.parent.name or source_path.stem,
        "entrypoints": [relative],
        "policy": {"deny_effects": []},
        "limits": {},
    }


def inspect_project(project: str | os.PathLike[str]) -> tuple[Path, dict[str, Any]]:
    """Return a static report for a project, source file or repository atlas."""
    requested = Path(project).expanduser()
    try:
        resolved = requested.resolve(strict=True)
    except OSError as error:
        raise ProjectAtlasError(f"project path does not exist or cannot be resolved: {error}") from error

    if resolved.is_dir():
        project_manifest = resolved / "reaper.project.json"
        if project_manifest.is_file():
            manifest_path = project_manifest.resolve(strict=True)
        else:
            repository_manifest = _find_repository_atlas(resolved)
            if repository_manifest is not None:
                return _repository_atlas_report(repository_manifest)
            raise ProjectAtlasError(
                "project directory must contain reaper.project.json or project-atlas/atlas.json"
            )
    else:
        manifest_path = resolved

    if not manifest_path.is_file():
        raise ProjectAtlasError("Atlas input must be a project directory, manifest or source file")

    if manifest_path.name == "atlas.json" and manifest_path.parent.name == "project-atlas":
        return _repository_atlas_report(manifest_path)

    if manifest_path.suffix.casefold() in set(supported_source_extensions()):
        root = manifest_path.parent.resolve(strict=True)
        report = check_project(root, document_override=_manifest_for_source(manifest_path))
        report["manifest"] = str(manifest_path)
        report["manifest_schema"] = "single-source"
        report["project_id"] = None
        report["revision"] = None
        report["static_check"] = True
        report["atlas_kind"] = "project"
        _attach_repository_atlas(report, root)
        return root, report

    document = _read_json_manifest(manifest_path)
    schema = document.get("schema")
    if schema == MANIFEST_SCHEMA:
        report = check_project(manifest_path)
        root = manifest_path.parent.resolve(strict=True)
        report["static_check"] = True
        report["atlas_kind"] = "project"
        _attach_repository_atlas(report, root)
        return root, report

    if schema == STUDIO_PROJECT_SCHEMA:
        normalized = _validate_studio_manifest(document)
        report = check_project(manifest_path.parent, document_override=normalized)
        root = manifest_path.parent.resolve(strict=True)
        report["manifest"] = str(manifest_path)
        report["manifest_schema"] = STUDIO_PROJECT_SCHEMA
        report["project_id"] = document["project_id"]
        report["revision"] = document["revision"]
        report["project"] = document["name"].strip()
        report["static_check"] = True
        report["atlas_kind"] = "project"
        _attach_repository_atlas(report, root)
        return root, report

    raise ProjectAtlasError(
        f"unsupported project manifest schema: {schema!r}; expected "
        f"{MANIFEST_SCHEMA!r}, {STUDIO_PROJECT_SCHEMA!r} or {_REPOSITORY_ATLAS_SCHEMA!r}"
    )


def _safe_json(value: Any) -> str:
    return (
        json.dumps(value, ensure_ascii=False, sort_keys=True, separators=(",", ":"))
        .replace("<", r"\u003c")
        .replace(">", r"\u003e")
        .replace("&", r"\u0026")
        .replace("\u2028", r"\u2028")
        .replace("\u2029", r"\u2029")
    )



def _repository_link(root: str, relative_path: str, output_directory: Path) -> str:
    try:
        base = Path(root).resolve(strict=True)
        target = (base / Path(*PurePosixPath(relative_path).parts)).resolve(strict=True)
        target.relative_to(base)
        relative = os.path.relpath(target, output_directory.resolve()).replace(os.sep, "/")
    except (OSError, ValueError):
        return ""
    return html.escape(quote(relative, safe="/.-_~"), quote=True)


def _render_architecture_panel(
    architecture: dict[str, Any] | None,
    output_directory: Path,
) -> str:
    if not architecture:
        return ""
    root = str(architecture.get("root", ""))
    repository = architecture.get("repository") or {}
    flow = architecture.get("flow") or []
    modules = architecture.get("modules") or []
    sources = architecture.get("sources") or []
    verification = architecture.get("verification") or []
    boundaries = architecture.get("boundaries") or []
    ecosystem = architecture.get("ecosystem") or []

    flow_cards = "".join(
        '<div class="flow-step"><span class="step-index">' + f"{index + 1:02d}" +
        '</span><strong>' + html.escape(str(item.get("label", ""))) +
        '</strong><p>' + html.escape(str(item.get("detail", ""))) + "</p></div>"
        for index, item in enumerate(flow)
    )
    module_cards = "".join(
        '<a class="arch-module" href="' + _repository_link(root, str(item.get("path", "")), output_directory) +
        '" target="_blank" rel="noopener noreferrer"><span>' + html.escape(str(item.get("layer", ""))) +
        '</span><strong>' + html.escape(str(item.get("title", ""))) +
        '</strong><p>' + html.escape(str(item.get("description", ""))) +
        '</p><small>' + html.escape(str(item.get("path", ""))) + " ↗</small></a>"
        for item in modules
    )
    source_rows = "".join(
        '<div class="registry-row"><div><strong>' + html.escape(str(item.get("label", ""))) +
        '</strong><small>' + html.escape(str(item.get("kind", ""))) +
        ' · ' + html.escape(str(item.get("note", ""))) +
        '</small></div><a href="' + _repository_link(root, str(item.get("path", "")), output_directory) +
        '" target="_blank" rel="noopener noreferrer">' + html.escape(str(item.get("path", ""))) + " ↗</a></div>"
        for item in sources
    )
    verification_rows = "".join(
        '<div class="verify-row"><strong>' + html.escape(str(item.get("label", ""))) +
        '</strong><code>' + html.escape(str(item.get("command", ""))) +
        '</code><small>' + html.escape(str(item.get("scope", ""))) + "</small></div>"
        for item in verification
    )
    boundary_rows = "".join(
        '<div class="boundary-row"><strong>' + html.escape(str(item.get("title", ""))) +
        '</strong><p>' + html.escape(str(item.get("detail", ""))) + "</p></div>"
        for item in boundaries
    )
    ecosystem_rows = "".join(
        '<div class="ecosystem-row"><strong>' + html.escape(str(item.get("name", ""))) +
        '</strong><code>' + html.escape(str(item.get("full_name", ""))) +
        '</code><p>' + html.escape(str(item.get("role", ""))) + "</p></div>"
        for item in ecosystem
    )
    repo_name = html.escape(str(repository.get("full_name") or repository.get("name") or "Repository"))
    subtitle = html.escape(str(repository.get("subtitle") or ""))
    summary = html.escape(str(architecture.get("summary") or ""))
    return (
        '<section class="panel architecture-panel"><div class="panel-head"><div><div class="panel-title">Repository architecture spine</div>'
        '<div class="panel-kicker">' + repo_name + " · " + subtitle +
        '</div></div><span class="panel-kicker">DECLARED MAP · NOT A BUILD RESULT</span></div>'
        '<div class="panel-body"><p class="architecture-summary">' + summary + "</p>"
        '<div class="flow-strip">' + flow_cards + "</div>"
        '<div class="architecture-columns"><section><div class="subheading">SYSTEM MODULE CATALOG</div>'
        '<div class="arch-modules">' + module_cards + "</div></section>"
        '<section><div class="subheading">CANONICAL SOURCES</div>' + source_rows +
        '<div class="subheading verify-heading">VERIFICATION RECIPES · NOT EXECUTED</div>' + verification_rows +
        "</section></div>"
        '<div class="architecture-columns lower-columns"><section><div class="subheading">OWNERSHIP BOUNDARIES</div>'
        + boundary_rows + '</section><section><div class="subheading">ECOSYSTEM CONNECTIONS</div>'
        + ecosystem_rows + "</section></div></div></section>"
    )


def render_project_atlas(
    report: dict[str, Any],
    *,
    output_directory: Path | None = None,
) -> str:
    """Render a standalone HTML atlas; all user/source text is escaped."""
    data = {
        "schema": PROJECT_ATLAS_SCHEMA,
        "report": report,
    }
    encoded = _safe_json(data)
    static_check = bool(report.get("static_check", True))
    passed = bool(report.get("ok"))
    state = ("PASS" if passed else "NEEDS ATTENTION") if static_check else "INDEXED"
    state_class = ("pass" if passed else "fail") if static_check else "indexed"
    project_name = html.escape(str(report.get("project") or "Unnamed project"))
    project_id = html.escape(str(report.get("project_id") or "local project"))
    revision = report.get("revision")
    revision_label = f"r{revision}" if isinstance(revision, int) else "working tree"
    manifest_schema = html.escape(str(report.get("manifest_schema") or MANIFEST_SCHEMA))
    architecture = report.get("architecture") or None
    output_directory = (output_directory or Path.cwd()).resolve()
    architecture_html = _render_architecture_panel(architecture, output_directory)
    modules = report.get("modules") or []
    module_count = int(report.get("module_count") or 0)
    entrypoints = report.get("entrypoints") or []
    edges = report.get("edges") or []
    effects = report.get("effect_closure") or []
    errors = report.get("errors") or []
    display_modules = module_count if static_check else len((architecture or {}).get("modules") or [])
    display_edges = len(edges) if static_check else max(0, len((architecture or {}).get("flow") or []) - 1)
    module_metric_label = "Project modules" if static_check else "Architecture modules"
    edge_metric_value = str(len(edges)) if static_check else "NOT RUN"
    module_records_value = str(module_count) if static_check else "NOT RUN"
    module_panel_title = "Module inventory" if static_check else "Project module inventory"
    module_panel_subtitle = (
        "Source identity · import relation · static status"
        if static_check else
        "Not populated by a repository-only architecture manifest"
    )
    module_empty_text = (
        "No module records are available."
        if static_check else
        "Choose a .rpr source or project manifest to build the real import graph."
    )
    selected_module_empty_text = (
        "Choose a module in the graph or inventory."
        if static_check else
        "This is a repository-only map. Choose a .rpr file to inspect source modules."
    )
    graph_empty_text = (
        "No modules to display"
        if static_check else
        "Choose a .rpr source to build the project dependency graph"
    )
    edge_metric_label = "Import connections" if static_check else "Pipeline transitions"
    entry_metric_value = str(len(entrypoints)) if static_check else "—"
    byte_metric_value = format(int(report.get("total_source_bytes") or 0), ",") if static_check else "—"
    intro_text = (
        "A dual-layer map: repository architecture above, verified .rpr import relationships below."
        if static_check and architecture else
        "A source-linked map of modules, imports, entrypoints and declared effects, backed by the existing Reaper analyzer."
        if static_check else
        "A navigable repository architecture map, built from the checked-in Project Atlas manifest. Source-level dependency analysis has not been run."
    )
    header_meta = "LOCAL · STATIC ANALYSIS · OFFLINE REPORT" if static_check else "LOCAL · DECLARED ARCHITECTURE · OFFLINE REPORT"
    boundary_source_text = (
        "Analyzed using the existing Reaper module loader and static type contracts."
        if static_check else
        "Repository architecture manifest validated; source dependency analysis not run."
    )
    empty_errors_text = (
        "No static project errors were reported."
        if static_check else
        "No source diagnostics were run; the repository map manifest and its document references validated."
    )
    empty_entry_text = (
        "No entrypoints were discovered."
        if static_check else
        "No project entrypoint is declared by the repository architecture manifest."
    )

    entry_rows = "".join(
        "<tr><td><code>" + html.escape(str(item.get("entrypoint", ""))) +
        "</code></td><td><span class=\"status " + ("pass" if item.get("ok") else "fail") +
        "\">" + ("PASS" if item.get("ok") else "FAIL") + "</span></td><td>" +
        html.escape(str(item.get("module_count", 0))) + "</td><td>" +
        html.escape(", ".join(map(str, item.get("effect_closure") or [])) or "none") +
        "</td></tr>"
        for item in entrypoints
    ) or '<tr><td colspan="4" class="empty">' + html.escape(empty_entry_text) + "</td></tr>"

    module_rows = "".join(
        '<button class="module-row" type="button" data-module="' + str(index) + '">' +
        '<span class="file-kind">' + html.escape(str(item.get("kind", "module"))) + '</span>' +
        '<span class="file-name">' + html.escape(str(item.get("path", ""))) + '</span>' +
        '<span class="file-size">' + html.escape(str(item.get("size_bytes", 0))) + ' B</span>' +
        '<span class="status ' + ("pass" if item.get("ok") else "fail") + '">' +
        ("PASS" if item.get("ok") else "FAIL") + "</span></button>"
        for index, item in enumerate(modules)
    ) or '<div class="empty">' + html.escape(module_empty_text) + "</div>"

    error_rows = "".join(
        '<li><span class="error-dot"></span><span>' + html.escape(str(item)) + "</span></li>"
        for item in errors
    ) or '<li class="empty">' + html.escape(empty_errors_text) + "</li>"

    effect_pills = "".join(
        '<span class="effect-pill">' + html.escape(str(effect)) + "</span>"
        for effect in effects
    ) or '<span class="muted">' + ("No effects in the discovered closure." if static_check else "No static effect analysis was run.") + "</span>"

    return """<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="color-scheme" content="dark">
<meta name="generator" content="REAPER_PROJECT_ATLAS_V1">
<title>Project Atlas · """ + project_name + """</title>
<style>
:root{color-scheme:dark;--bg:#090a0d;--panel:#111318;--panel2:#171a21;--line:#292d37;--text:#f3f4f6;--muted:#9399a8;--gold:#e5bd62;--mint:#78d8ad;--red:#ff8585;--violet:#aaa0ff;--blue:#82b8ff}
*{box-sizing:border-box}body{margin:0;background:radial-gradient(ellipse at 82% -10%,#302719 0,transparent 34%),radial-gradient(ellipse at 5% 12%,#201c35 0,transparent 28%),var(--bg);color:var(--text);font:14px/1.5 Inter,Segoe UI,system-ui,sans-serif;min-height:100vh}
a{color:inherit}.wrap{max-width:1500px;margin:0 auto;padding:34px clamp(18px,4vw,56px) 60px}.topline{display:flex;align-items:center;justify-content:space-between;gap:16px;border-bottom:1px solid var(--line);padding-bottom:17px}.brand{display:flex;align-items:center;gap:12px;letter-spacing:.13em;font-size:11px;font-weight:800}.mark{width:34px;height:34px;border:1px solid #79633c;border-radius:10px;display:grid;place-items:center;color:var(--gold);font-size:19px;background:linear-gradient(145deg,#2a2419,#111318)}.eyebrow{color:var(--gold);font-size:10px;letter-spacing:.2em;text-transform:uppercase;font-weight:800}.topmeta{color:var(--muted);font:11px ui-monospace,monospace}
.hero{display:flex;align-items:flex-end;justify-content:space-between;gap:24px;padding:38px 0 26px}.hero h1{font-size:clamp(29px,5vw,54px);line-height:1.03;letter-spacing:-.045em;margin:9px 0 11px;font-weight:750}.hero p{color:var(--muted);max-width:760px;margin:0}.hero-state{border:1px solid var(--line);border-radius:14px;padding:12px 16px;min-width:150px;background:#111318cc}.state-dot{display:inline-block;width:7px;height:7px;border-radius:50%;background:var(--mint);margin-right:8px;box-shadow:0 0 14px currentColor}.hero-state.fail .state-dot{background:var(--red)}.hero-state.indexed .state-dot{background:var(--gold)}.hero-state strong{font-size:11px;letter-spacing:.1em}.hero-state small{display:block;color:var(--muted);font-size:10px;margin:5px 0 0 15px}
.metrics{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:10px;margin:8px 0 25px}.metric{background:linear-gradient(150deg,#171a21,#101217);border:1px solid var(--line);border-radius:14px;padding:17px 18px;min-height:100px}.metric label{display:block;color:var(--muted);font-size:10px;letter-spacing:.12em;text-transform:uppercase}.metric strong{display:block;font:600 26px/1.2 ui-monospace,monospace;margin-top:9px}.metric small{color:var(--muted);font-size:10px}
.grid{display:grid;grid-template-columns:minmax(0,1.4fr) minmax(330px,.8fr);gap:13px;align-items:start}.panel{background:linear-gradient(160deg,#15181f,#101217);border:1px solid var(--line);border-radius:16px;overflow:hidden;margin-bottom:13px}.panel-head{display:flex;align-items:center;justify-content:space-between;gap:12px;padding:15px 18px;border-bottom:1px solid var(--line)}.panel-title{font-size:11px;font-weight:800;letter-spacing:.12em;text-transform:uppercase}.panel-kicker{color:var(--muted);font-size:10px}.panel-body{padding:17px 18px}.graph{width:100%;min-height:270px;display:block;background:radial-gradient(circle at center,#1b202b 0,transparent 68%);border-radius:10px}.graph .edge{stroke:#51596d;stroke-width:1.3;opacity:.8}.graph .edge-label{fill:#8f97a8;font:9px ui-monospace,monospace}.graph .node rect{fill:#1b2029;stroke:#50596a;stroke-width:1.1}.graph .node.entry rect{stroke:var(--gold);stroke-width:1.7}.graph .node.failed rect{stroke:var(--red)}.graph .node text{fill:#f3f4f6;font:10px ui-monospace,monospace}.graph .node .kind{fill:#9ca5b8;font:8px system-ui,sans-serif;letter-spacing:.08em}.graph .node{cursor:pointer}.graph .node:focus rect,.graph .node:hover rect{stroke:var(--gold);stroke-width:2}
.legend{display:flex;gap:14px;flex-wrap:wrap;color:var(--muted);font-size:10px;margin-top:8px}.legend span:before{content:"";display:inline-block;width:7px;height:7px;border-radius:2px;background:var(--gold);margin-right:6px}.legend span:nth-child(2):before{background:var(--violet)}.legend span:nth-child(3):before{background:var(--red)}
.search{width:100%;background:#090b10;color:var(--text);border:1px solid var(--line);border-radius:9px;padding:10px 12px;font:12px inherit;outline:none;margin-bottom:12px}.search:focus{border-color:var(--gold)}.module-list{display:grid;gap:5px;max-height:380px;overflow:auto}.module-row{width:100%;display:grid;grid-template-columns:65px minmax(0,1fr) 66px 54px;align-items:center;gap:8px;text-align:left;background:#0d1015;border:1px solid transparent;border-radius:8px;color:var(--text);padding:9px 10px;cursor:pointer}.module-row:hover,.module-row[aria-pressed=true]{background:#1b1e26;border-color:#5d513a}.file-kind,.file-size{font:9px ui-monospace,monospace;color:var(--muted)}.file-name{font:11px ui-monospace,monospace;overflow-wrap:anywhere}.status{font:9px ui-monospace,monospace;border-radius:20px;padding:3px 7px;background:#1c332b;color:var(--mint);white-space:nowrap}.status.fail{background:#3a2225;color:var(--red)}.empty,.muted{color:var(--muted);font-size:11px;padding:8px 2px}
.details{display:grid;gap:12px}.detail-path{font:12px ui-monospace,monospace;overflow-wrap:anywhere;color:var(--gold)}.detail-grid{display:grid;grid-template-columns:1fr 1fr;gap:8px}.detail-cell{background:#0c0f14;border:1px solid var(--line);border-radius:9px;padding:10px}.detail-cell label{display:block;color:var(--muted);font-size:9px;letter-spacing:.1em;text-transform:uppercase}.detail-cell span{display:block;margin-top:5px;font:11px ui-monospace,monospace;overflow-wrap:anywhere}.hash{font-size:9px!important;color:#aab4c7}.table-wrap{overflow:auto}table{width:100%;border-collapse:collapse;font-size:11px}th{text-align:left;color:var(--muted);font-size:9px;letter-spacing:.1em;text-transform:uppercase;font-weight:700;padding:0 10px 10px}td{padding:11px 10px;border-top:1px solid var(--line);vertical-align:top}code{font:10px ui-monospace,monospace;color:#d8dced;overflow-wrap:anywhere}
.effects{display:flex;gap:7px;flex-wrap:wrap}.effect-pill{border:1px solid #4c426c;background:#211d31;color:#c6bdff;border-radius:20px;padding:5px 9px;font:10px ui-monospace,monospace}
.error-list{list-style:none;margin:0;padding:0;display:grid;gap:8px}.error-list li{display:flex;gap:9px;align-items:flex-start;color:#e3dfe1;font-size:11px;overflow-wrap:anywhere}.error-dot{width:6px;height:6px;border-radius:50%;background:var(--red);margin-top:6px;flex:none}
.architecture-panel{margin-bottom:15px}.architecture-summary{color:#bdc3d0;margin:0 0 15px;max-width:1100px}.flow-strip{display:grid;grid-template-columns:repeat(auto-fit,minmax(135px,1fr));gap:8px;margin:13px 0 20px}.flow-step{position:relative;border:1px solid #4b4438;background:linear-gradient(145deg,#211e19,#14161c);border-radius:10px;padding:12px;min-height:112px}.step-index{display:block;color:var(--gold);font:10px ui-monospace,monospace;margin-bottom:9px}.flow-step strong{font-size:12px}.flow-step p{margin:5px 0 0;color:var(--muted);font-size:10px}.architecture-columns{display:grid;grid-template-columns:minmax(0,1.15fr) minmax(0,.85fr);gap:20px;margin-top:16px}.arch-modules{display:grid;grid-template-columns:repeat(auto-fit,minmax(190px,1fr));gap:7px}.arch-module{display:block;text-decoration:none;border:1px solid var(--line);border-radius:9px;background:#0d1015;padding:11px}.arch-module:hover{border-color:var(--gold)}.arch-module span,.arch-module small{display:block;color:var(--muted);font-size:9px}.arch-module strong{display:block;font-size:11px;margin:4px 0}.arch-module p{color:#aab1bf;font-size:10px;margin:0 0 7px}.subheading{font-size:9px;color:var(--gold);letter-spacing:.13em;font-weight:800;margin:7px 0 9px}.registry-row,.verify-row,.boundary-row,.ecosystem-row{border-top:1px solid var(--line);padding:9px 0}.registry-row{display:flex;justify-content:space-between;gap:10px}.registry-row strong,.boundary-row strong,.ecosystem-row strong,.verify-row strong{display:block;font-size:10px}.registry-row small,.boundary-row p,.ecosystem-row p,.verify-row small{display:block;color:var(--muted);font-size:9px;margin:3px 0 0}.registry-row a{font:9px ui-monospace,monospace;color:var(--blue);text-decoration:none;white-space:nowrap}.verify-row code,.ecosystem-row code{display:block;font-size:9px;margin:5px 0;overflow-wrap:anywhere}.boundary-row p,.ecosystem-row p{font-size:10px}.verify-heading{margin-top:16px}.lower-columns{margin-top:16px}.maturity{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:8px}.maturity div{padding:11px;background:#0c0f14;border:1px solid var(--line);border-radius:9px}.maturity b{display:block;font-size:10px}.maturity small{display:block;color:var(--muted);font-size:9px;margin-top:5px}
.foot{border-top:1px solid var(--line);margin-top:24px;padding-top:14px;color:var(--muted);font-size:10px;display:flex;justify-content:space-between;gap:16px;flex-wrap:wrap}.foot strong{color:#d9c38b}
@media(max-width:950px){.grid{grid-template-columns:1fr}.architecture-columns{grid-template-columns:1fr}.hero{align-items:flex-start;flex-direction:column}.hero-state{min-width:0}.metrics{grid-template-columns:repeat(2,minmax(0,1fr))}}
@media(max-width:520px){.metrics{grid-template-columns:1fr 1fr;gap:7px}.metric{padding:12px}.metric strong{font-size:20px}.module-row{grid-template-columns:53px minmax(0,1fr) 52px}.module-row .status{display:none}.maturity{grid-template-columns:1fr}.topmeta{display:none}}
</style>
</head>
<body>
<div class="wrap">
<header class="topline"><div class="brand"><div class="mark">R</div><span>REAPER / PROJECT ATLAS</span></div><div class="topmeta">""" + header_meta + """</div></header>
<section class="hero">
<div><div class="eyebrow">PROJECT INTELLIGENCE / 01</div><h1>""" + project_name + """</h1><p>""" + intro_text + """</p></div>
<div class="hero-state """ + state_class + """><div><i class="state-dot"></i><strong>""" + state + """</strong></div><small>""" + ("STATIC PROJECT CHECK" if static_check else "REPOSITORY MANIFEST VALIDATED") + """</small></div>
</section>
<section class="metrics">
<div class="metric"><label>""" + module_metric_label + """</label><strong>""" + str(display_modules) + """</strong><small>""" + ("Project + packaged standard library" if static_check else "Declared system components") + """</small></div>
<div class="metric"><label>""" + edge_metric_label + """</label><strong>""" + str(display_edges) + """</strong><small>""" + ("Resolved module edges" if static_check else "Transitions in the declared compiler flow") + """</small></div>
<div class="metric"><label>Entrypoints</label><strong>""" + entry_metric_value + """</strong><small>""" + ("Declared project entrypoints" if static_check else "Not defined at repository-map level") + """</small></div>
<div class="metric"><label>Source footprint</label><strong>""" + byte_metric_value + """</strong><small>""" + ("Bytes in checked module closure" if static_check else "Not measured by manifest validation") + """</small></div>
</section>
""" + architecture_html + """
<div class="grid">
<main>
<section class="panel"><div class="panel-head"><div><div class="panel-title">Dependency constellation</div><div class="panel-kicker">Select a node to inspect its source evidence</div></div><span class="panel-kicker">""" + edge_metric_value + """</span></div><div class="panel-body"><svg id="dependency-graph" class="graph" role="img" aria-label="Project module dependency graph" viewBox="0 0 900 330"></svg><div class="legend"><span>Entrypoint</span><span>Module</span><span>Static check failed</span></div></div></section>
<section class="panel"><div class="panel-head"><div><div class="panel-title">""" + module_panel_title + """</div><div class="panel-kicker">""" + module_panel_subtitle + """</div></div><span class="panel-kicker">""" + module_records_value + """</span></div><div class="panel-body"><input class="search" id="module-search" type="search" placeholder="Filter by module path or effect…" aria-label="Filter modules"><div class="module-list" id="module-list">""" + module_rows + """</div></div></section>
<section class="panel"><div class="panel-head"><div class="panel-title">Entrypoint coverage</div><span class="panel-kicker">IMPORT CLOSURE</span></div><div class="panel-body table-wrap"><table><thead><tr><th>Entrypoint</th><th>Static</th><th>Modules</th><th>Effects</th></tr></thead><tbody>""" + entry_rows + """</tbody></table></div></section>
</main>
<aside>
<section class="panel"><div class="panel-head"><div class="panel-title">Selected module</div><span class="panel-kicker">INSPECTOR</span></div><div class="panel-body details" id="module-details"><div class="muted">""" + html.escape(selected_module_empty_text) + """</div></div></section>
<section class="panel"><div class="panel-head"><div class="panel-title">Effect closure</div><span class="panel-kicker">STATIC REQUIREMENTS</span></div><div class="panel-body"><div class="effects">""" + effect_pills + """</div><p class="panel-kicker" style="margin-top:12px">Denied effects: """ + html.escape(", ".join(map(str, report.get("denied_effects") or [])) or "none") + """</p></div></section>
<section class="panel"><div class="panel-head"><div class="panel-title">Verification boundary</div><span class="panel-kicker">HONEST MATURITY</span></div><div class="panel-body"><div class="maturity"><div><b>Source graph</b><small>""" + html.escape(boundary_source_text) + """</small></div><div><b>Build / compile</b><small>Not assessed by Project Atlas.</small></div><div><b>Tests / runtime</b><small>Not assessed by Project Atlas.</small></div></div></div></section>
<section class="panel"><div class="panel-head"><div class="panel-title">Project diagnostics</div><span class="panel-kicker">""" + str(len(errors)) + """ FINDINGS</span></div><div class="panel-body"><ul class="error-list">""" + error_rows + """</ul></div></section>
<section class="panel"><div class="panel-head"><div class="panel-title">Project identity</div><span class="panel-kicker">CONTRACT</span></div><div class="panel-body details"><div class="detail-grid"><div class="detail-cell"><label>Project ID</label><span>""" + project_id + """</span></div><div class="detail-cell"><label>Revision</label><span>""" + html.escape(revision_label) + """</span></div></div><div class="detail-cell"><label>Manifest schema</label><span>""" + manifest_schema + """</span></div><div class="detail-cell"><label>Graph SHA-256</label><span class="hash">""" + html.escape(str(report.get("graph_sha256") or "unavailable")) + """</span></div><div class="detail-cell"><label>Manifest / source</label><span class="hash">""" + html.escape(str(report.get("manifest") or "")) + """</span></div></div></section>
</aside>
</div>
<footer class="foot"><span><strong>REAPER PROJECT ATLAS</strong> · One project, one map, traceable evidence.</span><span>Generated locally · No source execution · No network calls</span></footer>
</div>
<script id="atlas-data" type="application/json">""" + encoded + """</script>
<script>
(function(){
"use strict";
const payload=JSON.parse(document.getElementById("atlas-data").textContent);
const report=payload.report, modules=report.modules||[], edges=report.edges||[], entrypoints=new Set((report.entrypoints||[]).map(x=>x.entrypoint));
const svg=document.getElementById("dependency-graph"), list=document.getElementById("module-list"), details=document.getElementById("module-details"), search=document.getElementById("module-search");
const NS="http://www.w3.org/2000/svg";
function node(tag,attrs,parent){const el=document.createElementNS(NS,tag);for(const [key,value] of Object.entries(attrs||{}))el.setAttribute(key,String(value));if(parent)parent.appendChild(el);return el;}
function text(parent,value,attrs){const el=node("text",attrs,parent);el.textContent=value;return el;}
function selectModule(index){
 const item=modules[index];if(!item)return;
 details.replaceChildren();
 const title=document.createElement("div");title.className="detail-path";title.textContent=item.path;details.appendChild(title);
 const grid=document.createElement("div");grid.className="detail-grid";
 for(const [label,value] of [["Kind",item.kind],["Static status",item.ok?"PASS":"FAIL"],["Size",String(item.size_bytes)+" bytes"],["Imports",String((item.imports||[]).length)]]){
  const cell=document.createElement("div");cell.className="detail-cell";
  const cap=document.createElement("label");cap.textContent=label;const val=document.createElement("span");val.textContent=value;cell.append(cap,val);grid.appendChild(cell);
 }
 details.appendChild(grid);
 const hash=document.createElement("div");hash.className="detail-cell";const label=document.createElement("label");label.textContent="Source SHA-256";const value=document.createElement("span");value.className="hash";value.textContent=item.source_sha256||"unavailable";hash.append(label,value);details.appendChild(hash);
 const effect=document.createElement("div");effect.className="detail-cell";const effectLabel=document.createElement("label");effectLabel.textContent="Local effects";const effectValue=document.createElement("span");effectValue.textContent=(item.local_effects||[]).join(", ")||"none";effect.append(effectLabel,effectValue);details.appendChild(effect);
 const imports=document.createElement("div");imports.className="detail-cell";const importsLabel=document.createElement("label");importsLabel.textContent="Imports";imports.appendChild(importsLabel);
 const importsValue=document.createElement("span");importsValue.textContent=(item.imports||[]).join("\\n")||"none";imports.appendChild(importsValue);details.appendChild(imports);
 list.querySelectorAll(".module-row").forEach((row)=>row.setAttribute("aria-pressed",row.dataset.module===String(index)?"true":"false"));
}
function renderGraph(){
 svg.replaceChildren();
 const width=900,count=modules.length;
 if(!count){text(svg,report.atlas_kind==="repository"?"Choose a .rpr source to build the project dependency graph":"No modules to display",{x:450,y:165,"text-anchor":"middle"});return;}
 const cols=Math.min(4,Math.max(1,Math.ceil(Math.sqrt(count*1.8)))),rows=Math.ceil(count/cols),height=Math.max(330,rows*82+28),cellW=width/cols,cellH=(height-28)/rows,positions=new Map();
 svg.setAttribute("viewBox","0 0 "+width+" "+height);svg.style.height=height+"px";
 modules.forEach((item,index)=>positions.set(item.path,{x:cellW*(index%cols)+cellW/2,y:25+cellH*Math.floor(index/cols)+cellH/2}));
 edges.forEach(edge=>{
  const a=positions.get(edge.from),b=positions.get(edge.to);if(!a||!b)return;
  const dx=b.x-a.x,dy=b.y-a.y;
  node("line",{x1:a.x,y1:a.y,x2:b.x,y2:b.y,class:"edge"},svg);
 });
 modules.forEach((item,index)=>{
  const p=positions.get(item.path),w=Math.min(190,cellW-18),g=node("g",{class:"node"+(entrypoints.has(item.path)?" entry":"")+(item.ok?"":" failed"),tabindex:0,role:"button","aria-label":"Inspect "+item.path},svg);
  g.appendChild(node("rect",{x:p.x-w/2,y:p.y-24,width:w,height:48,rx:9},g));
  text(g,item.path.length>27?item.path.slice(0,24)+"…":item.path,{x:p.x,y:p.y-3,"text-anchor":"middle"});
  text(g,item.kind.toUpperCase()+" · "+(item.ok?"CHECKED":"FAILED"),{x:p.x,y:p.y+13,"text-anchor":"middle",class:"kind"});
  g.addEventListener("click",()=>selectModule(index));g.addEventListener("keydown",event=>{if(event.key==="Enter"||event.key===" "){event.preventDefault();selectModule(index);}});
 });
}
function filterModules(){
 const q=search.value.trim().toLowerCase();
 list.querySelectorAll(".module-row").forEach(row=>{
  const item=modules[Number(row.dataset.module)];
  const hay=[item.path,item.kind,...(item.local_effects||[])].join(" ").toLowerCase();
  row.hidden=!hay.includes(q);
 });
}
list.querySelectorAll(".module-row").forEach(row=>row.addEventListener("click",()=>selectModule(Number(row.dataset.module))));
search.addEventListener("input",filterModules);
renderGraph();if(modules.length)selectModule(0);
})();
</script>
</body>
</html>
"""


def write_project_atlas(
    project: str | os.PathLike[str],
    output: str | os.PathLike[str] | None = None,
) -> tuple[Path, dict[str, Any]]:
    """Inspect a project and atomically write its standalone HTML atlas."""
    root, report = inspect_project(project)
    if output is None:
        destination = root / ".reaper" / "reports" / "project-atlas.html"
    else:
        destination = Path(output).expanduser()
        if not destination.is_absolute():
            destination = Path.cwd() / destination
    destination = destination.absolute()

    try:
        if destination.is_symlink():
            raise ProjectAtlasError("Atlas output must not be a symbolic link")
        destination.parent.mkdir(parents=True, exist_ok=True)
        parent = destination.parent.resolve(strict=True)
    except OSError as error:
        raise ProjectAtlasError(f"cannot prepare Atlas output directory: {error}") from error
    destination = parent / destination.name

    protected_paths = {Path(str(report.get("manifest", ""))).resolve()}
    for item in report.get("modules") or []:
        if item.get("kind") == "project":
            protected_paths.add((root / str(item.get("path", ""))).resolve())
    architecture = report.get("architecture") or {}
    architecture_root = Path(str(architecture.get("root") or root))
    for item in [*(architecture.get("modules") or []), *(architecture.get("sources") or [])]:
        protected_paths.add((architecture_root / str(item.get("path", ""))).resolve())
    if destination.resolve(strict=False) in protected_paths:
        raise ProjectAtlasError("Atlas output cannot overwrite a project manifest or source module")
    if destination.exists() and not destination.is_file():
        raise ProjectAtlasError("Atlas output path must be a regular file")
    if destination.is_symlink():
        raise ProjectAtlasError("Atlas output must not be a symbolic link")

    rendered = render_project_atlas(report, output_directory=parent)
    temporary_path: Path | None = None
    try:
        with tempfile.NamedTemporaryFile(
            mode="w",
            encoding="utf-8",
            newline="\n",
            prefix=".project-atlas-",
            suffix=".tmp",
            dir=parent,
            delete=False,
        ) as stream:
            temporary_path = Path(stream.name)
            stream.write(rendered)
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary_path, destination)
        temporary_path = None
    except OSError as error:
        raise ProjectAtlasError(f"cannot write Project Atlas: {error}") from error
    finally:
        if temporary_path is not None:
            try:
                temporary_path.unlink(missing_ok=True)
            except OSError:
                pass

    return destination, report
