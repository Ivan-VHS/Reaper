"""Typed policy contracts for digital estates and derivative personas.

This module evaluates permissions only. It does not access archives, launch
models, claim consciousness continuity, or perform external actions.
"""
from __future__ import annotations
from dataclasses import dataclass
from datetime import datetime, timezone
from typing import Iterable

PURPOSES = {"preservation", "memorial", "research", "persona_approximation", "estate_administration"}
MODALITIES = {"file_archive", "text", "image", "audio", "video", "structured_data", "derivative_agent"}
ACTIONS = {"archive.search", "archive.read_metadata", "archive.read_content", "response.draft",
           "network.egress", "external.action", "financial.action", "legal.action",
           "medical.action", "civic.action", "device.control", "persona.spawn"}

class EstatePolicyError(ValueError):
    """Invalid directive, manifest or policy evaluation request."""

def _aware(value: str, field: str) -> datetime:
    if not isinstance(value, str):
        raise EstatePolicyError(f"{field} must be an ISO-8601 timestamp")
    try:
        parsed = datetime.fromisoformat(value.replace("Z", "+00:00"))
    except ValueError as error:
        raise EstatePolicyError(f"{field} must be an ISO-8601 timestamp") from error
    if parsed.tzinfo is None or parsed.utcoffset() is None:
        raise EstatePolicyError(f"{field} must include a timezone")
    return parsed.astimezone(timezone.utc)

@dataclass(frozen=True, slots=True)
class DigitalDirective:
    directive_id: str
    permitted_purposes: frozenset[str]
    prohibited_purposes: frozenset[str] = frozenset()
    allowed_modalities: frozenset[str] = frozenset({"file_archive"})
    third_party_data_authorized: bool = False
    persona_approximation_authorized: bool = False
    expires_at_utc: str | None = None
    revoked: bool = False

    def __post_init__(self) -> None:
        if not isinstance(self.directive_id, str) or not self.directive_id.strip():
            raise EstatePolicyError("directive_id is required")
        if not all(isinstance(value, frozenset) for value in
                   (self.permitted_purposes, self.prohibited_purposes, self.allowed_modalities)):
            raise EstatePolicyError("purpose and modality scopes must be immutable frozensets")
        if self.permitted_purposes - PURPOSES or self.prohibited_purposes - PURPOSES:
            raise EstatePolicyError("directive contains an unsupported purpose")
        if self.allowed_modalities - MODALITIES:
            raise EstatePolicyError("directive contains an unsupported modality")
        if self.permitted_purposes & self.prohibited_purposes:
            raise EstatePolicyError("a purpose cannot be both permitted and prohibited")
        if self.persona_approximation_authorized and (
            "persona_approximation" not in self.permitted_purposes or
            "derivative_agent" not in self.allowed_modalities
        ):
            raise EstatePolicyError("persona authorization needs matching purpose and modality")
        if self.expires_at_utc is not None:
            _aware(self.expires_at_utc, "expires_at_utc")

@dataclass(frozen=True, slots=True)
class PersonaManifest:
    persona_id: str
    estate_id: str
    model_source_ref: str
    capabilities: frozenset[str]
    disclosure: str = "Derivative AI approximation; not the original person."
    continuity_claim: str = "not_claimed"
    root_access: bool = False
    host_filesystem_access: bool = False
    device_access: bool = False
    network_egress: str = "deny"
    external_actions_require_human_approval: bool = True
    runtime_executed: bool = False

    def __post_init__(self) -> None:
        if not all(isinstance(v, str) and v.strip() for v in
                   (self.persona_id, self.estate_id, self.model_source_ref)):
            raise EstatePolicyError("persona identifiers and model source are required")
        if not isinstance(self.capabilities, frozenset):
            raise EstatePolicyError("persona capabilities must be an immutable frozenset")
        if self.capabilities - ACTIONS:
            raise EstatePolicyError("persona manifest contains unknown capabilities")
        if (self.continuity_claim != "not_claimed" or self.root_access or
            self.host_filesystem_access or self.device_access or
            self.network_egress != "deny" or not self.external_actions_require_human_approval or
            self.runtime_executed):
            raise EstatePolicyError("persona manifest violates the non-executing least-privilege profile")
        forbidden = ACTIONS - {"archive.search", "archive.read_metadata", "archive.read_content", "response.draft"}
        if self.capabilities & forbidden:
            raise EstatePolicyError("persona manifest requests a prohibited capability")
        if not self.disclosure.strip():
            raise EstatePolicyError("persona disclosure must be explicit")

@dataclass(frozen=True, slots=True)
class PolicyDecision:
    allowed: bool
    reason: str
    purpose: str
    modality: str
    action: str

class EstatePolicy:
    """Fail-closed evaluator for directive and persona capabilities."""
    def evaluate(
        self, directive: DigitalDirective, *, purpose: str, modality: str,
        action: str, now_utc: str, includes_third_party_data: bool = False,
        persona: PersonaManifest | None = None,
    ) -> PolicyDecision:
        _aware(now_utc, "now_utc")
        if not isinstance(includes_third_party_data, bool):
            raise EstatePolicyError("includes_third_party_data must be boolean")
        def deny(reason: str) -> PolicyDecision:
            return PolicyDecision(False, reason, purpose, modality, action)
        if directive.revoked:
            return deny("directive_revoked")
        if directive.expires_at_utc and _aware(now_utc, "now_utc") >= _aware(directive.expires_at_utc, "expires_at_utc"):
            return deny("directive_expired")
        if purpose not in PURPOSES or modality not in MODALITIES or action not in ACTIONS:
            return deny("unknown_scope_or_action")
        if purpose not in directive.permitted_purposes or purpose in directive.prohibited_purposes:
            return deny("purpose_not_authorized")
        if modality not in directive.allowed_modalities:
            return deny("modality_not_authorized")
        if includes_third_party_data and not directive.third_party_data_authorized:
            return deny("third_party_data_not_authorized")
        if purpose == "persona_approximation" and not directive.persona_approximation_authorized:
            return deny("persona_approximation_not_authorized")
        if purpose == "persona_approximation" and persona is None:
            return deny("persona_manifest_required")
        if action in {"network.egress", "external.action", "financial.action", "legal.action",
                      "medical.action", "civic.action", "device.control", "persona.spawn"}:
            return deny("action_prohibited_by_baseline")
        if persona is not None:
            if estate_id is None or persona.estate_id != estate_id:
                return deny("persona_estate_mismatch")
            if action not in persona.capabilities:
                return deny("persona_capability_not_granted")
        return PolicyDecision(True, "authorized_by_explicit_directive", purpose, modality, action)
