"""Deterministic, provenance-aware execution plans for Kaskad research work.

A successful computation records a reproducible result; it does not prove a
mathematical claim. Proof status remains owned by the independent review ledger.
"""
from __future__ import annotations

from dataclasses import asdict, dataclass
import hashlib
import json
import math
import re
from collections import defaultdict, deque
from typing import Any, Mapping, Sequence

SCHEMA = "kaskad.computation-plan.v1"
_ID = re.compile(r"^[a-z0-9][a-z0-9._-]{1,63}$")
_SHA = re.compile(r"^[0-9a-f]{64}$")
_ALLOWED_KINDS = frozenset({
    "exact_arithmetic", "symbolic_transform", "finite_enumeration",
    "property_check", "numerical_experiment", "counterexample_search",
})
_TERMINAL = frozenset({"computed", "failed", "cancelled"})


class ComputationPlanError(ValueError):
    """Invalid plan, dependency graph, resource budget, or result envelope."""


def _text(value: Any, field: str, maximum: int = 240) -> str:
    if not isinstance(value, str):
        raise ComputationPlanError(f"{field} must be text")
    value = value.strip()
    if not value or len(value) > maximum or "\x00" in value:
        raise ComputationPlanError(f"{field} must contain 1..{maximum} characters")
    return value


def _identifier(value: Any, field: str = "identifier") -> str:
    value = _text(value, field, 64)
    if not _ID.fullmatch(value):
        raise ComputationPlanError(f"{field} must be a lowercase stable identifier")
    return value


def _digest(value: Any, field: str) -> str:
    value = _text(value, field, 64).lower()
    if not _SHA.fullmatch(value):
        raise ComputationPlanError(f"{field} must be a SHA-256 digest")
    return value


def canonical_json(value: Any) -> str:
    try:
        return json.dumps(value, ensure_ascii=False, sort_keys=True,
                          separators=(",", ":"), allow_nan=False)
    except (TypeError, ValueError) as exc:
        raise ComputationPlanError("payload must be finite canonical JSON") from exc


def sha256_json(value: Any) -> str:
    return hashlib.sha256(canonical_json(value).encode("utf-8")).hexdigest()


@dataclass(frozen=True, slots=True)
class InputArtifact:
    artifact_id: str
    sha256: str
    media_type: str
    source_ref: str
    byte_size: int

    def __post_init__(self) -> None:
        object.__setattr__(self, "artifact_id", _identifier(self.artifact_id, "artifact_id"))
        object.__setattr__(self, "sha256", _digest(self.sha256, "sha256"))
        object.__setattr__(self, "media_type", _text(self.media_type, "media_type", 120))
        object.__setattr__(self, "source_ref", _text(self.source_ref, "source_ref", 512))
        if type(self.byte_size) is not int or self.byte_size < 0:
            raise ComputationPlanError("byte_size must be a non-negative integer")


@dataclass(frozen=True, slots=True)
class ResourceBudget:
    max_steps: int = 1_000_000
    max_memory_bytes: int = 256 * 1024 * 1024
    max_wall_seconds: float = 60.0
    max_output_bytes: int = 4 * 1024 * 1024

    def __post_init__(self) -> None:
        for name in ("max_steps", "max_memory_bytes", "max_output_bytes"):
            value = getattr(self, name)
            if type(value) is not int or value <= 0:
                raise ComputationPlanError(f"{name} must be a positive integer")
        if (isinstance(self.max_wall_seconds, bool)
                or not isinstance(self.max_wall_seconds, (int, float))
                or not math.isfinite(self.max_wall_seconds)
                or self.max_wall_seconds <= 0.0
                or self.max_wall_seconds > 86_400.0):
            raise ComputationPlanError("max_wall_seconds must be finite and in (0, 86400]")


@dataclass(frozen=True, slots=True)
class ComputationTask:
    task_id: str
    kind: str
    operation: str
    dependencies: tuple[str, ...]
    input_refs: tuple[str, ...]
    parameters: Mapping[str, Any]
    budget: ResourceBudget = ResourceBudget()

    def __post_init__(self) -> None:
        object.__setattr__(self, "task_id", _identifier(self.task_id, "task_id"))
        if self.kind not in _ALLOWED_KINDS:
            raise ComputationPlanError(f"unsupported computation kind: {self.kind}")
        object.__setattr__(self, "operation", _text(self.operation, "operation", 160))
        if len(set(self.dependencies)) != len(self.dependencies):
            raise ComputationPlanError(f"{self.task_id}: duplicate dependency")
        for dependency in self.dependencies:
            _identifier(dependency, "dependency")
        if len(set(self.input_refs)) != len(self.input_refs):
            raise ComputationPlanError(f"{self.task_id}: duplicate input reference")
        for reference in self.input_refs:
            _identifier(reference, "input reference")
        if not isinstance(self.parameters, Mapping):
            raise ComputationPlanError("task parameters must be a mapping")
        canonical_json(dict(self.parameters))


