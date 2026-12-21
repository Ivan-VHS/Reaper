"""Canonical Jora framework families and deterministic application binding.

The six names below are the only public Jora framework families. Existing
Reaper framework modules remain implementation-level building blocks.
"""
from __future__ import annotations

import copy
from typing import Any

FRAMEWORK_CATALOG_SCHEMA = "reaper.jora.framework-catalog.v1"
FRAMEWORK_SET_SCHEMA = "reaper.jora.framework-set.v1"

_FAMILIES: dict[str, dict[str, Any]] = {
    "kapsul": {
        "id": "jora.framework.kapsul.v1",
        "slug": "kapsul",
        "name": "Kapsul",
        "version": "1.0.0",
        "role": "application_composition",
        "summary": "Application packaging, component contracts, dependency closure, manifests and reproducible project composition.",
        "capabilities": ["application.composition", "component.registry", "dependency.resolution", "manifest.lock", "reproducible.packaging"],
        "depends_on": [],
        "implementation_modules": ["Allocate Purpose", "Collillioi", "Kloz", "CO", "CodexNo", "ALLLLL"],
        "maturity": "contract_only",
    },
    "estromo": {
        "id": "jora.framework.estromo.v1",
        "slug": "estromo",
        "name": "ESTROMO",
        "version": "1.0.0",
        "role": "workflow_orchestration",
        "summary": "Workflow graphs, job scheduling, event routing, task coordination and bounded service orchestration.",
        "capabilities": ["workflow.graph", "job.scheduler", "event.routing", "task.coordination", "backpressure.policy"],
        "depends_on": ["jora.framework.kapsul.v1"],
        "implementation_modules": ["Aspdoi", "CheeNow", "Hub2", "RippleCripple"],
        "maturity": "contract_only",
    },
    "pzero": {
        "id": "jora.framework.pzero.v1",
        "slug": "pzero",
        "name": "PZERO",
        "version": "1.0.0",
        "role": "security_and_trust",
        "summary": "Default-deny policy, capability grants, provenance, validation, fault containment and auditable release gates.",
        "capabilities": ["security.default_deny", "capability.grants", "provenance.audit", "schema.validation", "fault.containment", "release.evidence"],
        "depends_on": ["jora.framework.kapsul.v1"],
        "implementation_modules": ["Correpse", "Zabor", "SupremeBoy", "CrippleBO", "Secator", "PollATIA"],
        "maturity": "contract_only",
    },
    "odin-odin": {
        "id": "jora.framework.odin-odin.v1",
        "slug": "odin-odin",
        "name": "Odin-Odin",
        "version": "1.0.0",
        "role": "neural_and_model_runtime",
        "summary": "Neural model/provider contracts, prompt policy, modality routing, inference jobs, model provenance and multimodal composition.",
        "capabilities": ["neural.provider.registry", "neural.model.contract", "neural.prompt.policy", "neural.inference.routing", "neural.multimodal.jobs"],
        "depends_on": ["jora.framework.kapsul.v1", "jora.framework.estromo.v1", "jora.framework.pzero.v1"],
        "implementation_modules": ["stdlib/neural_systems.rpr", "stdlib/neural_contract.rpr", "reaper/apps/content_foundry.py", "kontexa/provider.py", "reaper/apps/application_forge.py"],
        "maturity": "contract_only",
    },
    "hwgx": {
        "id": "jora.framework.hwgx.v1",
        "slug": "hwgx",
        "name": "HWGX",
        "version": "1.0.0",
        "role": "hardware_and_media_backends",
        "summary": "Native, hardware, accelerator and media-provider boundaries with explicit device permissions and target qualification.",
        "capabilities": ["hardware.adapter.contract", "accelerator.lifecycle", "media.pipeline", "device.capability.gates", "native.backend.routing"],
        "depends_on": ["jora.framework.kapsul.v1", "jora.framework.pzero.v1"],
        "implementation_modules": ["Joint Baby", "ASJIOP", "VOLT//15", "System Runtime ABI", "DABI64"],
        "maturity": "contract_only",
    },
    "zozo": {
        "id": "jora.framework.zozo.v1",
        "slug": "zozo",
        "name": "Zozo",
        "version": "1.0.0",
        "role": "application_experience",
        "summary": "Application surfaces, user interaction contracts, navigation, diagnostics presentation and accessibility-facing behavior.",
        "capabilities": ["application.surface", "interaction.contract", "navigation.model", "diagnostics.presentation", "accessibility.policy"],
        "depends_on": ["jora.framework.kapsul.v1", "jora.framework.estromo.v1", "jora.framework.pzero.v1"],
        "implementation_modules": ["Vjinz", "HumbleBumble", "MORA/DAK application surfaces"],
        "maturity": "contract_only",
    },
}

