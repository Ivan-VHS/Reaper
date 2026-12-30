"""Non-executing validation for multi-file Reaper projects."""

from __future__ import annotations

import argparse
import hashlib
import html
import json
import sys
from pathlib import Path, PurePosixPath
from typing import Any

from .modules import ModuleLoader
from .syntax_profiles import supported_source_extensions


MANIFEST_SCHEMA = "reaper.project/v1"
REPORT_SCHEMA = "reaper.project-check-report/v1"
MAX_MANIFEST_BYTES = 256 * 1024
_ALLOWED_EFFECTS = {
    "console", "filesystem", "network", "clock", "native",
    "process", "device", "unsafe", "allocate", "synchronize",
}
_DEFAULT_LIMITS = {
    "max_entrypoints": 32,
    "max_modules": 256,
    "max_source_bytes": 2_000_000,
    "max_total_source_bytes": 16_000_000,
    "max_import_depth": 64,
}
_LIMIT_BOUNDS = {
    "max_entrypoints": (1, 64),
    "max_modules": (1, 512),
    "max_source_bytes": (1, 2_000_000),
    "max_total_source_bytes": (1, 64_000_000),
    "max_import_depth": (1, 64),
}


class ProjectCheckError(ValueError):
    """A project manifest or project boundary is invalid."""


def _inside(path: Path, root: Path) -> bool:
    try:
        path.relative_to(root)
    except ValueError:
        return False
    return True


class _ProjectModuleLoader(ModuleLoader):
    """A bounded loader that confines imports and charges bytes before reads."""

    def __init__(
        self,
        allowed_roots: tuple[Path, ...],
        *,
        max_depth: int,
        max_source_bytes: int,
        max_modules: int,
        max_total_source_bytes: int,
        budget_state: dict[str, Any],
    ) -> None:
        super().__init__(None, max_depth=max_depth, max_source_bytes=max_source_bytes)
        self.allowed_roots = allowed_roots
        self.max_modules = max_modules
        self.max_total_source_bytes = max_total_source_bytes
        self.budget_state = budget_state

    def _register_source(self, path: Path) -> None:
        canonical = path.resolve()
        key = str(canonical)
        seen: set[str] = self.budget_state["paths"]
        if key in seen:
            return
        if len(seen) >= self.max_modules:
            raise ProjectCheckError(
                f"project import graph exceeds the {self.max_modules}-module limit"
            )
        try:
            size_bytes = canonical.stat().st_size
        except OSError as error:
            raise ProjectCheckError(f"cannot inspect imported module {canonical}: {error}") from error
        if size_bytes > self.max_source_bytes:
            raise ProjectCheckError(
                f"module {canonical} is {size_bytes} bytes; "
                f"per-module limit is {self.max_source_bytes}"
            )
        total = self.budget_state["total_source_bytes"] + size_bytes
        if total > self.max_total_source_bytes:
            raise ProjectCheckError(
                f"project source closure exceeds the {self.max_total_source_bytes}-byte limit"
            )
        seen.add(key)
        self.budget_state["total_source_bytes"] = total

    def scan(self, entry: str, syntax: str | None = None) -> dict[str, list[str]]:
        root = Path(entry).resolve()
        if not any(_inside(root, allowed) for allowed in self.allowed_roots):
            raise ProjectCheckError(f"entrypoint escapes the project and packaged standard library: {root}")
        self._register_source(root)
        return super().scan(entry, syntax)

    def resolve(self, specifier: str, importer: str) -> Path:
        target = super().resolve(specifier, importer).resolve()
        if not any(_inside(target, root) for root in self.allowed_roots):
            raise ProjectCheckError(
                f"import escapes the project and packaged Reaper standard library: "
                f"{specifier!r} from {importer}"
            )
        self._register_source(target)
        return target


