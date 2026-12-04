"""Jora integrations for existing neural-capable first-party applications."""
from __future__ import annotations

import copy
from typing import Any

NEURAL_APPLICATIONS_SCHEMA = "reaper.jora.neural-applications.v1"

_NEURAL_APPLICATIONS: tuple[dict[str, Any], ...] = (
    {
        "id": "content_foundry",
        "name": "Content Foundry",
        "component_id": "content.foundry",
        "source": "reaper.apps.content_foundry",
        "product_role": "multimodal_content_workbench",
        "modalities": ["text", "image", "audio", "video", "code", "multimodal"],
        "backend_scope": "deterministic_asset_generation_and_read_only_local_provider_discovery",
        "provider_policy": "local PATH discovery and non-executable invocation plans; model weights and workflow support are not verified",
        "framework_ids": [
            "jora.framework.kapsul.v1",
            "jora.framework.estromo.v1",
            "jora.framework.pzero.v1",
            "jora.framework.odin-odin.v1",
            "jora.framework.hwgx.v1",
            "jora.framework.zozo.v1",
        ],
        "maturity": "partial",
    },
    {
        "id": "kontexa",
        "name": "Kontexa",
        "component_id": "kontexa.workspace",
        "source": "kontexa",
        "product_role": "context_aware_model_assisted_translation",
        "modalities": ["text"],
        "backend_scope": "user_configured_openai_compatible_translation_provider",
        "provider_policy": "HTTPS or explicitly configured loopback endpoint; document transfer is governed by user provider configuration and review",
        "framework_ids": [
            "jora.framework.kapsul.v1",
            "jora.framework.estromo.v1",
            "jora.framework.pzero.v1",
            "jora.framework.odin-odin.v1",
            "jora.framework.zozo.v1",
        ],
        "maturity": "implemented_provider_dependent",
    },
)

_NEURAL_BACKEND_MODULES = (
    {
        "id": "neural_systems",
        "source": "stdlib/neural_systems.rpr",
        "owner": "Odin-Odin",
        "purpose": "bounded neural profile, inference and training contracts",
        "maturity": "reference_runtime",
    },
    {
        "id": "neural_contract",
        "source": "stdlib/neural_contract.rpr",
        "owner": "Odin-Odin",
        "purpose": "neural model admission and capability policy contracts",
        "maturity": "contract_policy",
    },
    {
        "id": "content_foundry",
        "source": "reaper/apps/content_foundry.py",
        "owner": "Odin-Odin + HWGX",
        "purpose": "local provider discovery and creative asset workflows",
        "maturity": "partial_plan_only",
    },
    {
        "id": "kontexa_provider",
        "source": "kontexa/provider.py",
        "owner": "Odin-Odin + ESTROMO + PZERO",
        "purpose": "user-configured OpenAI-compatible translation provider adapter",
        "maturity": "implemented_provider_dependent",
    },
)


def list_neural_applications() -> list[dict[str, Any]]:
    """Return detached app-level integration records."""
    return copy.deepcopy(list(_NEURAL_APPLICATIONS))


def resolve_neural_applications(component_ids: list[str]) -> list[dict[str, Any]]:
    selected = set(component_ids)
    result = []
    for item in _NEURAL_APPLICATIONS:
        if item["component_id"] in selected:
            record = copy.deepcopy(item)
            record["selected_by_component"] = item["component_id"]
            result.append(record)
    return result


def list_neural_backend_modules() -> list[dict[str, Any]]:
    return copy.deepcopy(list(_NEURAL_BACKEND_MODULES))