_LEGACY_INVENTORIES: tuple[dict[str, Any], ...] = (
    {
        "id": "portfolio-implementation-modules",
        "path": "frameworks/portfolio.v1.json",
        "record_count": 60,
        "classification": "internal_implementation_modules",
        "ownership_field": "owner_framework_id",
    },
    {
        "id": "foundation-governance-banka",
        "path": "frameworks/catalog.rpr",
        "record_count": 39,
        "classification": "legacy_compatibility_catalog",
        "ownership_function": "framework_registry_legacy_ownership",
    },
    {
        "id": "rforge-profile-pairs",
        "path": "frameworks/rforge/all.rpr",
        "record_count": 20,
        "classification": "legacy_profile_aliases",
        "ownership_function": "legacy_profile_ownership",
        "legacy_archive": "frameworks/rforge/legacy_all.v1.rpr",
    },
    {
        "id": "c17-legacy-namespaces",
        "path": "src/framework_suite.c",
        "record_count": 20,
        "classification": "legacy_c17_lookup_aliases",
        "ownership_function": "legacy_framework_alias",
        "public_registry_count": 6,
        "preserved_operation_contracts": 120,
    },
    {
        "id": "ten-module-family-facade",
        "path": "frameworks/family.rpr",
        "record_count": 10,
        "classification": "legacy_internal_module_facade",
        "legacy_archive": "frameworks/legacy_family.v1.rpr",
    },
    {
        "id": "framework-proposal-archive",
        "path": "frameworks/catalog.v1.json",
        "record_count": 15,
        "classification": "historical_proposal_evidence_archive",
        "publicly_selectable": False,
    },
)

_ORDER = ("kapsul", "estromo", "pzero", "odin-odin", "hwgx", "zozo")
_CORE = {"kapsul", "estromo", "pzero", "zozo"}
_NEURAL_COMPONENTS = {
    "neural.text.generation",
    "neural.image.generation",
    "neural.audio.generation",
    "neural.video.generation",
    "neural.code.generation",
    "neural.multimodal.generation",
    "content.foundry",
    "kontexa.workspace",
    "application.forge",
    "speech.synthesis",
    "speech.recognition",
}
_HARDWARE_MEDIA_COMPONENTS = {
    "audio.editor", "speech.synthesis", "speech.recognition",
    "image.editor", "video.editor",
    "neural.image.generation", "neural.audio.generation",
    "neural.video.generation", "neural.multimodal.generation", "content.foundry",
}


def list_frameworks() -> list[dict[str, Any]]:
    """Return all six public families in stable canonical order."""
    return [copy.deepcopy(_FAMILIES[key]) for key in _ORDER]


def list_legacy_inventories() -> list[dict[str, Any]]:
    """Return retained/archived legacy inventories; none are extra public families."""
    return copy.deepcopy(list(_LEGACY_INVENTORIES))


def resolve_frameworks(component_ids: list[str]) -> list[dict[str, Any]]:
    """Resolve the deterministic framework closure for one Jora application."""
    components = set(component_ids)
    selected = set(_CORE)
    matched: dict[str, list[str]] = {
        key: list(component_ids) if key in _CORE else [] for key in _ORDER
    }

    if components.intersection(_NEURAL_COMPONENTS) or "knowledge.graph" in components:
        selected.add("odin-odin")
        matched["odin-odin"] = [item for item in component_ids if item in _NEURAL_COMPONENTS or item == "knowledge.graph"]

    if components.intersection(_HARDWARE_MEDIA_COMPONENTS):
        selected.add("hwgx")
        matched["hwgx"] = [item for item in component_ids if item in _HARDWARE_MEDIA_COMPONENTS]

    # Dependency closure uses a stable depth-first order and rejects catalogue drift.
    ordered: list[str] = []
    active: set[str] = set()
    complete: set[str] = set()

    def visit(slug: str) -> None:
        if slug not in _FAMILIES:
            raise ValueError(f"unknown Jora framework dependency: {slug}")
        if slug in complete:
            return
        if slug in active:
            raise ValueError(f"Jora framework dependency cycle: {slug}")
        active.add(slug)
        for dependency_id in _FAMILIES[slug]["depends_on"]:
            dependency_slug = next(
                (key for key, value in _FAMILIES.items() if value["id"] == dependency_id),
                None,
            )
            if dependency_slug is None:
                raise ValueError(f"unresolved Jora framework dependency: {dependency_id}")
            visit(dependency_slug)
        active.remove(slug)
        complete.add(slug)
        ordered.append(slug)

    for slug in _ORDER:
        if slug in selected:
            visit(slug)

    result: list[dict[str, Any]] = []
    for slug in ordered:
        record = copy.deepcopy(_FAMILIES[slug])
        record["selected_for_components"] = matched[slug]
        record["selection"] = "core" if slug in _CORE else "capability_match"
        result.append(record)
    return result


def validate_framework_catalog() -> bool:
    rows = list_frameworks()
    ids = [row["id"] for row in rows]
    slugs = [row["slug"] for row in rows]
    if len(rows) != 6 or len(set(ids)) != 6 or len(set(slugs)) != 6:
        return False
    known = set(ids)
    for row in rows:
        if not row["version"] or row["maturity"] != "contract_only":
            return False
        if any(dependency not in known or dependency == row["id"] for dependency in row["depends_on"]):
            return False
    return True