def _read_manifest(manifest_path: Path) -> tuple[Path, dict[str, Any]]:
    try:
        resolved_manifest = manifest_path.expanduser().resolve(strict=True)
        raw = resolved_manifest.read_bytes()
    except OSError as error:
        raise ProjectCheckError(f"cannot read project manifest: {error}") from error

    if not resolved_manifest.is_file():
        raise ProjectCheckError("project manifest path must name a file")
    if len(raw) > MAX_MANIFEST_BYTES:
        raise ProjectCheckError(
            f"project manifest exceeds the {MAX_MANIFEST_BYTES}-byte limit"
        )
    try:
        document = json.loads(raw.decode("utf-8"))
    except (UnicodeError, json.JSONDecodeError) as error:
        raise ProjectCheckError(f"project manifest is not valid UTF-8 JSON: {error}") from error

    if not isinstance(document, dict):
        raise ProjectCheckError("project manifest root must be a JSON object")
    allowed_keys = {"schema", "name", "entrypoints", "policy", "limits"}
    unknown = sorted(set(document) - allowed_keys)
    if unknown:
        raise ProjectCheckError(f"unknown project manifest field(s): {', '.join(unknown)}")
    if document.get("schema") != MANIFEST_SCHEMA:
        raise ProjectCheckError(f"schema must be {MANIFEST_SCHEMA!r}")

    name = document.get("name", resolved_manifest.parent.name)
    if not isinstance(name, str) or not name.strip() or len(name) > 128:
        raise ProjectCheckError("project name must be non-empty text of at most 128 characters")

    entrypoints = document.get("entrypoints")
    if not isinstance(entrypoints, list) or not entrypoints:
        raise ProjectCheckError("entrypoints must be a non-empty array")
    if len(entrypoints) > _DEFAULT_LIMITS["max_entrypoints"]:
        raise ProjectCheckError(
            f"entrypoints exceeds the default limit of {_DEFAULT_LIMITS['max_entrypoints']}"
        )

    policy = document.get("policy", {})
    if not isinstance(policy, dict) or set(policy) - {"deny_effects"}:
        raise ProjectCheckError("policy may contain only the deny_effects field")
    denied = policy.get("deny_effects", [])
    if not isinstance(denied, list) or any(not isinstance(item, str) for item in denied):
        raise ProjectCheckError("policy.deny_effects must be an array of effect names")
    if len(set(denied)) != len(denied):
        raise ProjectCheckError("policy.deny_effects must not contain duplicates")
    unknown_effects = sorted(set(denied) - _ALLOWED_EFFECTS)
    if unknown_effects:
        raise ProjectCheckError(
            f"unknown denied effect(s): {', '.join(unknown_effects)}"
        )

    limits = document.get("limits", {})
    if not isinstance(limits, dict):
        raise ProjectCheckError("limits must be a JSON object")
    unknown_limits = sorted(set(limits) - set(_DEFAULT_LIMITS))
    if unknown_limits:
        raise ProjectCheckError(f"unknown project limit(s): {', '.join(unknown_limits)}")
    resolved_limits = dict(_DEFAULT_LIMITS)
    for key, value in limits.items():
        if type(value) is not int:
            raise ProjectCheckError(f"limits.{key} must be an integer")
        minimum, maximum = _LIMIT_BOUNDS[key]
        if not minimum <= value <= maximum:
            raise ProjectCheckError(
                f"limits.{key} must be between {minimum} and {maximum}"
            )
        resolved_limits[key] = value

    if len(entrypoints) > resolved_limits["max_entrypoints"]:
        raise ProjectCheckError("entrypoints exceeds limits.max_entrypoints")

    root = resolved_manifest.parent.resolve(strict=True)
    normalized: list[str] = []
    seen: set[str] = set()
    allowed_extensions = set(supported_source_extensions())
    for entry in entrypoints:
        if not isinstance(entry, str) or not entry or "\\" in entry or "\x00" in entry:
            raise ProjectCheckError("each entrypoint must be a clean project-relative path")
        relative = PurePosixPath(entry)
        if relative.is_absolute() or any(part in {"", ".", ".."} for part in relative.parts):
            raise ProjectCheckError(f"entrypoint must stay inside the project root: {entry!r}")
        if relative.as_posix() != entry:
            raise ProjectCheckError(f"entrypoint path is not normalized: {entry!r}")
        if Path(entry).suffix.casefold() not in allowed_extensions:
            supported = ", ".join(sorted(allowed_extensions))
            raise ProjectCheckError(
                f"unsupported source extension for {entry!r}; expected one of: {supported}"
            )
        candidate = (root / Path(*relative.parts)).resolve()
        if not _inside(candidate, root):
            raise ProjectCheckError(f"entrypoint escapes the project root: {entry!r}")
        try:
            if not candidate.is_file():
                raise ProjectCheckError(f"entrypoint is not a file: {entry!r}")
        except OSError as error:
            raise ProjectCheckError(f"cannot inspect entrypoint {entry!r}: {error}") from error
        canonical = str(candidate)
        if canonical in seen:
            raise ProjectCheckError(f"duplicate project entrypoint: {entry!r}")
        seen.add(canonical)
        normalized.append(canonical)

    document["_resolved_name"] = name
    document["_resolved_entrypoints"] = normalized
    document["_resolved_limits"] = resolved_limits
    document["_resolved_denied_effects"] = sorted(denied)
    return root, document


