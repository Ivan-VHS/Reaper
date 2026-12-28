"""Unified type, effect, proof and affine-capability analysis for Reaper.

This module composes the existing source checker and capability authority. It
does not add syntax, issue host grants, or turn proof records into executable
authority. Native hosts may mirror the verified result through semantic_gate.h.
"""
from __future__ import annotations

from collections import defaultdict
from collections.abc import Iterable, Iterator, Mapping
from contextlib import contextmanager
from dataclasses import dataclass
import hashlib
import json
import re
import threading
from types import MappingProxyType
from typing import Any

from .capabilities import CapabilityAuthority, CapabilityDenied, CapabilityToken
from .platform_v2.types import TypeRef, TypeSystem, parse_type


class SemanticSecurityError(ValueError):
    """Base error with a stable Reaper diagnostic code."""

    def __init__(self, code: str, message: str) -> None:
        super().__init__(message)
        self.code = code


class TypeConstraintError(SemanticSecurityError):
    """A type equation could not be unified safely."""


class EffectRowError(SemanticSecurityError):
    """An effect row is malformed or cannot satisfy an inclusion constraint."""


class AffineCapabilityError(CapabilityDenied):
    """An affine capability token has already been consumed."""


@dataclass(frozen=True, slots=True)
class TypeEquation:
    left: str | TypeRef
    right: str | TypeRef
    subject: str = "type constraint"

    def __post_init__(self) -> None:
        if not isinstance(self.subject, str) or not self.subject.strip() or len(self.subject) > 160:
            raise TypeConstraintError("RPR-TS0003", "type constraint subject must be bounded non-empty text")
        for expression in (self.left, self.right):
            if isinstance(expression, str) and len(expression) > 1024:
                raise TypeConstraintError("RPR-TS0003", "type expression exceeds 1024 characters")
            try:
                parse_type(expression)
            except (TypeError, ValueError) as error:
                raise TypeConstraintError("RPR-TS0003", f"invalid type expression: {error}") from error


@dataclass(frozen=True, slots=True)
class TypeSolution:
    substitutions: tuple[tuple[str, str], ...]

    def as_dict(self) -> dict[str, str]:
        return dict(self.substitutions)


class TypeConstraintSolver:
    """First-order unifier over Reaper TypeRef values with a strict occurs check.

    Variables are explicit. Constructor and reference types are invariant in
    this v1 solver; source-level numeric widening remains owned by TypeChecker.
    """

    MAX_VARIABLES = 128
    MAX_EQUATIONS = 256

    def __init__(
        self,
        type_variables: Iterable[str],
        *,
        type_system: TypeSystem | None = None,
    ) -> None:
        values = tuple(type_variables)
        if len(values) > self.MAX_VARIABLES:
            raise TypeConstraintError("RPR-TS0003", "type-variable limit exceeded")
        if any(not isinstance(item, str) or not re.fullmatch(r"[A-Z][A-Za-z0-9_]{0,63}", item) for item in values):
            raise TypeConstraintError("RPR-TS0003", "type variables must use bounded UpperCamel identifiers")
        if len(set(values)) != len(values):
            raise TypeConstraintError("RPR-TS0003", "type variable list contains duplicates")
        self.variables = frozenset(values)
        self.type_system = type_system or TypeSystem()
        self._substitutions: dict[str, TypeRef] = {}

    def _is_variable(self, value: TypeRef) -> bool:
        return not value.reference and not value.arguments and value.name in self.variables

    def _apply(self, value: TypeRef) -> TypeRef:
        if self._is_variable(value) and value.name in self._substitutions:
            return self._apply(self._substitutions[value.name])
        arguments = tuple(self._apply(item) for item in value.arguments)
        return TypeRef(value.name, arguments, value.reference, value.mutable)

    def _occurs(self, variable: str, value: TypeRef) -> bool:
        value = self._apply(value)
        if value.name == variable and not value.arguments:
            return True
        return any(self._occurs(variable, child) for child in value.arguments)

    def _bind(self, variable: str, value: TypeRef) -> None:
        value = self._apply(value)
        if self._is_variable(value) and value.name == variable:
            return
        if self._occurs(variable, value):
            raise TypeConstraintError(
                "RPR-TS0002",
                f"occurs check rejected recursive type {variable} = {value}",
            )
        errors = self.type_system.validate(value, type_parameters=self.variables)
        if errors:
            raise TypeConstraintError("RPR-TS0003", "; ".join(errors))
        self._substitutions[variable] = value

    def _unify(self, left: TypeRef, right: TypeRef, subject: str) -> None:
        left = self._apply(left)
        right = self._apply(right)
        if left == right:
            return
        if self._is_variable(left):
            self._bind(left.name, right)
            return
        if self._is_variable(right):
            self._bind(right.name, left)
            return
        if left.reference != right.reference or left.mutable != right.mutable:
            raise TypeConstraintError(
                "RPR-TS0001",
                f"{subject}: incompatible reference qualifiers {left} and {right}",
            )
        if left.reference:
            self._unify(
                TypeRef(left.name, left.arguments),
                TypeRef(right.name, right.arguments),
                subject,
            )
            return
        if left.name != right.name or len(left.arguments) != len(right.arguments):
            raise TypeConstraintError("RPR-TS0001", f"{subject}: cannot unify {left} with {right}")
        for first, second in zip(left.arguments, right.arguments):
            self._unify(first, second, subject)

    def solve(self, equations: Iterable[TypeEquation]) -> TypeSolution:
        rows = tuple(equations)
        if len(rows) > self.MAX_EQUATIONS:
            raise TypeConstraintError("RPR-TS0003", "type-equation limit exceeded")
        self._substitutions.clear()
        for equation in rows:
            if not isinstance(equation, TypeEquation):
                raise TypeConstraintError("RPR-TS0003", "solver input must contain TypeEquation values")
            self._unify(parse_type(equation.left), parse_type(equation.right), equation.subject)
        resolved = {
            name: str(self._apply(value))
            for name, value in sorted(self._substitutions.items())
        }
        return TypeSolution(tuple(resolved.items()))


