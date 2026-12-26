"""Evidence-based completeness auditing and safe repair for Jora projects.

The quality engine repairs only deterministic generator-owned artifacts. It never
invents application behavior, executes generated source, or promotes a scaffold
to an installable application.
"""
from __future__ import annotations

import argparse
import json
import os
import re
import stat
import sys
from pathlib import Path, PurePosixPath
from typing import Any

from .jora import (
    APPLICATION_SCHEMA,
    FRAMEWORK_CATALOG_SCHEMA,
    FRAMEWORK_SET_SCHEMA,
    NEURAL_APPLICATIONS_SCHEMA,
    LOCALES,
    _COMPONENTS,
    _DEPENDENCIES,
    _render_mermaid_graph,
    _resolve_dependencies,
    _validate_generated_sources,
    list_frameworks,
    list_legacy_inventories,
    list_neural_applications,
    list_neural_backend_modules,
    resolve_frameworks,
    resolve_neural_applications,
)

QUALITY_REPORT_SCHEMA = "reaper.jora.quality-report.v1"
REQUIREMENTS_SCHEMA = "reaper.jora.requirements.v1"
MAX_REQUIREMENTS_BYTES = 1_048_576
MAX_PROJECT_FILES = 512
MAX_PROJECT_BYTES = 32 * 1024 * 1024
MAX_FILE_BYTES = 4 * 1024 * 1024
MAX_REQUIREMENTS = 512
MAX_ACCEPTANCE_PER_REQUIREMENT = 32
MAX_EVIDENCE_PATHS = 16
_COMPONENT_ID = re.compile(r"^[a-z0-9][a-z0-9._-]{0,63}$")
_REQUIREMENT_ID = re.compile(r"^[A-Z][A-Z0-9_-]{1,63}$")
_ACCEPTANCE_ID = re.compile(r"^[A-Z][A-Z0-9_-]{1,63}$")
_VERIFICATION_MODES = {
    "artifact",
    "reaper_static",
    "unit_test",
    "integration_test",
    "manual_review",
    "platform_ci",
}
_REQUIREMENT_KINDS = {
    "functional",
    "quality",
    "security",
    "platform",
    "accessibility",
    "reliability",
    "performance",
}
_PRIORITIES = {"must", "should", "could"}


class JoraQualityError(ValueError):
    """Raised when a Jora project or quality contract is unsafe or malformed."""