def check_project(
    manifest_path: str | Path, *, include_modules: bool = False
) -> dict[str, Any]:
    """Statically parse and type-check every entrypoint and its import closure.

    No Reaper program is executed. Imports are confined to the project root
    and the installed Reaper standard library.
    """
    root, document = _read_manifest(Path(manifest_path))
    limits = document["_resolved_limits"]
    denied_effects = set(document["_resolved_denied_effects"])
    package_stdlib = (Path(__file__).resolve().parent / "stdlib").resolve()
    allowed_roots = (root, package_stdlib)

    entry_reports: list[dict[str, Any]] = []
    all_modules: dict[str, dict[str, Any]] = {}
    all_exports: dict[str, list[dict[str, Any]]] = {}
    errors: list[str] = []
    project_budget: dict[str, Any] = {
        "paths": set(),
        "total_source_bytes": 0,
    }

    for entrypoint in document["_resolved_entrypoints"]:
        loader = _ProjectModuleLoader(
            allowed_roots,
            max_depth=limits["max_import_depth"],
            max_source_bytes=limits["max_source_bytes"],
            max_modules=limits["max_modules"],
            max_total_source_bytes=limits["max_total_source_bytes"],
            budget_state=project_budget,
        )
        try:
            contract = loader.scan_contracts(entrypoint)
        except Exception as error:
            message = f"{Path(entrypoint).relative_to(root)}: {type(error).__name__}: {error}"
            entry_reports.append({
                "entrypoint": Path(entrypoint).relative_to(root).as_posix(),
                "ok": False,
                "error": message,
                "effect_closure": [],
                "module_count": 0,
                "graph_sha256": None,
            })
            errors.append(message)
            continue

        module_records = contract["modules"]
        entry_errors: list[str] = []
        effect_closure = sorted(set(contract["effect_closure"]))
        forbidden = sorted(denied_effects.intersection(effect_closure))
        if forbidden:
            entry_errors.append(
                f"forbidden effect(s) in import closure: {', '.join(forbidden)}"
            )

        for filename, module in module_records.items():
            path = Path(filename).resolve()
            if not any(_inside(path, allowed) for allowed in allowed_roots):
                entry_errors.append(f"module escaped allowed roots: {filename}")
                continue
            try:
                size_bytes = path.stat().st_size
            except OSError as error:
                entry_errors.append(f"cannot stat module {filename}: {error}")
                continue
            all_modules[str(path)] = {
                "source_sha256": module["source_sha256"],
                "size_bytes": size_bytes,
                "local_effects": module["local_effects"],
                "imports": module["imports"],
                "diagnostics": module["diagnostics"],
                "ok": module["ok"],
            }
            all_exports[str(path)] = module["exports"]
            for diagnostic in module["diagnostics"]:
                if diagnostic.get("severity") == "error":
                    entry_errors.append(
                        f"{Path(filename).name}:{diagnostic.get('line', 1)}:"
                        f"{diagnostic.get('column', 1)}: {diagnostic.get('message', 'type error')}"
                    )
            if not module["ok"] and not module["diagnostics"]:
                entry_errors.append(f"static analysis failed for {filename}")

        relative_entrypoint = Path(entrypoint).relative_to(root).as_posix()
        entry_ok = not entry_errors
        entry_reports.append({
            "entrypoint": relative_entrypoint,
            "ok": entry_ok,
            "error": None,
            "effect_closure": effect_closure,
            "module_count": len(module_records),
            "graph_sha256": contract["graph_sha256"],
            "errors": entry_errors,
        })
        errors.extend(f"{relative_entrypoint}: {item}" for item in entry_errors)

    module_count = len(project_budget["paths"])
    total_source_bytes = project_budget["total_source_bytes"]
    if module_count > limits["max_modules"]:
        errors.append(
            f"project import closure contains {module_count} modules; "
            f"limit is {limits['max_modules']}"
        )
    if total_source_bytes > limits["max_total_source_bytes"]:
        errors.append(
            f"project source closure contains {total_source_bytes} bytes; "
            f"limit is {limits['max_total_source_bytes']}"
        )

    effect_closure = sorted({
        effect
        for report in entry_reports
        for effect in report["effect_closure"]
    })
    display_paths: dict[str, str] = {}
    for filename in sorted(all_modules):
        path = Path(filename).resolve()
        if _inside(path, root):
            display_paths[filename] = path.relative_to(root).as_posix()
        elif _inside(path, package_stdlib):
            display_paths[filename] = (
                "reaper-stdlib/" + path.relative_to(package_stdlib).as_posix()
            )
        else:
            # The bounded loader should make this unreachable; avoid exposing
            # host-specific absolute paths in generated project artifacts.
            display_paths[filename] = "external/" + path.name

    module_summaries: list[dict[str, Any]] = []
    for filename in sorted(all_modules, key=lambda item: display_paths[item]):
        record = all_modules[filename]
        module_summaries.append({
            "path": display_paths[filename],
            "origin": (
                "project" if _inside(Path(filename).resolve(), root)
                else "standard-library"
            ),
            "source_sha256": record["source_sha256"],
            "size_bytes": record["size_bytes"],
            "local_effects": sorted(record["local_effects"]),
            "imports": sorted(
                display_paths.get(imported, "unresolved/" + Path(imported).name)
                for imported in record["imports"]
            ),
            "ok": bool(record["ok"]),
            "diagnostics": [
                {
                    "code": item.get("code"),
                    "severity": item.get("severity"),
                    "line": item.get("line"),
                    "column": item.get("column"),
                    "message": item.get("message"),
                }
                for item in record.get("diagnostics", [])
            ],
        })

    loom_payload = {
        "schema": "reaper.project-loom-graph/v1",
        "project": document["_resolved_name"],
        "entrypoints": [
            {
                "entrypoint": item["entrypoint"],
                "ok": item["ok"],
                "effect_closure": item["effect_closure"],
            }
            for item in entry_reports
        ],
        "denied_effects": sorted(denied_effects),
        "limits": document["_resolved_limits"],
        "effect_closure": effect_closure,
        "modules": module_summaries,
    }
    loom_complete = bool(entry_reports) and all(
        item.get("graph_sha256") for item in entry_reports
    )
    loom_sha256 = (
        hashlib.sha256(
            json.dumps(
                loom_payload, ensure_ascii=False, sort_keys=True, separators=(",", ":")
            ).encode("utf-8")
        ).hexdigest()
        if loom_complete else None
    )

    graph_payload = {
        "schema": REPORT_SCHEMA,
        "entrypoints": entry_reports,
        "modules": {
            (
                Path(filename).relative_to(root).as_posix()
                if _inside(Path(filename), root)
                else "reaper-stdlib/" + Path(filename).relative_to(package_stdlib).as_posix()
            ): {
                key: record[key]
                for key in ("source_sha256", "size_bytes", "local_effects", "imports", "ok")
            }
            for filename, record in sorted(all_modules.items())
        },
    }
    entrypoint_paths = set(document["_resolved_entrypoints"])

    def module_id(filename: str) -> str:
        path = Path(filename).resolve()
        if _inside(path, root):
            return path.relative_to(root).as_posix()
        return "reaper-stdlib/" + path.relative_to(package_stdlib).as_posix()

    module_nodes = []
    module_edges = set()
    for filename, record in sorted(all_modules.items()):
        path = Path(filename).resolve()
        identity = module_id(filename)
        in_project = _inside(path, root)
        module_nodes.append({
            "id": identity,
            "kind": (
                "entrypoint" if in_project and str(path) in entrypoint_paths
                else "module" if in_project else "stdlib"
            ),
            "source_sha256": record["source_sha256"],
            "size_bytes": record["size_bytes"],
            "local_effects": sorted(record["local_effects"]),
            "ok": record["ok"],
        })
        for imported in record.get("imports", []):
            module_edges.add((identity, module_id(imported)))

    module_graph = {
        "schema": "reaper.project-module-graph/v1",
        "nodes": module_nodes,
        "edges": [
            {"source": source, "target": target}
            for source, target in sorted(module_edges)
        ],
    }

    graph_sha256 = hashlib.sha256(
        json.dumps(
            graph_payload, ensure_ascii=False, sort_keys=True, separators=(",", ":")
        ).encode("utf-8")
    ).hexdigest()

    report = {
        "schema": REPORT_SCHEMA,
        "project": document["_resolved_name"],
        "manifest": str(Path(manifest_path).expanduser().resolve()),
        "ok": not errors,
        "entrypoints": entry_reports,
        "modules": graph_payload["modules"],
        "module_count": module_count,
        "total_source_bytes": total_source_bytes,
        "effect_closure": effect_closure,
        "denied_effects": sorted(denied_effects),
        "graph_sha256": graph_sha256,
        "module_graph": module_graph,
        "errors": errors,
    }
    if include_modules:
        report["modules"] = {
            (
                Path(filename).relative_to(root).as_posix()
                if _inside(Path(filename), root)
                else "reaper-stdlib/" + Path(filename).relative_to(package_stdlib).as_posix()
            ): {
                **record,
                "imports": [
                    (
                        Path(imported).relative_to(root).as_posix()
                        if _inside(Path(imported), root)
                        else "reaper-stdlib/" + Path(imported).relative_to(package_stdlib).as_posix()
                    )
                    for imported in record["imports"]
                ],
            }
            for filename, record in sorted(all_modules.items())
        }
    return report