def _source_effects() -> frozenset[str]:
    # Source annotations use the vocabulary owned by typecheck.py.
    from .typecheck import SUPPORTED_EFFECTS
    return SUPPORTED_EFFECTS


@dataclass(frozen=True, slots=True)
class EffectRow:
    labels: tuple[str, ...] = ()
    tail: str | None = None

    def __post_init__(self) -> None:
        if isinstance(self.labels, (str, bytes)):
            raise EffectRowError("RPR-ER0001", "effect labels must be a sequence, not text")
        try:
            values = tuple(self.labels)
        except TypeError as error:
            raise EffectRowError("RPR-ER0001", "effect labels must be iterable") from error
        if any(not isinstance(item, str) for item in values):
            raise EffectRowError("RPR-ER0001", "effect labels must be text")
        supported = _source_effects()
        if len(values) > 32 or len(set(values)) != len(values):
            raise EffectRowError("RPR-ER0001", "effect row must contain at most 32 unique labels")
        unknown = sorted(item for item in values if item not in supported)
        if unknown:
            raise EffectRowError("RPR-ER0001", "unknown source effect(s): " + ", ".join(unknown))
        if self.tail is not None and (
            not isinstance(self.tail, str)
            or not re.fullmatch(r"[A-Z][A-Za-z0-9_]{0,63}", self.tail)
        ):
            raise EffectRowError("RPR-ER0002", "effect-row tail must be a bounded UpperCamel identifier")
        object.__setattr__(self, "labels", tuple(sorted(values)))


class EffectRowSolver:
    """Checks effect inclusion and accumulates labels into an open declared tail."""

    def __init__(self) -> None:
        self._bindings: dict[str, set[str]] = defaultdict(set)

    def require_subset(
        self,
        required: EffectRow,
        declared: EffectRow,
        *,
        subject: str = "effect row",
    ) -> None:
        if not isinstance(required, EffectRow) or not isinstance(declared, EffectRow):
            raise EffectRowError("RPR-ER0001", "effect constraints must use EffectRow values")
        if required.tail is not None and required.tail != declared.tail:
            raise EffectRowError("RPR-ER0002", f"{subject}: unresolved required row tail {required.tail}")
        missing = set(required.labels) - set(declared.labels)
        if not missing:
            return
        if declared.tail is None:
            raise EffectRowError(
                "RPR-ER0001",
                f"{subject}: declared row omits " + ", ".join(sorted(missing)),
            )
        self._bindings[declared.tail].update(missing)

    @property
    def bindings(self) -> tuple[tuple[str, tuple[str, ...]], ...]:
        return tuple(
            (name, tuple(sorted(labels)))
            for name, labels in sorted(self._bindings.items())
        )


