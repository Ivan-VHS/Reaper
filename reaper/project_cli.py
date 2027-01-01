"""Non-executing validation for multi-file Reaper projects."""

from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
from typing import Any

from .modules import ModuleLoader
from .syntax_profiles import supported_source_extensions
from .project_atlas import write_project_atlas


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


def _read_manifest(
    manifest_path: Path,
    *,
    document_override: dict[str, Any] | None = None,
) -> tuple[Path, dict[str, Any]]:
    if document_override is None:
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
    else:
        try:
            project_root = manifest_path.expanduser().resolve(strict=True)
        except OSError as error:
            raise ProjectCheckError(f"cannot resolve project root: {error}") from error
        if not project_root.is_dir():
            raise ProjectCheckError("an in-memory project manifest requires a directory root")
        resolved_manifest = project_root / "reaper.project.json"
        document = document_override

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
    manifest_path: str | Path,
    *,
    document_override: dict[str, Any] | None = None,
) -> dict[str, Any]:
    """Statically parse and type-check every entrypoint and its import closure.

    No Reaper program is executed. Imports are confined to the project root
    and the installed Reaper standard library.
    """
    root, document = _read_manifest(Path(manifest_path), document_override=document_override)
    limits = document["_resolved_limits"]
    denied_effects = set(document["_resolved_denied_effects"])
    package_stdlib = (Path(__file__).resolve().parent / "stdlib").resolve()
    allowed_roots = (root, package_stdlib)

    entry_reports: list[dict[str, Any]] = []
    all_modules: dict[str, dict[str, Any]] = {}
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
                "ok": module["ok"],
            }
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
    graph_payload = {
        "schema": REPORT_SCHEMA,
        "entrypoints": entry_reports,
        "modules": {
            Path(filename).relative_to(root).as_posix()
            if _inside(Path(filename), root)
            else "reaper-stdlib/" + Path(filename).relative_to(package_stdlib).as_posix(): record
            for filename, record in sorted(all_modules.items())
        },
    }
    graph_sha256 = hashlib.sha256(
        json.dumps(
            graph_payload, ensure_ascii=False, sort_keys=True, separators=(",", ":")
        ).encode("utf-8")
    ).hexdigest()

    def display_path(filename: str | Path) -> tuple[str, str]:
        resolved = Path(filename).resolve()
        if _inside(resolved, root):
            return resolved.relative_to(root).as_posix(), "project"
        if _inside(resolved, package_stdlib):
            return "reaper-stdlib/" + resolved.relative_to(package_stdlib).as_posix(), "stdlib"
        return "external/" + resolved.name, "external"

    module_report: list[dict[str, Any]] = []
    graph_edges: set[tuple[str, str]] = set()
    for filename, record in sorted(all_modules.items()):
        module_path, module_kind = display_path(filename)
        imports: list[str] = []
        for imported in record["imports"]:
            imported_path, _ = display_path(imported)
            imports.append(imported_path)
            graph_edges.add((module_path, imported_path))
        module_report.append({
            "path": module_path,
            "kind": module_kind,
            "source_sha256": record["source_sha256"],
            "size_bytes": record["size_bytes"],
            "local_effects": sorted(record["local_effects"]),
            "imports": sorted(set(imports)),
            "ok": bool(record["ok"]),
        })

    edge_report = [
        {"from": source, "to": target}
        for source, target in sorted(graph_edges)
    ]
    manifest_display = (
        str((root / "reaper.project.json").resolve())
        if document_override is not None
        else str(Path(manifest_path).expanduser().resolve())
    )

    return {
        "schema": REPORT_SCHEMA,
        "project": document["_resolved_name"],
        "project_id": document.get("_resolved_project_id"),
        "revision": document.get("_resolved_revision"),
        "manifest_schema": document.get("_source_schema", MANIFEST_SCHEMA),
        "manifest": manifest_display,
        "ok": not errors,
        "entrypoints": entry_reports,
        "modules": module_report,
        "edges": edge_report,
        "module_count": module_count,
        "project_module_count": sum(1 for item in module_report if item["kind"] == "project"),
        "total_source_bytes": total_source_bytes,
        "effect_closure": effect_closure,
        "denied_effects": sorted(denied_effects),
        "graph_sha256": graph_sha256,
        "errors": errors,
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="reaper project",
        description="Inspect and validate a Reaper multi-file project without executing it.",
    )
    commands = parser.add_subparsers(dest="command", required=True)
    check = commands.add_parser(
        "check", help="parse, type-check and inspect the import closure of a project manifest"
    )
    check.add_argument("manifest", type=Path, help="path to reaper.project.json")
    check.add_argument("--json", action="store_true", help="emit a machine-readable report")
    atlas = commands.add_parser(
        "atlas", help="generate a self-contained visual map of a Reaper project"
    )
    atlas.add_argument(
        "project",
        type=Path,
        help="project directory, project-atlas/atlas.json, reaper.project.json or Studio manifest, or .rpr source",
    )
    atlas.add_argument("--output", type=Path, help="HTML output path (defaults to .reaper/reports/project-atlas.html)")
    atlas.add_argument("--json", action="store_true", help="emit the analysis report as JSON")
    args = parser.parse_args(argv)

    if args.command == "atlas":
        from .project_atlas import ProjectAtlasError, write_project_atlas
        try:
            output_path, report = write_project_atlas(args.project, args.output)
        except (ProjectAtlasError, ProjectCheckError, OSError, UnicodeError, ValueError) as error:
            payload = {"ok": False, "project": args.project.stem, "errors": [str(error)]}
            if args.json:
                print(json.dumps(payload, ensure_ascii=False, sort_keys=True))
            else:
                print(f"REAPER_PROJECT_ATLAS_V1:FAIL")
                print("ERROR: " + str(error))
            return 1
        if args.json:
            print(json.dumps({"atlas": str(output_path), "report": report}, ensure_ascii=False, sort_keys=True))
        else:
            static_check = bool(report.get("static_check", True))
            state = ("PASS" if report["ok"] else "FAIL") if static_check else "INDEXED"
            print(f"Project Atlas: {output_path}")
            if static_check:
                print(f"{report.get('project', args.project.stem)} · {report.get('module_count', 0)} module(s) · {len(report.get('entrypoints', []))} entrypoint(s)")
            else:
                architecture = report.get("architecture") or {}
                print(f"{report.get('project', args.project.stem)} · {len(architecture.get('modules', []))} architecture component(s) · {len(architecture.get('flow', []))} pipeline stage(s)")
            print(f"REAPER_PROJECT_ATLAS_V1:{state}")
        return 0 if report["ok"] else 1

    try:
        report = check_project(args.manifest)
    except ProjectCheckError as error:
        report = {
            "schema": REPORT_SCHEMA,
            "project": args.manifest.parent.name,
            "ok": False,
            "errors": [str(error)],
        }
    except (OSError, UnicodeError, ValueError) as error:
        report = {
            "schema": REPORT_SCHEMA,
            "project": args.manifest.parent.name,
            "ok": False,
            "errors": [f"{type(error).__name__}: {error}"],
        }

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