def render_project_atlas(report: dict[str, Any]) -> str:
    """Render a deterministic, self-contained HTML map of a checked project."""
    project = html.escape(str(report.get("project", "Unnamed Reaper project")), quote=True)
    manifest = html.escape(str(report.get("manifest", "unavailable")), quote=True)
    modules = report.get("modules", [])
    if not isinstance(modules, list):
        modules = []

    entrypoints = {
        str(item.get("entrypoint"))
        for item in report.get("entrypoints", [])
        if isinstance(item, dict) and item.get("entrypoint")
    }
    anchors = {
        str(module.get("path")): "module-" + hashlib.sha256(
            str(module.get("path", "")).encode("utf-8")
        ).hexdigest()[:12]
        for module in modules
        if isinstance(module, dict)
    }

    cards: list[str] = []
    for module in modules:
        if not isinstance(module, dict):
            continue
        path = str(module.get("path", "unknown"))
        source_hash = str(module.get("source_sha256", ""))
        effects = module.get("local_effects", [])
        imports = module.get("imports", [])
        diagnostics = module.get("diagnostics", [])
        module_ok = bool(module.get("ok"))
        anchor = anchors.get(path, "")
        role = "ENTRY" if path in entrypoints else str(module.get("origin", "module")).upper()
        effect_chips = "".join(
            '<span class="chip">' + html.escape(str(effect), quote=True) + "</span>"
            for effect in effects
        ) or '<span class="quiet">PURE / NO INFERRED EFFECTS</span>'
        dependency_chips = []
        for dependency in imports:
            dependency_text = str(dependency)
            dependency_id = anchors.get(dependency_text)
            label = html.escape(dependency_text, quote=True)
            if dependency_id:
                dependency_chips.append(
                    '<a class="dependency" href="#' + dependency_id + '">' + label + "</a>"
                )
            else:
                dependency_chips.append('<span class="dependency missing">' + label + "</span>")
        dependency_html = "".join(dependency_chips) or '<span class="quiet">No imports</span>'
        diagnostic_html = "".join(
            '<li><strong>' + html.escape(str(item.get("code") or "DIAGNOSTIC"), quote=True)
            + "</strong> " + html.escape(str(item.get("message") or "Static check issue"), quote=True)
            + "</li>"
            for item in diagnostics
            if isinstance(item, dict)
        )
        status = "PARSED" if module_ok else "REVIEW"
        search_text = html.escape(
            " ".join([path, role, " ".join(str(x) for x in effects), " ".join(str(x) for x in imports)]),
            quote=True,
        )
        cards.append(
            '<article class="module-card" id="' + anchor + '" data-module data-search="' + search_text + '">'
            '<div class="module-top"><span class="role">' + html.escape(role, quote=True) + '</span>'
            '<span class="module-status ' + ("good" if module_ok else "warn") + '">' + status + "</span></div>"
            '<h3>' + html.escape(path, quote=True) + "</h3>"
            '<div class="module-meta"><span>' + str(int(module.get("size_bytes", 0))) + " bytes</span>"
            '<span>SHA-256 ' + html.escape(source_hash[:16], quote=True) + "</span></div>"
            '<div class="subhead">LOCAL EFFECTS</div><div class="chips">' + effect_chips + "</div>"
            '<div class="subhead">IMPORTS</div><div class="dependencies">' + dependency_html + "</div>"
            + ('<ul class="diagnostics">' + diagnostic_html + "</ul>" if diagnostic_html else "")
            + "</article>"
        )

    if cards:
        cards_html = "\n".join(cards)
    else:
        cards_html = (
            '<div class="empty"><strong>No module graph available.</strong>'
            '<p>Check the manifest and source paths. The report below contains the blocker.</p></div>'
        )

    errors = report.get("errors", [])
    if not isinstance(errors, list):
        errors = []
    errors_html = "".join(
        '<li>' + html.escape(str(error), quote=True) + "</li>" for error in errors
    )
    if not errors_html:
        errors_html = '<li class="quiet">No blocking static-analysis findings.</li>'

    overall_ok = bool(report.get("ok"))
    state = "COHERENT" if overall_ok else "NEEDS ATTENTION"
    state_class = "good" if overall_ok else "warn"
    graph_hash = html.escape(str(report.get("loom_sha256") or "unavailable — at least one import graph could not be scanned"), quote=True)
    effect_list = report.get("effect_closure", [])
    effects_html = "".join(
        '<span class="chip">' + html.escape(str(effect), quote=True) + "</span>"
        for effect in effect_list
    ) or '<span class="quiet">No inferred effects</span>'
    module_count = int(report.get("module_count", len(modules)) or 0)
    source_bytes = int(report.get("total_source_bytes", 0) or 0)
    entry_count = len(report.get("entrypoints", [])) if isinstance(report.get("entrypoints", []), list) else 0

    template = """<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="color-scheme" content="dark">
<title>Reaper Loom — __PROJECT__</title>
<style>
:root{color-scheme:dark;--bg:#090a0c;--panel:#131519;--panel2:#191c21;--line:#2b2f36;--ink:#f5f4ee;--muted:#a2a6ae;--yellow:#f1d52b;--green:#a7e0a0;--red:#ff9b91}
*{box-sizing:border-box}
body{margin:0;background:radial-gradient(ellipse at 12% -10%,#282713 0,transparent 37%),var(--bg);color:var(--ink);font:15px/1.55 Inter,ui-sans-serif,system-ui,-apple-system,"Segoe UI",sans-serif}
a{color:var(--yellow);text-decoration:none}a:hover{text-decoration:underline}
.shell{max-width:1440px;margin:0 auto;padding:36px clamp(18px,4vw,56px) 64px}
header{display:flex;align-items:center;justify-content:space-between;gap:24px;border-bottom:1px solid var(--line);padding-bottom:24px}
.brand{display:flex;align-items:center;gap:14px}.mark{width:42px;height:42px;border:1px solid var(--yellow);display:grid;place-items:center;color:var(--yellow);font-weight:900;font-size:21px;transform:rotate(-3deg)}
.eyebrow,.subhead,.role,.module-status,.metric-label{font:700 10px/1.3 ui-monospace,SFMono-Regular,Consolas,monospace;letter-spacing:.13em}
.eyebrow{color:var(--yellow)}h1{font-size:clamp(28px,4vw,48px);line-height:1.03;letter-spacing:-.055em;margin:6px 0 0}
.header-note{color:var(--muted);font-size:12px;text-align:right;max-width:280px}
.hero{display:grid;grid-template-columns:minmax(0,1.4fr) minmax(240px,.6fr);gap:28px;align-items:end;padding:42px 0 30px}
.hero p{max-width:720px;color:var(--muted);margin:12px 0 0}
.state{border:1px solid var(--line);border-left:3px solid var(--yellow);background:var(--panel);padding:16px 18px}
.state strong{display:block;color:var(--yellow);font:800 13px ui-monospace,SFMono-Regular,Consolas,monospace;letter-spacing:.1em}
.state.good{border-left-color:var(--green)}.state.good strong{color:var(--green)}.state.warn{border-left-color:var(--red)}.state.warn strong{color:var(--red)}
.metrics{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:10px;margin:4px 0 28px}
.metric{background:var(--panel);border:1px solid var(--line);padding:16px 18px;min-height:92px}
.metric-value{font-size:26px;font-weight:750;letter-spacing:-.04em}.metric-label{display:block;color:var(--muted);margin-top:3px}
.pipeline{display:flex;align-items:center;gap:8px;flex-wrap:wrap;padding:15px 0 25px;border-top:1px solid var(--line);border-bottom:1px solid var(--line)}
.step{border:1px solid var(--line);background:var(--panel);padding:7px 10px;font:700 10px ui-monospace,SFMono-Regular,Consolas,monospace;letter-spacing:.06em}
.arrow{color:var(--yellow);font-size:13px}
.content-head{display:flex;align-items:end;justify-content:space-between;gap:18px;margin:34px 0 14px}
h2{font-size:21px;letter-spacing:-.03em;margin:0}.muted{color:var(--muted);font-size:12px}
input{width:min(360px,100%);background:var(--panel);border:1px solid var(--line);border-radius:8px;padding:11px 13px;color:var(--ink);font:inherit;outline:none}
input:focus{border-color:var(--yellow);box-shadow:0 0 0 2px #f1d52b22}
.modules{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,330px),1fr));gap:12px}
.module-card{background:linear-gradient(155deg,var(--panel2),var(--panel));border:1px solid var(--line);border-radius:12px;padding:17px;min-width:0;scroll-margin-top:16px}
.module-card:target{border-color:var(--yellow);box-shadow:0 0 0 1px #f1d52b55}
.module-top{display:flex;justify-content:space-between;gap:12px}.role{color:var(--yellow)}.module-status{color:var(--green)}.module-status.warn{color:var(--red)}
h3{font-size:16px;line-height:1.3;overflow-wrap:anywhere;margin:12px 0 8px}
.module-meta{display:flex;gap:14px;flex-wrap:wrap;color:var(--muted);font:11px ui-monospace,SFMono-Regular,Consolas,monospace}
.subhead{color:var(--muted);margin:17px 0 7px}.chips,.dependencies{display:flex;flex-wrap:wrap;gap:6px}
.chip,.dependency{display:inline-flex;border:1px solid var(--line);border-radius:6px;padding:3px 7px;background:#0d0f12;font:11px ui-monospace,SFMono-Regular,Consolas,monospace}
.dependency{color:var(--ink);border-color:#55502b}.dependency:hover{border-color:var(--yellow);text-decoration:none}
.dependency.missing{color:var(--red);border-color:#673c3a}.quiet{color:var(--muted);font-size:12px}
.diagnostics{color:var(--red);font-size:12px;padding-left:18px;margin-bottom:0}
.issues{border:1px solid var(--line);background:var(--panel);border-radius:12px;padding:17px 20px;margin-top:20px}
.issues h2{font-size:16px}.issues ul{padding-left:20px;margin-bottom:0;color:var(--red);font-size:13px}
.fingerprint{margin-top:18px;border:1px solid var(--line);background:#0b0d10;padding:16px;border-radius:10px}
.fingerprint code{display:block;overflow-wrap:anywhere;color:var(--yellow);font:12px/1.6 ui-monospace,SFMono-Regular,Consolas,monospace;margin-top:7px}
footer{border-top:1px solid var(--line);margin-top:32px;padding-top:18px;color:var(--muted);font-size:11px;display:flex;justify-content:space-between;gap:12px;flex-wrap:wrap}
.empty{border:1px dashed var(--line);border-radius:12px;padding:25px;color:var(--muted)}
@media(max-width:760px){.hero{grid-template-columns:1fr}.metrics{grid-template-columns:repeat(2,minmax(0,1fr))}.header-note{display:none}.content-head{align-items:stretch;flex-direction:column}}
@media(prefers-reduced-motion:no-preference){.module-card{transition:border-color .15s ease,transform .15s ease}.module-card:hover{transform:translateY(-2px);border-color:#70662b}}
</style>
</head>
<body>
<main class="shell">
<header>
<div class="brand"><div class="mark">R</div><div><div class="eyebrow">REAPER · PROJECT FABRIC</div><h1>LOOM<span style="color:var(--yellow)">.</span></h1></div></div>
<div class="header-note">A connected view of source, dependencies and static evidence.<br>One project. One map. No hidden execution.</div>
</header>
<section class="hero">
<div><div class="eyebrow">PROJECT ATLAS / __ENTRY_COUNT__ ENTRYPOINTS</div><h1>__PROJECT__</h1><p>Every discovered source module, its imports, local effects and validation state — woven into one portable view.</p></div>
<div class="state __STATE_CLASS__"><strong>__STATE__</strong><span class="muted">Static project inspection · no program execution</span></div>
</section>
<section class="metrics">
<div class="metric"><div class="metric-value">__MODULE_COUNT__</div><span class="metric-label">DISCOVERED MODULES</span></div>
<div class="metric"><div class="metric-value">__ENTRY_COUNT__</div><span class="metric-label">ENTRYPOINTS</span></div>
<div class="metric"><div class="metric-value">__SOURCE_BYTES__</div><span class="metric-label">SOURCE BYTES</span></div>
<div class="metric"><div class="metric-value">__EFFECT_COUNT__</div><span class="metric-label">INFERRED EFFECTS</span></div>
</section>
<section class="pipeline" aria-label="Static validation pipeline">
<span class="step">.RPR SOURCES</span><span class="arrow">→</span><span class="step">IMPORT GRAPH</span><span class="arrow">→</span><span class="step">PARSE + TYPE CHECK</span><span class="arrow">→</span><span class="step">EFFECT GATE</span><span class="arrow">→</span><span class="step">GRAPH FINGERPRINT</span>
</section>
<div class="content-head"><div><h2>Module constellation</h2><div class="muted">Select an import reference to jump to the connected module.</div></div><input id="module-filter" type="search" placeholder="Filter modules, paths or effects" aria-label="Filter modules"></div>
<section class="modules" id="modules">__MODULE_CARDS__</section>
<section class="issues"><h2>Validation findings</h2><ul>__ERRORS__</ul></section>
<section class="issues"><h2>Effect closure</h2><div class="chips">__EFFECTS__</div></section>
<section class="fingerprint"><div class="eyebrow">INTEGRITY FINGERPRINT · SHA-256</div><code>__GRAPH_HASH__</code><div class="muted">Derived from the checked dependency graph and source evidence. It is an integrity identifier, not a signature or trust certificate.</div></section>
<footer><span>REAPER LOOM v1 · SELF-CONTAINED HTML · OFFLINE</span><span>Manifest: __MANIFEST__</span></footer>
</main>
<script>
(() => {
  const field = document.getElementById("module-filter");
  const cards = Array.from(document.querySelectorAll("[data-module]"));
  field.addEventListener("input", () => {
    const needle = field.value.trim().toLowerCase();
    for (const card of cards) {
      card.hidden = needle !== "" && !card.dataset.search.toLowerCase().includes(needle);
    }
  });
})();
</script>
</body>
</html>
"""
    replacements = {
        "__PROJECT__": project,
        "__MANIFEST__": manifest,
        "__ENTRY_COUNT__": str(entry_count),
        "__STATE_CLASS__": state_class,
        "__STATE__": state,
        "__MODULE_COUNT__": str(module_count),
        "__SOURCE_BYTES__": f"{source_bytes:,}",
        "__EFFECT_COUNT__": str(len(effect_list)),
        "__MODULE_CARDS__": cards_html,
        "__ERRORS__": errors_html,
        "__EFFECTS__": effects_html,
        "__GRAPH_HASH__": graph_hash,
    }
    for placeholder, value in replacements.items():
        template = template.replace(placeholder, value)
    return template