@dataclass(frozen=True, slots=True)
class ComputationPlan:
    plan_id: str
    purpose: str
    created_at_utc: str
    inputs: tuple[InputArtifact, ...]
    tasks: tuple[ComputationTask, ...]
    root_claim_ref: str
    assumptions: tuple[str, ...] = ()
    budget: ResourceBudget = ResourceBudget()

    def __post_init__(self) -> None:
        object.__setattr__(self, "plan_id", _identifier(self.plan_id, "plan_id"))
        object.__setattr__(self, "purpose", _text(self.purpose, "purpose", 2000))
        object.__setattr__(self, "created_at_utc", _text(self.created_at_utc, "created_at_utc", 64))
        object.__setattr__(self, "root_claim_ref", _text(self.root_claim_ref, "root_claim_ref", 512))
        for assumption in self.assumptions:
            _text(assumption, "assumption", 1000)


@dataclass(frozen=True, slots=True)
class TaskResult:
    task_id: str
    status: str
    started_at_utc: str
    finished_at_utc: str
    output: Any
    output_sha256: str
    steps_used: int
    memory_peak_bytes: int
    wall_seconds: float
    environment_ref: str

    def __post_init__(self) -> None:
        object.__setattr__(self, "task_id", _identifier(self.task_id, "task_id"))
        if self.status not in _TERMINAL:
            raise ComputationPlanError("result status must be computed, failed or cancelled")
        _text(self.started_at_utc, "started_at_utc", 64)
        _text(self.finished_at_utc, "finished_at_utc", 64)
        _digest(self.output_sha256, "output_sha256")
        _text(self.environment_ref, "environment_ref", 512)
        for field in ("steps_used", "memory_peak_bytes"):
            value = getattr(self, field)
            if type(value) is not int or value < 0:
                raise ComputationPlanError(f"{field} must be a non-negative integer")
        if (isinstance(self.wall_seconds, bool)
                or not isinstance(self.wall_seconds, (int, float))
                or not math.isfinite(self.wall_seconds) or self.wall_seconds < 0.0):
            raise ComputationPlanError("wall_seconds must be finite and non-negative")
        if sha256_json(self.output) != self.output_sha256:
            raise ComputationPlanError("output digest does not match canonical output")


@dataclass(frozen=True, slots=True)
class PlanValidation:
    valid: bool
    topological_order: tuple[str, ...]
    errors: tuple[str, ...]
    warnings: tuple[str, ...]
    plan_sha256: str | None

    def to_dict(self) -> dict[str, Any]:
        return asdict(self)


def _topological_order(tasks: Sequence[ComputationTask]) -> tuple[str, ...]:
    by_id = {task.task_id: task for task in tasks}
    if len(by_id) != len(tasks):
        raise ComputationPlanError("task identifiers must be unique")
    indegree = {task.task_id: 0 for task in tasks}
    children: dict[str, list[str]] = defaultdict(list)
    for task in tasks:
        for dependency in task.dependencies:
            if dependency not in by_id:
                raise ComputationPlanError(
                    f"{task.task_id}: unknown dependency {dependency}"
                )
            if dependency == task.task_id:
                raise ComputationPlanError(f"{task.task_id}: task cannot depend on itself")
            indegree[task.task_id] += 1
            children[dependency].append(task.task_id)

    ready = deque(sorted(task_id for task_id, degree in indegree.items() if degree == 0))
    order: list[str] = []
    while ready:
        current = ready.popleft()
        order.append(current)
        for child in sorted(children[current]):
            indegree[child] -= 1
            if indegree[child] == 0:
                ready.append(child)
    if len(order) != len(tasks):
        cyclic = sorted(task_id for task_id, degree in indegree.items() if degree > 0)
        raise ComputationPlanError(f"dependency cycle detected: {', '.join(cyclic)}")
    return tuple(order)


def plan_payload(plan: ComputationPlan) -> dict[str, Any]:
    return {
        "schema": SCHEMA,
        "plan": {
            "id": plan.plan_id,
            "purpose": plan.purpose,
            "created_at_utc": plan.created_at_utc,
            "root_claim_ref": plan.root_claim_ref,
            "assumptions": list(plan.assumptions),
            "budget": asdict(plan.budget),
            "inputs": [asdict(item) for item in sorted(plan.inputs, key=lambda x: x.artifact_id)],
            "tasks": [
                {
                    "task_id": task.task_id,
                    "kind": task.kind,
                    "operation": task.operation,
                    "dependencies": sorted(task.dependencies),
                    "input_refs": sorted(task.input_refs),
                    "parameters": dict(task.parameters),
                    "budget": asdict(task.budget),
                }
                for task in sorted(plan.tasks, key=lambda x: x.task_id)
            ],
        },
    }