def _unique_object(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
    result: dict[str, Any] = {}
    for key, value in pairs:
        if key in result:
            raise JoraQualityError(f"duplicate JSON object key: {key}")
        result[key] = value
    return result


def _read_json_object(path: Path, *, max_bytes: int) -> dict[str, Any]:
    if path.is_symlink():
        raise JoraQualityError(f"refusing a symbolic link: {path}")
    try:
        metadata = path.stat()
    except OSError as error:
        raise JoraQualityError(f"cannot inspect {path}: {error}") from error
    if not stat.S_ISREG(metadata.st_mode):
        raise JoraQualityError(f"expected a regular file: {path}")
    if metadata.st_size > max_bytes:
        raise JoraQualityError(f"JSON input exceeds {max_bytes} bytes: {path}")
    try:
        value = json.loads(
            path.read_text(encoding="utf-8"),
            object_pairs_hook=_unique_object,
        )
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        raise JoraQualityError(f"cannot read JSON {path}: {error}") from error
    if not isinstance(value, dict):
        raise JoraQualityError(f"JSON root must be an object: {path}")
    return value


def _project_root(value: str | Path) -> Path:
    raw = Path(value).expanduser().absolute()
    cursor = Path(raw.anchor)
    for part in raw.parts[1:]:
        cursor = cursor / part
        if cursor.is_symlink():
            raise JoraQualityError("project path must not traverse symbolic links")
    try:
        root = raw.resolve(strict=True)
    except OSError as error:
        raise JoraQualityError(f"project directory is unavailable: {error}") from error
    if not root.is_dir():
        raise JoraQualityError("project path must be an existing directory")
    return root


def _safe_relative_path(value: Any, field: str) -> str:
    if not isinstance(value, str) or not value or len(value) > 240:
        raise JoraQualityError(f"{field} must be a non-empty relative path")
    if "\\" in value or "\x00" in value or ":" in value:
        raise JoraQualityError(f"{field} contains an unsupported path character")
    path = PurePosixPath(value)
    if path.is_absolute() or any(part in {"", ".", ".."} for part in path.parts):
        raise JoraQualityError(f"{field} must not escape the project directory")
    return path.as_posix()


def _inventory(root: Path) -> tuple[set[str], list[str]]:
    files: set[str] = set()
    unsafe: list[str] = []
    total_bytes = 0
    for current, directories, filenames in os.walk(root, topdown=True, followlinks=False):
        base = Path(current)
        retained: list[str] = []
        for name in directories:
            path = base / name
            relative = path.relative_to(root).as_posix()
            if path.is_symlink():
                unsafe.append(f"symbolic link directory: {relative}")
            elif name in {".git", ".hg", ".svn"}:
                continue
            else:
                retained.append(name)
        directories[:] = retained
        for name in filenames:
            path = base / name
            relative = path.relative_to(root).as_posix()
            try:
                metadata = path.lstat()
            except OSError as error:
                unsafe.append(f"cannot inspect {relative}: {error}")
                continue
            if stat.S_ISLNK(metadata.st_mode):
                unsafe.append(f"symbolic link file: {relative}")
                continue
            if not stat.S_ISREG(metadata.st_mode):
                unsafe.append(f"non-regular project entry: {relative}")
                continue
            if metadata.st_size > MAX_FILE_BYTES:
                unsafe.append(f"file exceeds {MAX_FILE_BYTES} bytes: {relative}")
                continue
            total_bytes += metadata.st_size
            files.add(relative)
            if len(files) > MAX_PROJECT_FILES:
                unsafe.append(f"project exceeds {MAX_PROJECT_FILES} files")
                return files, unsafe
            if total_bytes > MAX_PROJECT_BYTES:
                unsafe.append(f"project exceeds {MAX_PROJECT_BYTES} bytes")
                return files, unsafe
    return files, unsafe


def _safe_generated_text(value: Any, field: str, *, maximum: int) -> str:
    if (
        not isinstance(value, str)
        or not value
        or len(value) > maximum
        or any(ord(character) < 32 or character in {'"', "\\"} for character in value)
    ):
        raise JoraQualityError(
            f"{field} must be bounded single-line text safe for a generated Reaper string"
        )
    return value


def _validate_manifest(manifest: dict[str, Any]) -> None:
    allowed_manifest_fields = {
        "schema", "version", "id", "name", "description", "formula", "components",
        "dependency_order", "dependencies", "locales", "preferred_locale", "syntax",
        "implementation", "installable", "executable_capabilities", "limitations",
        "naming", "graphs", "frameworks", "neural_applications",
    }
    if set(manifest) != allowed_manifest_fields:
        raise JoraQualityError("application manifest has missing or unknown top-level fields")
    if (
        manifest.get("schema") != APPLICATION_SCHEMA
        or type(manifest.get("version")) is not int
        or manifest["version"] != 1
    ):
        raise JoraQualityError(f"expected application schema/version {APPLICATION_SCHEMA}/1")
    for field in ("id", "name"):
        if not isinstance(manifest.get(field), str) or not manifest[field].strip():
            raise JoraQualityError(f"application manifest has no valid {field}")
    _safe_generated_text(manifest["name"], "application name", maximum=80)
    if not isinstance(manifest.get("description"), str):
        raise JoraQualityError("application manifest has no valid description")
    formula = manifest.get("formula")
    if not isinstance(formula, dict):
        raise JoraQualityError("application manifest has no valid formula expression")
    _safe_generated_text(formula.get("expression"), "application formula", maximum=1000)
    naming = manifest.get("naming")
    if not isinstance(naming, dict):
        raise JoraQualityError("application manifest has no naming contract")
    selected_name = naming.get("selected")
    if (
        not isinstance(naming.get("version"), str)
        or not isinstance(naming.get("style"), str)
        or not isinstance(selected_name, dict)
        or not isinstance(selected_name.get("label"), str)
    ):
        raise JoraQualityError("application manifest naming contract is malformed")

    components = manifest.get("components")
    if not isinstance(components, list) or not components or len(components) > 24:
        raise JoraQualityError("application manifest components must contain 1–24 entries")
    seen: set[str] = set()
    for component in components:
        if not isinstance(component, dict):
            raise JoraQualityError("application manifest contains a malformed component")
        component_id = component.get("id")
        if not isinstance(component_id, str) or not _COMPONENT_ID.fullmatch(component_id):
            raise JoraQualityError("application manifest contains an unsafe component id")
        if component_id in seen:
            raise JoraQualityError(f"duplicate component id in manifest: {component_id}")
        seen.add(component_id)
        if component_id not in _COMPONENTS:
            raise JoraQualityError(f"component is not registered in the Reaper Jora catalogue: {component_id}")
        spec = _COMPONENTS[component_id]
        expected_unit = f"src/components/{component_id.replace('.', '_')}.rpr"
        expected_component = {
            "id": component_id,
            "name": spec["name"],
            "version": spec["version"],
            "domain": spec["domain"],
            "summary": spec["summary"],
            "provides": list(spec["provides"]),
            "consumes": list(spec.get("consumes", [])),
            "requires": list(spec["requires"]),
            "maturity": spec["maturity"],
            "generated_unit": expected_unit,
        }
        if component != expected_component:
            raise JoraQualityError(
                f"component {component_id} does not match the canonical Jora catalogue contract"
            )
        _safe_generated_text(component["maturity"], f"component {component_id} maturity", maximum=64)

    locales = manifest.get("locales")
    if not isinstance(locales, list) or not locales or len(locales) > 8:
        raise JoraQualityError("application manifest contains an unsupported locale set")
    if any(not isinstance(locale, str) or locale not in LOCALES for locale in locales):
        raise JoraQualityError("application manifest contains an unsupported locale set")
    if len(set(locales)) != len(locales):
        raise JoraQualityError("application manifest contains duplicate locales")

    graphs = manifest.get("graphs")
    if (
        not isinstance(graphs, dict)
        or not isinstance(graphs.get("schema"), str)
        or not isinstance(graphs.get("objective"), str)
        or not isinstance(graphs.get("selected"), str)
        or not isinstance(graphs.get("variants"), list)
        or not 1 <= len(graphs["variants"]) <= 6
    ):
        raise JoraQualityError("application manifest has no valid graph variants")
    graph_ids: set[str] = set()
    for graph in graphs["variants"]:
        if not isinstance(graph, dict):
            raise JoraQualityError("application manifest contains a malformed graph variant")
        graph_id = graph.get("id")
        if not isinstance(graph_id, str) or not graph_id or graph_id in graph_ids:
            raise JoraQualityError("application manifest contains an invalid or duplicate graph id")
        graph_ids.add(graph_id)
        if not all(isinstance(graph.get(key), str) for key in ("label", "signature")):
            raise JoraQualityError(f"graph {graph_id} is missing its label or signature")
        if any(any(ord(character) < 32 for character in graph[key]) for key in ("label", "signature")):
            raise JoraQualityError(f"graph {graph_id} contains control characters")
        nodes = graph.get("nodes")
        edges = graph.get("edges")
        metrics = graph.get("metrics")
        if not isinstance(nodes, list) or not isinstance(edges, list) or not isinstance(metrics, dict):
            raise JoraQualityError(f"graph {graph_id} has malformed nodes, edges or metrics")
        objective_score = metrics.get("objective_score")
        if not isinstance(objective_score, (int, float)) or isinstance(objective_score, bool):
            raise JoraQualityError(f"graph {graph_id} has no numeric objective score")
        for node in nodes:
            if not isinstance(node, dict) or not all(
                isinstance(node.get(key), str) for key in ("id", "label", "maturity")
            ):
                raise JoraQualityError(f"graph {graph_id} contains a malformed node")
            if any(any(ord(character) < 32 for character in node[key]) for key in ("label", "maturity")):
                raise JoraQualityError(f"graph {graph_id} contains node control characters")
        for edge in edges:
            if not isinstance(edge, dict) or not all(
                isinstance(edge.get(key), str) for key in ("from", "to", "relation")
            ):
                raise JoraQualityError(f"graph {graph_id} contains a malformed edge")
    if graphs["selected"] not in graph_ids:
        raise JoraQualityError("selected graph id does not resolve to a graph variant")

    dependencies = manifest.get("dependencies")
    dependency_order = manifest.get("dependency_order")
    if not isinstance(dependencies, list) or not isinstance(dependency_order, list):
        raise JoraQualityError("application manifest dependencies and dependency_order must be arrays")
    for dependency in dependencies:
        if (
            not isinstance(dependency, dict)
            or not isinstance(dependency.get("id"), str)
            or not isinstance(dependency.get("version"), str)
        ):
            raise JoraQualityError("application manifest contains a malformed dependency")
    if any(not isinstance(item, str) for item in dependency_order):
        raise JoraQualityError("application manifest dependency_order must contain strings")
    if not isinstance(manifest.get("installable"), bool):
        raise JoraQualityError("application manifest installable state must be boolean")
    if (
        not isinstance(manifest.get("executable_capabilities"), list)
        or any(not isinstance(item, str) or not item for item in manifest["executable_capabilities"])
    ):
        raise JoraQualityError("application manifest executable_capabilities must be an array of non-empty strings")
    if (
        not isinstance(manifest.get("limitations"), list)
        or any(not isinstance(item, str) for item in manifest["limitations"])
    ):
        raise JoraQualityError("application manifest limitations must be an array of strings")
    implementation = manifest.get("implementation")
    syntax = manifest.get("syntax")
    if (
        not isinstance(implementation, dict)
        or implementation.get("canonical_language") != "reaper"
        or not isinstance(implementation.get("targets"), list)
        or not isinstance(implementation.get("runtime"), str)
        or not isinstance(implementation.get("maturity"), str)
        or not isinstance(syntax, dict)
        or syntax.get("mode") != "flow"
        or syntax.get("status") != "implemented"
    ):
        raise JoraQualityError("application manifest implementation or syntax contract is malformed")

    expected_component_ids = [item["id"] for item in components]
    formula = manifest["formula"]
    component_names = [_COMPONENTS[item]["name"] for item in expected_component_ids]
    expected_expression = " + ".join(component_names) + " → " + manifest["name"]
    if (
        formula.get("components") != expected_component_ids
        or formula.get("result") != manifest["name"]
        or formula.get("expression") != expected_expression
    ):
        raise JoraQualityError("application formula does not match the canonical component selection")

    expected_dependency_order = _resolve_dependencies(expected_component_ids)
    dependency_order = manifest["dependency_order"]
    if dependency_order != expected_dependency_order:
        raise JoraQualityError("application dependency_order does not match the canonical dependency graph")
    expected_dependencies = []
    for dependency_id in expected_dependency_order:
        if dependency_id in _DEPENDENCIES:
            spec = _DEPENDENCIES[dependency_id]
            expected_dependencies.append({
                "id": dependency_id,
                "version": spec["version"],
                "maturity": spec["maturity"],
                "requires": list(spec["requires"]),
            })
    if manifest["dependencies"] != expected_dependencies:
        raise JoraQualityError("application dependencies do not match the canonical dependency catalogue")

    expected_frameworks = resolve_frameworks(expected_component_ids)
    if manifest["frameworks"] != expected_frameworks:
        raise JoraQualityError("application frameworks do not match the canonical Jora framework closure")

    expected_neural_applications = resolve_neural_applications(expected_component_ids)
    if manifest["neural_applications"] != expected_neural_applications:
        raise JoraQualityError(
            "application neural_applications do not match the canonical Jora integration catalogue"
        )


def _json_text(value: Any, *, sort_keys: bool = True) -> str:
    return json.dumps(
        value,
        ensure_ascii=False,
        indent=2,
        sort_keys=sort_keys,
        allow_nan=False,
    ) + "\n"


def _expected_artifacts(manifest: dict[str, Any]) -> dict[str, str]:
    """Reconstruct only files owned by the deterministic Jora scaffold generator."""
    components = manifest["components"]
    locales = manifest["locales"]
    graphs = manifest["graphs"]
    frameworks = manifest["frameworks"]
    neural_applications = manifest["neural_applications"]
    component_names = [item["name"] for item in components]
    framework_names = " + ".join(item["name"] for item in frameworks)
    result: dict[str, str] = {}

    result["src/main.rpr"] = (
        f'emit "Jora application: {manifest["name"]}"\n'
        f'emit "Composed from: {manifest["formula"]["expression"]}"\n'
        f'emit "Framework closure: {framework_names}"\n'
        'emit "Scaffold only: capability packs require implementation."\n'
    )
    for component in components:
        component_id = component["id"]
        source_name = component_id.replace(".", "_") + ".rpr"
        result[f"src/components/{source_name}"] = (
            f'emit "Jora component contract: {component_id}"\n'
            f'emit "Maturity: {component["maturity"]}"\n'
        )

    for locale in locales:
        payload = {
            "schema": "reaper.jora.locale.v1",
            "locale": locale,
            **LOCALES[locale],
            "app_name": manifest["name"],
            "component_names": component_names,
        }
        result[f"locales/{locale}.json"] = _json_text(payload)

    result["jora.graphs.json"] = _json_text(graphs)
    framework_payload = {
        "schema": FRAMEWORK_SET_SCHEMA,
        "catalog_schema": FRAMEWORK_CATALOG_SCHEMA,
        "available": list_frameworks(),
        "selected": frameworks,
        "legacy_compatibility": list_legacy_inventories(),
    }
    result["jora.frameworks.json"] = _json_text(framework_payload)
    neural_apps_payload = {
        "schema": NEURAL_APPLICATIONS_SCHEMA,
        "available": list_neural_applications(),
        "selected": neural_applications,
        "backend_modules": list_neural_backend_modules(),
    }
    result["jora.neural-apps.json"] = _json_text(neural_apps_payload)

    for index, graph in enumerate(graphs["variants"], start=1):
        result[f"graphs/variant-{index:02d}.mmd"] = _render_mermaid_graph(graph)

    selected_graph = next(
        (item for item in graphs["variants"] if item.get("id") == graphs.get("selected")),
        None,
    )
    if selected_graph is None:
        raise JoraQualityError("selected graph id does not resolve to a graph variant")
    lock = {
        "schema": "reaper.jora.lock.v1",
        "application_id": manifest["id"],
        "component_versions": {
            item["id"]: item["version"] for item in components
        },
        "dependency_versions": {
            item["id"]: item["version"] for item in manifest["dependencies"]
        },
        "dependency_order": manifest["dependency_order"],
        "naming_version": manifest["naming"]["version"],
        "name_style": manifest["naming"]["style"],
        "naming_label": manifest["naming"]["selected"]["label"],
        "graph_set": graphs["schema"],
        "graph_objective": graphs["objective"],
        "selected_graph": graphs["selected"],
        "selected_graph_score": selected_graph["metrics"]["objective_score"],
        "graph_signatures": [item["signature"] for item in graphs["variants"]],
        "framework_ids": [item["id"] for item in frameworks],
        "framework_versions": {item["id"]: item["version"] for item in frameworks},
        "neural_application_ids": [item["id"] for item in neural_applications],
        "generator": "Reaper Jora 2.2",
    }
    result["jora.lock.json"] = _json_text(lock, sort_keys=False)

    result["README.md"] = (
        f"# {manifest['name']}\n\n"
        f"Jora formula: {manifest['formula']['expression']}\n\n"
        f"{manifest['description']}\n\n"
        "## Project contents\n\n"
        "- src/main.rpr: Reaper entry-point scaffold.\n"
        "- src/components/: one contract stub per selected component.\n"
        "- locales/: generated EN/RU/UK/MOST interface dictionaries.\n"
        "- jora.app.json: versioned application manifest.\n"
        "- jora.lock.json: resolved component, dependency, naming and graph versions.\n"
        "- jora.graphs.json: reproducible graph variants, nodes, typed edges and compatibility metrics.\n"
        "- jora.frameworks.json: canonical six-family registry plus the selected framework closure.\n"
        "- jora.neural-apps.json: Content Foundry/Kontexa integration records and selected application bindings.\n"
        "- graphs/variant-*.mmd: readable Mermaid diagrams for each graph alternative.\n\n"
        "## Maturity\n\n"
        "This directory is a reproducible scaffold, not an installable application. "
        "The selected feature packs and final framework families remain contract/specification-only. "
        "Neural providers, model artifacts, storage, translation and media host adapters need separate "
        "implementations and explicit grants. No source was executed.\n"
    )
    return result

def _load_requirements(
    root: Path,
    supplied: str | Path | None,
    *,
    component_ids: set[str],
) -> dict[str, Any] | None:
    candidate = Path(supplied).expanduser() if supplied is not None else root / "jora.requirements.json"
    if supplied is None and not candidate.exists() and not candidate.is_symlink():
        return None
    requirements = _read_json_object(candidate, max_bytes=MAX_REQUIREMENTS_BYTES)
    if requirements.get("schema") != REQUIREMENTS_SCHEMA:
        raise JoraQualityError(f"expected requirements schema {REQUIREMENTS_SCHEMA}")
    if type(requirements.get("version")) is not int or requirements["version"] != 1:
        raise JoraQualityError("unsupported Jora requirements version")
    if set(requirements) - {"schema", "version", "requirements"}:
        raise JoraQualityError("requirements contract contains unknown top-level fields")
    items = requirements.get("requirements")
    if not isinstance(items, list) or len(items) > MAX_REQUIREMENTS:
        raise JoraQualityError(f"requirements must be an array of at most {MAX_REQUIREMENTS} items")
    requirement_ids: set[str] = set()
    for item in items:
        if not isinstance(item, dict):
            raise JoraQualityError("each requirement must be an object")
        allowed_requirement_fields = {
            "id", "title", "kind", "priority", "component_ids", "acceptance_criteria",
        }
        if set(item) - allowed_requirement_fields:
            raise JoraQualityError("requirement contains unknown fields")
        requirement_id = item.get("id")
        if not isinstance(requirement_id, str) or not _REQUIREMENT_ID.fullmatch(requirement_id):
            raise JoraQualityError("requirement id must use the stable uppercase identifier format")
        if requirement_id in requirement_ids:
            raise JoraQualityError(f"duplicate requirement id: {requirement_id}")
        requirement_ids.add(requirement_id)
        if not isinstance(item.get("title"), str) or not item["title"].strip() or len(item["title"]) > 240:
            raise JoraQualityError(f"{requirement_id} requires a title of at most 240 characters")
        if item.get("kind") not in _REQUIREMENT_KINDS:
            raise JoraQualityError(f"{requirement_id} has an unsupported requirement kind")
        if item.get("priority") not in _PRIORITIES:
            raise JoraQualityError(f"{requirement_id} has an unsupported priority")
        linked_components = item.get("component_ids", [])
        if (
            not isinstance(linked_components, list)
            or len(linked_components) > 24
            or any(
                not isinstance(component_id, str) or not _COMPONENT_ID.fullmatch(component_id)
                for component_id in linked_components
            )
            or len(set(linked_components)) != len(linked_components)
            or not set(linked_components).issubset(component_ids)
        ):
            raise JoraQualityError(f"{requirement_id} has invalid or unknown component_ids")
        criteria = item.get("acceptance_criteria")
        if (
            not isinstance(criteria, list)
            or not criteria
            or len(criteria) > MAX_ACCEPTANCE_PER_REQUIREMENT
        ):
            raise JoraQualityError(
                f"{requirement_id} must have 1–{MAX_ACCEPTANCE_PER_REQUIREMENT} acceptance criteria"
            )
        criterion_ids: set[str] = set()
        for criterion in criteria:
            if not isinstance(criterion, dict):
                raise JoraQualityError(f"{requirement_id} contains a malformed acceptance criterion")
            allowed_criterion_fields = {"id", "description", "verification", "evidence_paths"}
            if set(criterion) - allowed_criterion_fields:
                raise JoraQualityError(f"{requirement_id} acceptance criterion contains unknown fields")
            criterion_id = criterion.get("id")
            if not isinstance(criterion_id, str) or not _ACCEPTANCE_ID.fullmatch(criterion_id):
                raise JoraQualityError(f"{requirement_id} has an invalid acceptance criterion id")
            if criterion_id in criterion_ids:
                raise JoraQualityError(f"{requirement_id} has duplicate criterion id {criterion_id}")
            criterion_ids.add(criterion_id)
            if (
                not isinstance(criterion.get("description"), str)
                or not criterion["description"].strip()
                or len(criterion["description"]) > 1000
            ):
                raise JoraQualityError(
                    f"{requirement_id}/{criterion_id} requires a description of at most 1000 characters"
                )
            if criterion.get("verification") not in _VERIFICATION_MODES:
                raise JoraQualityError(f"{requirement_id}/{criterion_id} has an unsupported verification mode")
            paths = criterion.get("evidence_paths", [])
            if not isinstance(paths, list) or len(paths) > MAX_EVIDENCE_PATHS:
                raise JoraQualityError(f"{requirement_id}/{criterion_id} has too many evidence paths")
            normalized_paths = [
                _safe_relative_path(path, f"{requirement_id}/{criterion_id} evidence path")
                for path in paths
            ]
            if len(set(normalized_paths)) != len(normalized_paths):
                raise JoraQualityError(f"{requirement_id}/{criterion_id} has duplicate evidence paths")
            criterion["evidence_paths"] = normalized_paths
    return requirements


def _requirements_report(
    root: Path,
    files: set[str],
    requirements: dict[str, Any] | None,
    static_check: dict[str, Any],
) -> dict[str, Any]:
    if requirements is None:
        return {"status": "not_supplied", "requirements": [], "summary": {
            "total": 0, "verified": 0, "unverified": 0, "missing": 0,
        }}
    rows: list[dict[str, Any]] = []
    totals = {"total": 0, "verified": 0, "unverified": 0, "missing": 0}
    for requirement in requirements["requirements"]:
        criterion_rows: list[dict[str, Any]] = []
        for criterion in requirement["acceptance_criteria"]:
            totals["total"] += 1
            paths = criterion["evidence_paths"]
            present = [path for path in paths if path in files]
            missing = [path for path in paths if path not in files]
            mode = criterion["verification"]
            if mode == "artifact":
                status = "verified" if paths and not missing else "missing"
            elif mode == "reaper_static":
                status = (
                    "verified" if static_check.get("status") == "passed"
                    else "failed" if static_check.get("status") == "failed"
                    else "blocked"
                )
            else:
                status = "evidence_present_unverified" if paths and not missing else "missing"
            if status == "verified":
                totals["verified"] += 1
            elif status == "missing":
                totals["missing"] += 1
            else:
                totals["unverified"] += 1
            criterion_rows.append({
                "id": criterion["id"],
                "description": criterion["description"],
                "verification": mode,
                "status": status,
                "evidence_present": present,
                "evidence_missing": missing,
            })
        requirement_status = (
            "verified" if all(item["status"] == "verified" for item in criterion_rows)
            else "needs_evidence"
        )
        rows.append({
            "id": requirement["id"],
            "title": requirement["title"],
            "kind": requirement["kind"],
            "priority": requirement["priority"],
            "component_ids": requirement.get("component_ids", []),
            "status": requirement_status,
            "acceptance_criteria": criterion_rows,
        })
    return {
        "status": "audited",
        "requirements": rows,
        "summary": totals,
    }


def audit_project(
    project: str | Path,
    requirements_path: str | Path | None = None,
) -> dict[str, Any]:
    root = _project_root(project)
    files, unsafe = _inventory(root)
    manifest_path = root / "jora.app.json"
    if "jora.app.json" not in files:
        return {
            "schema": QUALITY_REPORT_SCHEMA,
            "project": str(root),
            "structural_status": "invalid",
            "functional_status": "blocked",
            "release_status": "blocked",
            "errors": ["canonical jora.app.json manifest is missing"],
            "unsafe_entries": unsafe,
            "artifacts": {"required": 1, "present": 0, "missing": ["jora.app.json"], "auto_repairable": []},
            "requirements": {"status": "not_audited", "requirements": [], "summary": {
                "total": 0, "verified": 0, "unverified": 0, "missing": 0,
            }},
        }
    try:
        manifest = _read_json_object(manifest_path, max_bytes=MAX_FILE_BYTES)
        _validate_manifest(manifest)
        expected = _expected_artifacts(manifest)
    except (JoraQualityError, KeyError, TypeError, ValueError) as error:
        return {
            "schema": QUALITY_REPORT_SCHEMA,
            "project": str(root),
            "structural_status": "invalid",
            "functional_status": "blocked",
            "release_status": "blocked",
            "errors": [str(error)],
            "unsafe_entries": unsafe,
            "artifacts": {"required": 1, "present": 1, "missing": [], "auto_repairable": []},
            "requirements": {"status": "not_audited", "requirements": [], "summary": {
                "total": 0, "verified": 0, "unverified": 0, "missing": 0,
            }},
        }

    requirements_error: str | None = None
    try:
        requirements = _load_requirements(
            root,
            requirements_path,
            component_ids={item["id"] for item in manifest["components"]},
        )
    except (JoraQualityError, OSError, TypeError, ValueError) as error:
        requirements = None
        requirements_error = str(error)

    required_paths = ["jora.app.json", *sorted(expected)]
    missing = [path for path in expected if path not in files]
    modified: list[str] = []
    for relative_path, expected_content in expected.items():
        if relative_path not in files:
            continue
        try:
            actual_content = root.joinpath(*PurePosixPath(relative_path).parts).read_text(encoding="utf-8")
        except (OSError, UnicodeError):
            modified.append(relative_path)
        else:
            if actual_content != expected_content:
                modified.append(relative_path)
    present = len(required_paths) - len(missing)
    static_check: dict[str, Any]
    if unsafe:
        static_check = {"status": "not_run", "reason": "unsafe project entries were found"}
    elif any(path not in files for path in expected if path.endswith(".rpr")):
        static_check = {"status": "not_run", "reason": "generated Reaper source files are missing"}
    else:
        try:
            static_check = _validate_generated_sources(root)
        except Exception as error:
            static_check = {"status": "failed", "reason": str(error)}

    requirements_report = _requirements_report(root, files, requirements, static_check)
    if requirements_error is not None:
        requirements_report = {
            "status": "invalid",
            "error": requirements_error,
            "requirements": [],
            "summary": {"total": 0, "verified": 0, "unverified": 0, "missing": 0},
        }
    components = manifest["components"]
    component_maturity = [
        {"id": item["id"], "maturity": item.get("maturity", "unknown")}
        for item in components
    ]
    implemented_components = all(item["maturity"] == "implemented" for item in components)
    functional_ready = (
        not unsafe
        and not missing
        and not modified
        and implemented_components
        and manifest.get("installable") is True
        and bool(manifest.get("executable_capabilities"))
        and static_check.get("status") == "passed"
    )
    if unsafe:
        structural_status = "unsafe"
    elif modified:
        structural_status = "inconsistent"
    elif missing:
        structural_status = "incomplete"
    else:
        structural_status = "complete"
    functional_status = "ready" if functional_ready else "blocked"
    release_status = (
        "ready" if functional_ready and requirements_report["status"] == "audited"
        and requirements_report["summary"]["total"] > 0
        and requirements_report["summary"]["verified"] == requirements_report["summary"]["total"]
        else "blocked"
    )
    gaps = [{"kind": "missing_artifact", "path": path, "auto_repairable": True} for path in missing]
    gaps.extend(
        {"kind": "modified_generated_artifact", "path": path, "auto_repairable": False}
        for path in modified
    )
    if unsafe:
        gaps.extend({"kind": "unsafe_entry", "detail": item, "auto_repairable": False} for item in unsafe)
    if not implemented_components:
        gaps.append({
            "kind": "component_implementation",
            "detail": "one or more selected component packs are not implemented",
            "auto_repairable": False,
        })
    if manifest.get("installable") is not True:
        gaps.append({
            "kind": "runtime_or_package_lifecycle",
            "detail": "the manifest does not certify an installable application",
            "auto_repairable": False,
        })
    if static_check.get("status") != "passed":
        gaps.append({
            "kind": "static_validation",
            "detail": static_check.get("reason", "Reaper static validation did not pass"),
            "auto_repairable": False,
        })
    if requirements_report["status"] == "not_supplied":
        gaps.append({
            "kind": "requirements",
            "detail": "no jora.requirements.json or explicit requirements file was supplied",
            "auto_repairable": False,
        })
    elif requirements_report["status"] == "invalid":
        gaps.append({
            "kind": "invalid_requirements",
            "detail": requirements_report.get("error", "requirements contract is invalid"),
            "auto_repairable": False,
        })
    elif requirements_report["summary"]["verified"] < requirements_report["summary"]["total"]:
        gaps.append({
            "kind": "acceptance_evidence",
            "detail": "one or more acceptance criteria lack verified evidence",
            "auto_repairable": False,
        })

    return {
        "schema": QUALITY_REPORT_SCHEMA,
        "project": str(root),
        "application": {
            "id": manifest["id"],
            "name": manifest["name"],
            "schema": manifest["schema"],
            "declared_installable": manifest.get("installable", False),
        },
        "structural_status": structural_status,
        "functional_status": functional_status,
        "release_status": release_status,
        "component_maturity": component_maturity,
        "artifacts": {
            "required": len(required_paths),
            "present": present,
            "missing": sorted(missing),
            "modified": sorted(modified),
            "auto_repairable": sorted(missing) if not unsafe else [],
        },
        "static_check": static_check,
        "requirements": requirements_report,
        "gaps": gaps,
        "unsafe_entries": unsafe,
        "generated_source_executed": False,
    }


def repair_project(
    project: str | Path,
    requirements_path: str | Path | None = None,
    *,
    apply: bool = False,
) -> dict[str, Any]:
    root = _project_root(project)
    initial = audit_project(root, requirements_path)
    if initial["structural_status"] in {"invalid", "unsafe"}:
        return {
            "schema": "reaper.jora.repair-result.v1",
            "mode": "apply" if apply else "dry_run",
            "status": "blocked",
            "created": [],
            "conflicts": [],
            "blocked": initial.get("errors", []) + initial.get("unsafe_entries", []),
            "audit": initial,
        }
    manifest_path = root / "jora.app.json"
    manifest = _read_json_object(manifest_path, max_bytes=MAX_FILE_BYTES)
    _validate_manifest(manifest)
    expected = _expected_artifacts(manifest)
    created: list[str] = []
    conflicts: list[str] = sorted(initial["artifacts"].get("modified", []))
    blocked: list[str] = []
    missing = sorted(initial["artifacts"]["auto_repairable"])
    if not apply:
        return {
            "schema": "reaper.jora.repair-result.v1",
            "mode": "dry_run",
            "status": "planned" if missing else "conflicts" if conflicts else "no_changes",
            "planned": missing,
            "created": [],
            "conflicts": conflicts,
            "blocked": [],
            "audit": initial,
        }

    for relative in missing:
        relative = _safe_relative_path(relative, "repair target")
        target = root.joinpath(*PurePosixPath(relative).parts)
        parent = target.parent
        try:
            cursor = root
            for part in PurePosixPath(relative).parts[:-1]:
                cursor = cursor / part
                if cursor.is_symlink():
                    raise JoraQualityError(f"refusing a symbolic link parent: {relative}")
            parent.mkdir(parents=True, exist_ok=True)
            cursor = root
            for part in PurePosixPath(relative).parts[:-1]:
                cursor = cursor / part
                if cursor.is_symlink() or not cursor.is_dir():
                    raise JoraQualityError(f"refusing an unsafe parent directory: {relative}")
            if target.is_symlink():
                raise JoraQualityError(f"refusing a symbolic link target: {relative}")
            flags = os.O_WRONLY | os.O_CREAT | os.O_EXCL
            if hasattr(os, "O_NOFOLLOW"):
                flags |= os.O_NOFOLLOW
            descriptor = os.open(target, flags, 0o644)
            with os.fdopen(descriptor, "w", encoding="utf-8", newline="\n") as stream:
                stream.write(expected[relative])
            created.append(relative)
        except FileExistsError:
            conflicts.append(relative)
        except (OSError, JoraQualityError) as error:
            blocked.append(f"{relative}: {error}")

    final_audit = audit_project(root, requirements_path)
    conflicts = sorted(set(conflicts) | set(final_audit["artifacts"].get("modified", [])))
    successful = (
        not blocked
        and not conflicts
        and not final_audit["artifacts"]["missing"]
        and not final_audit["artifacts"].get("modified", [])
    )
    return {
        "schema": "reaper.jora.repair-result.v1",
        "mode": "apply",
        "status": "repaired" if successful and created else "no_changes" if successful else "partial",
        "created": created,
        "conflicts": conflicts,
        "blocked": blocked,
        "audit": final_audit,
        "generated_source_executed": False,
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="reaper jora",
        description="Audit project completeness and safely restore deterministic Jora artifacts.",
    )
    commands = parser.add_subparsers(dest="command", required=True)
    audit = commands.add_parser("audit", help="audit structural, functional and release completeness")
    audit.add_argument("--project", type=Path, required=True)
    audit.add_argument("--requirements", type=Path)
    repair = commands.add_parser("repair", help="plan or restore missing generator-owned artifacts")
    repair.add_argument("--project", type=Path, required=True)
    repair.add_argument("--requirements", type=Path)
    repair.add_argument("--apply", action="store_true", help="create missing known artifacts; never overwrite")
    args = parser.parse_args(argv)
    try:
        if args.command == "audit":
            result = audit_project(args.project, args.requirements)
            code = 0 if result["structural_status"] in {"complete", "incomplete"} else 2
        else:
            result = repair_project(args.project, args.requirements, apply=args.apply)
            code = 0 if result["status"] in {"planned", "no_changes", "repaired"} else 2
        print(json.dumps(result, ensure_ascii=False, indent=2, allow_nan=False))
        return code
    except (JoraQualityError, OSError, TypeError, ValueError) as error:
        print(f"Jora quality: {error}", file=sys.stderr)
        return 2