@dataclass(frozen=True, slots=True)
class CapabilityUse:
    token: CapabilityToken
    principal: str
    resource: str
    action: str
    affine: bool = True


class AffineCapabilityLedger:
    """One-shot use ledger layered over the existing HMAC authority.

    The authority lock remains held for the protected operation. An affine
    token is consumed after authorization succeeds, even if the operation body
    subsequently raises. This is a process-local linear-use guard, not an OS
    sandbox or a replacement for host isolation.
    """

    def __init__(
        self,
        authority: CapabilityAuthority,
        *,
        max_consumed: int = 65_536,
    ) -> None:
        if not isinstance(authority, CapabilityAuthority):
            raise TypeError("ledger requires a CapabilityAuthority")
        if isinstance(max_consumed, bool) or not isinstance(max_consumed, int) or not 1 <= max_consumed <= 1_000_000:
            raise ValueError("max_consumed must be within 1..1000000")
        self.authority = authority
        self.max_consumed = max_consumed
        self._consumed: set[str] = set()
        self._lock = threading.RLock()

    @contextmanager
    def authorized(self, use: CapabilityUse) -> Iterator[Any]:
        if not isinstance(use, CapabilityUse):
            raise TypeError("authorized() requires a CapabilityUse")
        if not isinstance(use.affine, bool):
            raise TypeError("affine must be boolean")
        token_id = getattr(use.token, "token_id", None)
        if not isinstance(token_id, str) or not token_id:
            raise CapabilityDenied("capability token has no valid identity")
        with self._lock:
            if use.affine and token_id in self._consumed:
                raise AffineCapabilityError("RPR-CAP0002: affine capability was already consumed")
            with self.authority.authorized(
                use.token,
                principal=use.principal,
                resource=use.resource,
                action=use.action,
            ) as decision:
                if use.affine:
                    if len(self._consumed) >= self.max_consumed:
                        raise CapabilityDenied("affine capability ledger limit reached")
                    self._consumed.add(token_id)
                yield decision

    def consume(self, use: CapabilityUse) -> Any:
        with self.authorized(use) as decision:
            return decision

    @property
    def consumed_count(self) -> int:
        with self._lock:
            return len(self._consumed)


@dataclass(frozen=True, slots=True)
class ProofNode:
    proof_id: str
    kind: str
    subject: str
    outcome: str
    evidence: tuple[tuple[str, str], ...] = ()

    def as_dict(self) -> dict[str, object]:
        return {
            "id": self.proof_id,
            "kind": self.kind,
            "subject": self.subject,
            "outcome": self.outcome,
            "evidence": dict(self.evidence),
        }


_PROOF_BITS = MappingProxyType({
    "type": 1 << 0,
    "effect-row": 1 << 1,
    "ownership": 1 << 2,
    "capability": 1 << 3,
})


def _proof_node(
    kind: str,
    subject: str,
    outcome: str,
    evidence: Mapping[str, object] | None = None,
) -> ProofNode:
    encoded = tuple(sorted((str(key), str(value)) for key, value in (evidence or {}).items()))
    stable_payload = json.dumps([kind, subject, outcome, encoded], ensure_ascii=False, separators=(",", ":"))
    stable = hashlib.sha256(stable_payload.encode("utf-8")).hexdigest()[:16]
    return ProofNode(f"{kind}/{stable}", kind, subject, outcome, encoded)


def _proof_payload(source_sha256: str, nodes: tuple[ProofNode, ...]) -> dict[str, object]:
    return {
        "schema": "reaper.semantic-proof-ir.v1",
        "version": 1,
        "source_sha256": source_sha256,
        "nodes": [item.as_dict() for item in nodes],
    }