def validate_plan(plan: ComputationPlan) -> PlanValidation:
    errors: list[str] = []
    warnings: list[str] = []
    input_ids = [item.artifact_id for item in plan.inputs]
    if len(input_ids) != len(set(input_ids)):
        errors.append("input artifact identifiers must be unique")
    input_set = set(input_ids)
    total_bytes = sum(item.byte_size for item in plan.inputs)
    if total_bytes > plan.budget.max_memory_bytes:
        warnings.append("input artifact bytes exceed the memory budget; stream inputs instead")
    for task in plan.tasks:
        unknown = sorted(set(task.input_refs) - input_set)
        if unknown:
            errors.append(f"{task.task_id}: unknown input references: {', '.join(unknown)}")
        if task.budget.max_steps > plan.budget.max_steps:
            errors.append(f"{task.task_id}: task step budget exceeds plan budget")
        if task.budget.max_memory_bytes > plan.budget.max_memory_bytes:
            errors.append(f"{task.task_id}: task memory budget exceeds plan budget")
        if task.budget.max_wall_seconds > plan.budget.max_wall_seconds:
            errors.append(f"{task.task_id}: task time budget exceeds plan budget")
    try:
        order = _topological_order(plan.tasks)
    except ComputationPlanError as exc:
        order = ()
        errors.append(str(exc))
    if not plan.tasks:
        errors.append("plan must contain at least one task")
    if not plan.assumptions:
        warnings.append("no explicit assumptions were recorded")
    digest = None
    if not errors:
        digest = sha256_json(plan_payload(plan))
    return PlanValidation(not errors, order, tuple(errors), tuple(warnings), digest)


def validate_result(task: ComputationTask, result: TaskResult) -> tuple[str, ...]:
    """Check a task result against the declared budget; never infer proof status."""
    errors: list[str] = []
    if result.task_id != task.task_id:
        errors.append("result task id does not match task definition")
    if result.steps_used > task.budget.max_steps:
        errors.append("result exceeded step budget")
    if result.memory_peak_bytes > task.budget.max_memory_bytes:
        errors.append("result exceeded memory budget")
    if result.wall_seconds > task.budget.max_wall_seconds:
        errors.append("result exceeded wall-time budget")
    if len(canonical_json(result.output).encode("utf-8")) > task.budget.max_output_bytes:
        errors.append("result exceeded output-byte budget")
    return tuple(errors)


def validate_result_chain(
    plan: ComputationPlan, results: Sequence[TaskResult]
) -> tuple[str, ...]:
    """Validate unique task outputs and dependency completion ordering."""
    report = validate_plan(plan)
    if not report.valid:
        return ("cannot validate results for an invalid plan",)
    errors: list[str] = []
    tasks = {task.task_id: task for task in plan.tasks}
    by_id: dict[str, TaskResult] = {}
    for result in results:
        if result.task_id not in tasks:
            errors.append(f"result refers to unknown task: {result.task_id}")
        elif result.task_id in by_id:
            errors.append(f"duplicate result for task: {result.task_id}")
        else:
            by_id[result.task_id] = result
            errors.extend(
                f"{result.task_id}: {message}"
                for message in validate_result(tasks[result.task_id], result)
            )
    for task_id in report.topological_order:
        task = tasks[task_id]
        result = by_id.get(task_id)
        if result is None:
            errors.append(f"missing result for task: {task_id}")
            continue
        for dependency in task.dependencies:
            parent = by_id.get(dependency)
            if parent is None or parent.status != "computed":
                errors.append(f"{task_id}: dependency {dependency} did not compute successfully")
        if result.status != "computed" and any(
            child.task_id in by_id and child.status == "computed" and task_id in tasks[child.task_id].dependencies
            for child in by_id.values()
        ):
            errors.append(f"{task_id}: failed dependency has a computed descendant")
    return tuple(dict.fromkeys(errors))


def result_chain_payload(
    plan: ComputationPlan, results: Sequence[TaskResult]
) -> dict[str, Any]:
    errors = validate_result_chain(plan, results)
    if errors:
        raise ComputationPlanError("; ".join(errors))
    validation = validate_plan(plan)
    ordered = {item.task_id: item for item in results}
    return {
        "schema": "kaskad.computation-results.v1",
        "plan_sha256": validation.plan_sha256,
        "results": [asdict(ordered[task_id]) for task_id in validation.topological_order],
        "evidence_boundary": (
            "Computed outputs are reproducible computational evidence only. "
            "They do not upgrade a hypothesis to a theorem or replace independent proof review."
        ),
    }
