"""Provenance-aware ledger for hypotheses and research-sample assessments."""
from __future__ import annotations
import hashlib, json, math, re
from dataclasses import asdict, dataclass
from datetime import datetime, timezone
from typing import Any, Mapping

SCHEMA = "kaskad.research-ledger.v1"
ZERO = "0" * 64
_ID = re.compile(r"^[a-z0-9][a-z0-9._-]{1,63}$")
_HASH = re.compile(r"^[0-9a-f]{64}$")
_STATES = {"proposed", "reviewed", "contested", "unresolved", "withdrawn"}
_RELATIONS = {"supports", "contradicts", "contextualizes"}

class ResearchLedgerError(ValueError):
    """Invalid hypothesis, evidence, or sample assessment."""

def _text(v: Any, name: str, limit: int) -> str:
    if not isinstance(v, str):
        raise ResearchLedgerError(f"{name} must be text")
    v = v.strip()
    if not v or len(v) > limit or "\x00" in v:
        raise ResearchLedgerError(f"{name} is empty or exceeds {limit} characters")
    return v

def _id(v: Any, name: str) -> str:
    v = _text(v, name, 64)
    if not _ID.fullmatch(v):
        raise ResearchLedgerError(f"{name} must be a bounded lowercase identifier")
    return v

def _time(v: Any, name: str) -> str:
    v = _text(v, name, 64)
    try:
        d = datetime.fromisoformat(v[:-1] + "+00:00" if v.endswith("Z") else v)
    except ValueError as e:
        raise ResearchLedgerError(f"{name} must be an ISO-8601 timestamp") from e
    if d.tzinfo is None or d.utcoffset() is None:
        raise ResearchLedgerError(f"{name} must include a timezone")
    return d.astimezone(timezone.utc).isoformat().replace("+00:00", "Z")

def _json(v: Any) -> str:
    try:
        return json.dumps(v, ensure_ascii=False, sort_keys=True, separators=(",", ":"), allow_nan=False)
    except (TypeError, ValueError) as e:
        raise ResearchLedgerError("record must contain finite JSON values") from e

def _sha(v: Any) -> str:
    v = _text(v, "source_sha256", 64).lower()
    if not _HASH.fullmatch(v):
        raise ResearchLedgerError("source_sha256 must be a SHA-256 digest")
    return v

@dataclass(frozen=True, slots=True)
class Hypothesis:
    hypothesis_id: str
    statement: str
    scope: str
    status: str
    created_at_utc: str
    revision: int = 1

@dataclass(frozen=True, slots=True)
class Evidence:
    evidence_id: str
    hypothesis_id: str
    relation: str
    source_ref: str
    source_sha256: str
    method_ref: str
    observed_at_utc: str
    measurement_state: str
    uncertainty: float | None

@dataclass(frozen=True, slots=True)
class SampleAssessment:
    sample_id: str
    protocol_id: str
    assessment: str
    measured_at_utc: str
    metric_values: dict[str, float]
    source_sha256: str
    scope: str = "research_sample_quality_only"