@dataclass(frozen=True, slots=True)
class ProofIR:
    source_sha256: str
    nodes: tuple[ProofNode, ...]
    digest: str

    @classmethod
    def create(cls, source_sha256: str, nodes: Iterable[ProofNode]) -> "ProofIR":
        source_nodes = tuple(sorted(nodes, key=lambda item: (item.proof_id, item.subject, item.outcome, item.evidence)))
        counts: dict[str, int] = {}
        normalized: list[ProofNode] = []
        for item in source_nodes:
            occurrence = counts.get(item.proof_id, 0) + 1
            counts[item.proof_id] = occurrence
            proof_id = item.proof_id if occurrence == 1 else f"{item.proof_id}-{occurrence}"
            normalized.append(ProofNode(proof_id, item.kind, item.subject, item.outcome, item.evidence))
        ordered = tuple(normalized)
        payload = _proof_payload(source_sha256, ordered)
        digest = hashlib.sha256(
            json.dumps(payload, ensure_ascii=False, sort_keys=True, separators=(",", ":")).encode("utf-8")
        ).hexdigest()
        return cls(source_sha256, ordered, digest)

    def verify_integrity(self) -> bool:
        if not re.fullmatch(r"[0-9a-f]{64}", self.source_sha256) or not re.fullmatch(r"[0-9a-f]{64}", self.digest):
            return False
        if len({item.proof_id for item in self.nodes}) != len(self.nodes):
            return False
        payload = _proof_payload(self.source_sha256, self.nodes)
        expected = hashlib.sha256(
            json.dumps(payload, ensure_ascii=False, sort_keys=True, separators=(",", ":")).encode("utf-8")
        ).hexdigest()
        return expected == self.digest

    @property
    def verified_mask(self) -> int:
        mask = 0
        for kind, bit in _PROOF_BITS.items():
            matching = [item for item in self.nodes if item.kind == kind]
            if matching and all(item.outcome == "verified" for item in matching):
                mask |= bit
        return mask

    @property
    def accepted(self) -> bool:
        return self.verify_integrity() and bool(self.nodes) and all(
            item.outcome == "verified" for item in self.nodes
        )

    def as_dict(self) -> dict[str, object]:
        return {
            **_proof_payload(self.source_sha256, self.nodes),
            "digest": self.digest,
            "integrity_valid": self.verify_integrity(),
            "accepted": self.accepted,
            "verified_mask": self.verified_mask,
        }


@dataclass(frozen=True, slots=True)
class SemanticSecurityDiagnostic:
    code: str
    message: str
    subject: str
    severity: str = "error"

    def as_dict(self) -> dict[str, str]:
        return {
            "code": self.code,
            "message": self.message,
            "subject": self.subject,
            "severity": self.severity,
        }


@dataclass(frozen=True, slots=True)
class EffectRowConstraint:
    subject: str
    required: EffectRow
    declared: EffectRow


@dataclass(frozen=True, slots=True)
class SemanticSecurityReport:
    filename: str
    static_result: Any
    type_solution: TypeSolution | None
    effect_bindings: tuple[tuple[str, tuple[str, ...]], ...]
    proof_ir: ProofIR
    diagnostics: tuple[SemanticSecurityDiagnostic, ...]
    authorized_actions: tuple[str, ...]

    @property
    def ok(self) -> bool:
        return (
            bool(self.static_result.ok)
            and self.proof_ir.verify_integrity()
            and not any(item.outcome == "rejected" for item in self.proof_ir.nodes)
            and not any(item.severity == "error" for item in self.diagnostics)
        )

    def as_dict(self) -> dict[str, object]:
        return {
            "schema": "reaper.semantic-security-report.v1",
            "ok": self.ok,
            "file": self.filename,
            "typecheck": self.static_result.as_dict(),
            "type_solution": self.type_solution.as_dict() if self.type_solution else {},
            "effect_bindings": {name: list(labels) for name, labels in self.effect_bindings},
            "authorized_actions": list(self.authorized_actions),
            "proof_ir": self.proof_ir.as_dict(),
            "diagnostics": [item.as_dict() for item in self.diagnostics],
        }