def main(argv: list[str] | None = None) -> int:
    arguments = sys.argv[1:] if argv is None else argv
    if arguments and arguments[0] == "atlas":
        from .project_atlas import main as atlas_main
        return atlas_main(arguments[1:])

    parser = argparse.ArgumentParser(
        prog="reaper project",
        description="Inspect, validate and visualize a Reaper multi-file project without executing it.",
    )
    commands = parser.add_subparsers(dest="command", required=True)
    check = commands.add_parser(
        "check", help="parse, type-check and inspect the import closure of a project manifest"
    )
    check.add_argument("manifest", type=Path, help="path to reaper.project.json")
    check.add_argument("--json", action="store_true", help="emit a machine-readable report")
    loom = commands.add_parser(
        "loom", help="assemble source, imports, package integrity and delivery evidence"
    )
    loom.add_argument("root", nargs="?", type=Path, default=Path("."))
    loom.add_argument("--format", choices=("json", "html"), default="json")
    loom.add_argument("-o", "--output", type=Path, help="write the report to this file")
    args = parser.parse_args(argv)

    if args.command == "loom":
        from .project_loom import (
            ProjectLoomError,
            build_project_loom,
            render_project_loom_html,
            write_project_loom,
        )

        try:
            atlas = build_project_loom(args.root)
            rendered = (
                json.dumps(atlas, ensure_ascii=False, sort_keys=True, indent=2)
                if args.format == "json"
                else render_project_loom_html(atlas)
            )
            if args.output is not None:
                destination = write_project_loom(rendered, args.output)
                print(f"REAPER_PROJECT_LOOM_V1:{atlas['state'].upper()}")
                print(f"Artifact: {destination}")
            else:
                print(rendered)
        except ProjectLoomError as error:
            print(f"reaper project loom: {error}", file=__import__("sys").stderr)
            return 2
        return 0 if atlas["ok"] else 1

    try:
        report = check_project(args.manifest)
    except ProjectCheckError as error:
        report = {
            "schema": REPORT_SCHEMA,
            "project": args.manifest.parent.name,
            "manifest": str(args.manifest.expanduser()),
            "ok": False,
            "entrypoints": [],
            "modules": [],
            "module_count": 0,
            "total_source_bytes": 0,
            "effect_closure": [],
            "errors": [str(error)],
        }
    except (OSError, UnicodeError, ValueError) as error:
        report = {
            "schema": REPORT_SCHEMA,
            "project": args.manifest.parent.name,
            "manifest": str(args.manifest.expanduser()),
            "ok": False,
            "entrypoints": [],
            "modules": [],
            "module_count": 0,
            "total_source_bytes": 0,
            "effect_closure": [],
            "errors": [f"{type(error).__name__}: {error}"],
        }

    if args.command == "loom":
        output = args.output or args.manifest.parent / "build" / "reaper-loom.html"
        output = output.expanduser()
        try:
            output.parent.mkdir(parents=True, exist_ok=True)
            temporary = output.with_name(output.name + ".tmp")
            temporary.write_text(render_project_atlas(report), encoding="utf-8", newline="\n")
            temporary.replace(output)
        except OSError as error:
            print(f"reaper project loom: cannot write {output}: {error}")
            return 2
        result = {
            "schema": "reaper.project-loom-output/v1",
            "output": str(output.resolve()),
            "ok": bool(report.get("ok")),
            "report": report,
        }
        if args.json:
            print(json.dumps(result, ensure_ascii=False, sort_keys=True))
        else:
            state = "COHERENT" if report.get("ok") else "NEEDS_ATTENTION"
            print(f"Reaper Loom: {output}")
            print(
                f"{report.get('project', args.manifest.parent.name)}: "
                f"{report.get('module_count', 0)} module(s), "
                f"{report.get('total_source_bytes', 0)} source byte(s)"
            )
            print(f"REAPER_LOOM_V1:{state}")
        return 0 if report.get("ok") else 1

    if args.json:
        print(json.dumps(report, ensure_ascii=False, sort_keys=True))
    else:
        state = "PASS" if report["ok"] else "FAIL"
        print(
            f"{report.get('project', args.manifest.parent.name)}: "
            f"{report.get('module_count', 0)} module(s), "
            f"{report.get('total_source_bytes', 0)} source byte(s)"
        )
        if report.get("effect_closure"):
            print("Effect closure: " + ", ".join(report["effect_closure"]))
        else:
            print("Effect closure: none")
        for error in report.get("errors", []):
            print("ERROR: " + error)
        print(f"REAPER_PROJECT_CHECK_V1:{state}")
    return 0 if report["ok"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
