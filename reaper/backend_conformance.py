"""Evidence-gated feature/backend compatibility checks for Reaper."""
from __future__ import annotations
from dataclasses import dataclass
from pathlib import Path
from typing import Any, Iterable, Mapping
import json

SCHEMA = "reaper.backend-capabilities.v1"
STATUSES = frozenset({"implemented", "partial", "diagnostic_only", "unsupported", "planned"})
TARGETS = frozenset({"python-reference", "native-c17", "volt15"})

class ConformanceError(ValueError):
    """Invalid capability matrix or feature request."""

@dataclass(frozen=True, slots=True)
class FeatureDecision:
    feature_id: str
    target: str
    status: str
    allowed: bool
    evidence: tuple[str, ...]
    reason: str
    def as_dict(self) -> dict[str, Any]:
        return {"feature_id": self.feature_id, "target": self.target, "status": self.status,
                "allowed": self.allowed, "evidence": list(self.evidence), "reason": self.reason}

@dataclass(frozen=True, slots=True)
class ConformanceReport:
    target: str
    ok: bool
    decisions: tuple[FeatureDecision, ...]
    def as_dict(self) -> dict[str, Any]:
        return {"schema": "reaper.backend-conformance-report.v1", "target": self.target, "ok": self.ok,
                "required_features": len(self.decisions), "allowed_features": sum(x.allowed for x in self.decisions),
                "blocked_features": sum(not x.allowed for x in self.decisions),
                "decisions": [x.as_dict() for x in self.decisions]}

def validate_registry(data: Any) -> dict[str, Any]:
    if not isinstance(data, dict) or data.get("schema") != SCHEMA or data.get("version") != 1:
        raise ConformanceError("unsupported backend capability registry schema/version")
    targets, features = data.get("targets"), data.get("features")
    if not isinstance(targets, dict) or not isinstance(features, dict) or not targets or not features:
        raise ConformanceError("registry requires non-empty targets and features objects")
    for target_id, target in targets.items():
        if target_id not in TARGETS or not isinstance(target, dict) or not isinstance(target.get("name"), str):
            raise ConformanceError(f"invalid target definition: {target_id!r}")
    for feature_id, feature in features.items():
        if not isinstance(feature_id, str) or not feature_id or not isinstance(feature, dict):
            raise ConformanceError("feature entries require non-empty IDs and object values")
        support = feature.get("support")
        if not isinstance(support, dict):
            raise ConformanceError(f"feature {feature_id!r} requires a support object")
        for target_id, decision in support.items():
            if target_id not in TARGETS or target_id not in targets:
                raise ConformanceError(f"feature {feature_id!r} references unknown target {target_id!r}")
            if not isinstance(decision, dict) or decision.get("status") not in STATUSES:
                raise ConformanceError(f"feature {feature_id!r} has invalid status for {target_id!r}")
            evidence = decision.get("evidence", [])
            if not isinstance(evidence, list) or not all(isinstance(x, str) and x.strip() for x in evidence):
                raise ConformanceError(f"feature {feature_id!r} has invalid evidence for {target_id!r}")
            if decision["status"] == "implemented" and not evidence:
                raise ConformanceError(f"implemented feature {feature_id!r} requires evidence for {target_id!r}")
    return data

def load_registry(path: str | Path) -> dict[str, Any]:
    try:
        return validate_registry(json.loads(Path(path).read_text(encoding="utf-8")))
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        raise ConformanceError(f"cannot load capability registry: {error}") from error

def validate_evidence_paths(registry: Mapping[str, Any], repository_root: str | Path) -> tuple[str, ...]:
    """Verify every implemented claim points to an existing repository path."""
    data = validate_registry(dict(registry))
    root = Path(repository_root).resolve()
    missing = []
    for feature_id, feature in data["features"].items():
        for target_id, decision in feature["support"].items():
            if decision["status"] != "implemented":
                continue
            for evidence in decision.get("evidence", ()):
                candidate = (root / evidence).resolve()
                if root not in candidate.parents and candidate != root:
                    raise ConformanceError(f"evidence path escapes repository root: {evidence}")
                if not candidate.exists():
                    missing.append(f"{feature_id}:{target_id}:{evidence}")
    return tuple(sorted(missing))

def check_backend_compatibility(required_features: Iterable[str], target: str,
                                registry: Mapping[str, Any], *, strict: bool = True) -> ConformanceReport:
    data = validate_registry(dict(registry))
    if target not in data["targets"]:
        raise ConformanceError(f"unknown backend target: {target}")
    identifiers = sorted(set(required_features))
    if any(not isinstance(x, str) or not x.strip() for x in identifiers):
        raise ConformanceError("required feature IDs must be non-empty strings")
    decisions = []
    for feature_id in identifiers:
        feature = data["features"].get(feature_id)
        if feature is None:
            decisions.append(FeatureDecision(feature_id, target, "unknown", False, (),
                                             "feature is absent from the versioned matrix"))
            continue
        support = feature["support"].get(target)
        if support is None:
            decisions.append(FeatureDecision(feature_id, target, "unknown", False, (),
                                             "target support has not been declared"))
            continue
        status, evidence = support["status"], tuple(support.get("evidence", ()))
        allowed = status == "implemented" and bool(evidence)
        if not strict and status in {"partial", "diagnostic_only"}:
            allowed = True
        reason = "verified implementation evidence is recorded" if allowed and status == "implemented" else (
            f"strict mode rejects capability status '{status}'" if not allowed else
            f"non-strict mode admits '{status}' with explicit caveat")
        decisions.append(FeatureDecision(feature_id, target, status, allowed, evidence, reason))
    return ConformanceReport(target, all(x.allowed for x in decisions), tuple(decisions))

def extract_required_features(tree: Any, resolver: Mapping[str, str] | None = None) -> tuple[str, ...]:
    """Conservatively extract AST feature keys; unknown node kinds remain visible."""
    mapping = dict(resolver or {})
    found, stack = set(), [tree]
    while stack:
        node = stack.pop()
        kind = getattr(node, "kind", None)
        if not isinstance(kind, str) or not kind:
            raise ConformanceError("AST node has no valid kind")
        found.add(mapping.get(kind, f"ast.{kind}"))
        value = getattr(node, "value", None)
        if kind == "binary" and isinstance(value, str):
            found.add(mapping.get(f"operator:{value}", f"operator.{value.lower()}"))
        stack.extend(reversed(getattr(node, "children", None) or []))
    return tuple(sorted(found))