def analyze_source(
    source: str,
    filename: str = "<memory>",
    *,
    type_variables: Iterable[str] = (),
    type_equations: Iterable[TypeEquation] = (),
    effect_constraints: Iterable[EffectRowConstraint] = (),
    capability_ledger: AffineCapabilityLedger | None = None,
    capability_uses: Iterable[CapabilityUse] = (),
) -> SemanticSecurityReport:
    """Run Reaper's source checker and produce one integrated proof report."""
    if not isinstance(source, str):
        raise TypeError("source must be text")
    from .typecheck import check_source

    checked = check_source(source, filename)
    source_digest = hashlib.sha256(source.encode("utf-8")).hexdigest()
    diagnostics: list[SemanticSecurityDiagnostic] = []
    nodes: list[ProofNode] = []

    type_errors = [
        item for item in checked.diagnostics
        if item.code.startswith("RPR-T") and item.severity == "error"
    ]
    nodes.append(_proof_node(
        "type", "source-typecheck",
        "rejected" if type_errors else "verified",
        {"diagnostic_count": len(type_errors), "engine": "Reaper TypeChecker"},
    ))

    ownership_issues = [
        item for item in checked.diagnostics
        if item.code.startswith("RPR-O") and item.severity in {"error", "warning"}
    ]
    nodes.append(_proof_node(
        "ownership", "source-resource-ownership",
        "rejected" if ownership_issues else "verified",
        {"diagnostic_count": len(ownership_issues), "engine": "Reaper ownership checker"},
    ))

    solution: TypeSolution | None = None
    equations = tuple(type_equations)
    if equations:
        try:
            solution = TypeConstraintSolver(type_variables).solve(equations)
            nodes.append(_proof_node(
                "type", "explicit-type-constraints", "verified",
                {"equation_count": len(equations), "substitutions": json.dumps(solution.as_dict(), sort_keys=True)},
            ))
        except (TypeConstraintError, TypeError, ValueError) as error:
            code = error.code if isinstance(error, SemanticSecurityError) else "RPR-TS0003"
            diagnostics.append(SemanticSecurityDiagnostic(code, str(error), "explicit-type-constraints"))
            nodes.append(_proof_node("type", "explicit-type-constraints", "rejected", {"error": str(error)}))

    effect_solver = EffectRowSolver()
    effect_constraints_to_check: list[EffectRowConstraint] = list(effect_constraints)
    for summary in checked.function_effects:
        if summary.declared_effects is None:
            if summary.inferred_effects:
                nodes.append(_proof_node(
                    "effect-row", f"function:{summary.name}", "unverified",
                    {"inferred": ",".join(summary.inferred_effects), "declared": "none"},
                ))
            continue
        effect_constraints_to_check.append(EffectRowConstraint(
            f"function:{summary.name}",
            EffectRow(tuple(summary.inferred_effects)),
            EffectRow(tuple(summary.declared_effects)),
        ))

    for constraint in effect_constraints_to_check:
        try:
            effect_solver.require_subset(constraint.required, constraint.declared, subject=constraint.subject)
            nodes.append(_proof_node(
                "effect-row", constraint.subject, "verified",
                {
                    "required": ",".join(constraint.required.labels),
                    "declared": ",".join(constraint.declared.labels),
                    "tail": constraint.declared.tail or "",
                },
            ))
        except EffectRowError as error:
            diagnostics.append(SemanticSecurityDiagnostic(error.code, str(error), constraint.subject))
            nodes.append(_proof_node(
                "effect-row", constraint.subject, "rejected",
                {"required": ",".join(constraint.required.labels), "declared": ",".join(constraint.declared.labels)},
            ))

    uses = tuple(capability_uses)
    if uses and capability_ledger is None:
        diagnostics.append(SemanticSecurityDiagnostic(
            "RPR-CAP0001", "capability uses require an AffineCapabilityLedger", "capability-uses"
        ))
        for index, _ in enumerate(uses):
            nodes.append(_proof_node("capability", f"use:{index}", "rejected", {"reason": "missing ledger"}))
    elif capability_ledger is not None:
        for index, use in enumerate(uses):
            subject = f"{use.principal}:{use.resource}:{use.action}"
            try:
                decision = capability_ledger.consume(use)
                nodes.append(_proof_node(
                    "capability", subject, "verified",
                    {"principal": decision.principal, "resource": decision.resource, "action": decision.action,
                     "mode": "affine" if use.affine else "reusable"},
                ))
            except CapabilityDenied as error:
                diagnostics.append(SemanticSecurityDiagnostic("RPR-CAP0002", str(error), subject))
                nodes.append(_proof_node("capability", subject + f":{index}", "rejected", {"reason": str(error)}))

    proof_ir = ProofIR.create(source_digest, nodes)
    return SemanticSecurityReport(
        filename,
        checked,
        solution,
        effect_solver.bindings,
        proof_ir,
        tuple(diagnostics),
        tuple(item.subject for item in nodes if item.kind == "capability" and item.outcome == "verified"),
    )