class ResearchLedger:
    """In-memory event-sourced registry; review status never follows automatically from evidence."""
    def __init__(self) -> None:
        self.hypotheses: dict[str, Hypothesis] = {}
        self.evidence: dict[str, Evidence] = {}
        self.samples: dict[str, SampleAssessment] = {}
        self.events: list[dict[str, Any]] = []
        self.head = ZERO

    def _append(self, kind: str, payload: Mapping[str, Any]) -> None:
        if len(self.events) >= 100_000:
            raise ResearchLedgerError("event limit exceeded")
        body = _json(dict(payload))
        digest = hashlib.sha256(f"{self.head}\n{kind}\n{body}".encode()).hexdigest()
        self.events.append({"sequence": len(self.events)+1, "event_type": kind,
                            "payload": json.loads(body), "previous_sha256": self.head,
                            "event_sha256": digest})
        self.head = digest

    def add_hypothesis(self, hypothesis_id: str, statement: str, scope: str, *,
                       created_at_utc: str, status: str = "proposed") -> Hypothesis:
        key = _id(hypothesis_id, "hypothesis_id")
        if key in self.hypotheses: raise ResearchLedgerError(f"duplicate hypothesis: {key}")
        if status not in _STATES: raise ResearchLedgerError("unsupported status")
        item = Hypothesis(key, _text(statement, "statement", 4096),
                          _text(scope, "scope", 512), status, _time(created_at_utc, "created_at_utc"))
        self._append("hypothesis.created", asdict(item))
        self.hypotheses[key] = item
        return item

    def add_evidence(self, evidence_id: str, hypothesis_id: str, *, relation: str,
                     source_ref: str, source_sha256: str, method_ref: str,
                     observed_at_utc: str, measurement_state: str = "measured",
                     uncertainty: float | None = None) -> Evidence:
        key, target = _id(evidence_id, "evidence_id"), _id(hypothesis_id, "hypothesis_id")
        if key in self.evidence: raise ResearchLedgerError(f"duplicate evidence: {key}")
        if target not in self.hypotheses: raise ResearchLedgerError(f"unknown hypothesis: {target}")
        if relation not in _RELATIONS: raise ResearchLedgerError("unsupported evidence relation")
        if measurement_state not in {"measured", "estimated", "simulated", "inferred"}:
            raise ResearchLedgerError("unsupported measurement_state")
        u = None
        if uncertainty is not None:
            if isinstance(uncertainty, bool) or not isinstance(uncertainty, (int, float)) or not math.isfinite(float(uncertainty)) or uncertainty < 0:
                raise ResearchLedgerError("uncertainty must be finite and non-negative")
            u = float(uncertainty)
        item = Evidence(key, target, relation, _id(source_ref, "source_ref"),
                        _sha(source_sha256), _id(method_ref, "method_ref"),
                        _time(observed_at_utc, "observed_at_utc"), measurement_state, u)
        self._append("evidence.attached", asdict(item))
        self.evidence[key] = item
        return item

    def review_hypothesis(self, hypothesis_id: str, status: str, *,
                          reason: str, reviewed_at_utc: str) -> Hypothesis:
        key = _id(hypothesis_id, "hypothesis_id")
        old = self.hypotheses.get(key)
        if old is None: raise ResearchLedgerError(f"unknown hypothesis: {key}")
        if status not in _STATES: raise ResearchLedgerError("unsupported status")
        item = Hypothesis(old.hypothesis_id, old.statement, old.scope, status,
                          old.created_at_utc, old.revision + 1)
        self._append("hypothesis.reviewed", {"hypothesis_id":key, "from":old.status,
            "to":status, "reason":_text(reason,"reason",1024),
            "reviewed_at_utc":_time(reviewed_at_utc,"reviewed_at_utc"),
            "revision":item.revision})
        self.hypotheses[key] = item
        return item

    def add_sample_assessment(self, sample_id: str, protocol_id: str, assessment: str, *,
                              measured_at_utc: str, metric_values: Mapping[str, float],
                              source_sha256: str) -> SampleAssessment:
        key = _id(sample_id, "sample_id")
        if key in self.samples: raise ResearchLedgerError(f"duplicate sample: {key}")
        if assessment not in {"PASS", "FAIL", "INDETERMINATE"}:
            raise ResearchLedgerError("assessment must be PASS, FAIL, or INDETERMINATE")
        if not isinstance(metric_values, Mapping) or not 1 <= len(metric_values) <= 64:
            raise ResearchLedgerError("metric_values must contain 1..64 values")
        metrics = {}
        for name, value in metric_values.items():
            name = _id(name, "metric key")
            if isinstance(value, bool) or not isinstance(value, (int,float)) or not math.isfinite(float(value)):
                raise ResearchLedgerError(f"metric {name} must be finite numeric data")
            metrics[name] = float(value)
        item = SampleAssessment(key, _id(protocol_id,"protocol_id"), assessment,
            _time(measured_at_utc,"measured_at_utc"), dict(sorted(metrics.items())), _sha(source_sha256))
        self._append("sample.assessed", asdict(item))
        self.samples[key] = item
        return item

    def evidence_for(self, hypothesis_id: str) -> list[Evidence]:
        key = _id(hypothesis_id, "hypothesis_id")
        if key not in self.hypotheses: raise ResearchLedgerError(f"unknown hypothesis: {key}")
        return sorted((v for v in self.evidence.values() if v.hypothesis_id == key), key=lambda v:v.evidence_id)

    def verify_chain(self) -> bool:
        previous = ZERO
        for seq, event in enumerate(self.events, 1):
            if event.get("sequence") != seq or event.get("previous_sha256") != previous: return False
            digest = hashlib.sha256(f"{previous}\n{event.get('event_type')}\n{_json(event.get('payload'))}".encode()).hexdigest()
            if digest != event.get("event_sha256"): return False
            previous = digest
        return previous == self.head

    def snapshot(self) -> dict[str, Any]:
        body = {"schema":SCHEMA, "hypotheses":[asdict(self.hypotheses[k]) for k in sorted(self.hypotheses)],
                "evidence":[asdict(self.evidence[k]) for k in sorted(self.evidence)],
                "sample_assessments":[asdict(self.samples[k]) for k in sorted(self.samples)],
                "events":list(self.events), "head_sha256":self.head,
                "semantics":{"evidence_does_not_auto_promote_status":True,
                    "sample_pass_is_not_clinical_authorization":True,
                    "consciousness_continuity_claimed":False}}
        body["snapshot_sha256"] = hashlib.sha256(_json(body).encode()).hexdigest()
        return body