_EFFECT_BITS = MappingProxyType({
    "bridge": 1 << 0, "clock": 1 << 1, "console": 1 << 2, "ffi": 1 << 3,
    "filesystem": 1 << 4, "hardware": 1 << 5, "memory": 1 << 6, "network": 1 << 7,
    "process": 1 << 8, "random": 1 << 9, "security": 1 << 10, "ui": 1 << 11,
})

_CAPABILITY_ACTION_BITS = MappingProxyType({
    "bridge-invoke": 1 << 0, "clock-read": 1 << 1, "console-input": 1 << 2,
    "console-output": 1 << 3, "ffi-invoke": 1 << 4, "filesystem-read": 1 << 5,
    "filesystem-write": 1 << 6, "hardware-access": 1 << 7, "memory-allocate": 1 << 8,
    "memory-unsafe": 1 << 9, "network-connect": 1 << 10, "process-spawn": 1 << 11,
    "random-read": 1 << 12, "security-authorize": 1 << 13, "ui-update": 1 << 14,
})


def _mask(values: Iterable[str], mapping: Mapping[str, int], label: str) -> int:
    if isinstance(values, (str, bytes)):
        raise TypeError(f"{label} must be a sequence of names, not text")
    try:
        items = tuple(values)
    except TypeError as error:
        raise TypeError(f"{label} must be iterable") from error
    if any(not isinstance(item, str) for item in items):
        raise ValueError(f"{label} names must be text")
    if len(items) > len(mapping) or len(set(items)) != len(items):
        raise ValueError(f"{label} contains duplicates or exceeds its finite vocabulary")
    unknown = sorted(item for item in items if item not in mapping)
    if unknown:
        raise ValueError(f"unknown {label}: " + ", ".join(unknown))
    return sum(mapping[item] for item in items)


def effect_mask(effects: Iterable[str]) -> int:
    return _mask(effects, _EFFECT_BITS, "source effect")


def capability_mask(actions: Iterable[str]) -> int:
    return _mask(actions, _CAPABILITY_ACTION_BITS, "native capability action")


@dataclass(frozen=True, slots=True)
class NativeGateConfig:
    declared_effects: int
    granted_effects: int
    granted_capabilities: int
    affine_capabilities: int
    verified_proofs: int

    def as_dict(self) -> dict[str, int]:
        return {
            "declared_effects": self.declared_effects,
            "granted_effects": self.granted_effects,
            "granted_capabilities": self.granted_capabilities,
            "affine_capabilities": self.affine_capabilities,
            "verified_proofs": self.verified_proofs,
        }


def build_native_gate_config(
    report: SemanticSecurityReport,
    *,
    declared_effects: Iterable[str],
    granted_effects: Iterable[str],
    granted_capability_actions: Iterable[str],
    affine_capability_actions: Iterable[str] = (),
) -> NativeGateConfig:
    """Encode a verified semantic report for the C17 host-side admission gate."""
    if not isinstance(report, SemanticSecurityReport) or not report.ok:
        raise ValueError("native gate configuration requires a successful semantic report")
    if not report.proof_ir.verify_integrity():
        raise ValueError("proof IR integrity check failed")
    granted_caps = capability_mask(granted_capability_actions)
    affine_caps = capability_mask(affine_capability_actions)
    if affine_caps & ~granted_caps:
        raise ValueError("affine capabilities must be a subset of granted capabilities")
    return NativeGateConfig(
        effect_mask(declared_effects),
        effect_mask(granted_effects),
        granted_caps,
        affine_caps,
        report.proof_ir.verified_mask,
    )


__all__ = [
    "AffineCapabilityError", "AffineCapabilityLedger", "CapabilityUse",
    "EffectRow", "EffectRowConstraint", "EffectRowError", "EffectRowSolver",
    "NativeGateConfig", "ProofIR", "ProofNode", "SemanticSecurityDiagnostic",
    "SemanticSecurityError", "SemanticSecurityReport", "TypeConstraintError",
    "TypeConstraintSolver", "TypeEquation", "TypeSolution", "analyze_source",
    "build_native_gate_config", "capability_mask", "effect_mask",
]
