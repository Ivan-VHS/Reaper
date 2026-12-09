"""Read-only semantic profiles and difference analysis for Reaper Semantic IR.

The seven names are metaphorical analysis modes from the language-functions
proposal. They do not add source keywords, runtime intrinsics or NLP claims.
"""
from __future__ import annotations

from collections import Counter
from dataclasses import dataclass
import hashlib
import json
import math
from typing import Any, Mapping

from .semantic_ir import (
    FunctionSignature,
    IRCall,
    IRIndex,
    IRIntrinsic,
    IRList,
    IRLiteral,
    IRNode,
    IRTypeCheckResult,
    IRVar,
    NodeOrigin,
    SEMANTIC_IR_VERSION,
    SemanticIR,
    analyze_expression_source,
    verify_semantic_ir,
)
from .source import SourceSpan


LANGUAGE_FUNCTIONS_VERSION = 1
LANGUAGE_FUNCTIONS_SCHEMA = "reaper.language-functions/v1"
LANGUAGE_DIFFERENCE_SCHEMA = "reaper.language-function-diff/v1"

MAX_IR_NODES = 100_000
MAX_IR_DEPTH = 512
MAX_PROFILE_OBSERVATIONS = 256
MAX_BARRAGE_OBSERVATIONS = 128
MAX_DISTINCT_SYMBOLS = 4_096

MetricValue = str | int | float | bool


class LanguageFunctionAnalysisError(ValueError):
    """The requested analysis exceeds its contract or receives invalid input."""


@dataclass(frozen=True, slots=True)
class _Visit:
    node: IRNode
    depth: int
    child_count: int


@dataclass(frozen=True, slots=True)
class LanguageFunctionObservation:
    category: str
    node_id: int
    node_kind: str
    span: SourceSpan
    details: tuple[tuple[str, MetricValue], ...] = ()
    related_spans: tuple[SourceSpan, ...] = ()

    def as_dict(self) -> dict[str, Any]:
        return {
            "category": self.category,
            "node_id": self.node_id,
            "node_kind": self.node_kind,
            "span": _span_data(self.span),
            "related_spans": [_span_data(item) for item in self.related_spans],
            "details": dict(self.details),
        }


@dataclass(frozen=True, slots=True)
class LanguageFunctionProfile:
    id: str
    label: str
    focus: str
    metrics: tuple[tuple[str, MetricValue], ...]
    observations: tuple[LanguageFunctionObservation, ...] = ()
    observations_total: int = 0
    symbols: tuple[str, ...] = ()
    symbols_truncated: bool = False

    def metric(self, name: str) -> MetricValue:
        for key, value in self.metrics:
            if key == name:
                return value
        raise KeyError(name)

    def as_dict(self) -> dict[str, Any]:
        return {
            "id": self.id,
            "label": self.label,
            "focus": self.focus,
            "metrics": dict(self.metrics),
            "observations_total": self.observations_total,
            "observations_truncated": self.observations_total > len(self.observations),
            "observations": [item.as_dict() for item in self.observations],
            "symbols": list(self.symbols),
            "symbols_truncated": self.symbols_truncated,
        }


@dataclass(frozen=True, slots=True)
class LanguageFunctionReport:
    schema: str
    version: int
    source_name: str
    node_count: int
    normalized_fingerprint: str
    profiles: tuple[LanguageFunctionProfile, ...]

    def profile(self, category_id: str) -> LanguageFunctionProfile:
        for item in self.profiles:
            if item.id == category_id:
                return item
        raise KeyError(category_id)

    def as_dict(self) -> dict[str, Any]:
        return {
            "schema": self.schema,
            "version": self.version,
            "source_name": self.source_name,
            "node_count": self.node_count,
            "normalized_fingerprint": self.normalized_fingerprint,
            "profiles": [item.as_dict() for item in self.profiles],
        }


@dataclass(frozen=True, slots=True)
class LanguageFunctionAnalysis:
    report: LanguageFunctionReport
    type_check: IRTypeCheckResult

    @property
    def ok(self) -> bool:
        return self.type_check.ok

    def as_dict(self) -> dict[str, Any]:
        return {
            "ok": self.ok,
            "report": self.report.as_dict(),
            "type_check": {
                "ok": self.type_check.ok,
                "return_type": self.type_check.return_type,
                "diagnostics": [
                    {
                        "code": item.code,
                        "message": item.message,
                        "stage": item.stage,
                        "node_id": item.node_id,
                        "node_kind": item.node_kind,
                        "span": _span_data(item.span),
                    }
                    for item in self.type_check.diagnostics
                ],
            },
        }


@dataclass(frozen=True, slots=True)
class LanguageMetricDifference:
    name: str
    left: int | float
    right: int | float
    delta: int | float

    def as_dict(self) -> dict[str, Any]:
        return {
            "left": self.left,
            "right": self.right,
            "delta": self.delta,
        }


@dataclass(frozen=True, slots=True)
class LanguageCategoryDifference:
    id: str
    same: bool | None
    metrics: tuple[LanguageMetricDifference, ...] = ()
    added: tuple[str, ...] = ()
    removed: tuple[str, ...] = ()

    def as_dict(self) -> dict[str, Any]:
        return {
            "id": self.id,
            "same": self.same,
            "metrics": {
                item.name: item.as_dict()
                for item in self.metrics
            },
            "added": list(self.added),
            "removed": list(self.removed),
        }


@dataclass(frozen=True, slots=True)
class LanguageFunctionDifference:
    schema: str
    left_source: str
    right_source: str
    same_normalized_structure: bool
    categories: tuple[LanguageCategoryDifference, ...]

    def as_dict(self) -> dict[str, Any]:
        return {
            "schema": self.schema,
            "left_source": self.left_source,
            "right_source": self.right_source,
            "same_normalized_structure": self.same_normalized_structure,
            "categories": [item.as_dict() for item in self.categories],
        }


def _span_data(span: SourceSpan) -> dict[str, Any]:
    result = span.to_dict()
    result["source_id"] = span.source_id
    return result


def _children(node: IRNode) -> tuple[IRNode, ...]:
    if isinstance(node, IRList):
        return node.items
    if isinstance(node, IRIndex):
        return (node.collection, node.index)
    if isinstance(node, IRCall):
        return (node.callee, *node.arguments)
    return ()


def _collect(module: SemanticIR) -> tuple[_Visit, ...]:
    if not isinstance(module, SemanticIR):
        raise TypeError("expected a SemanticIR module")
    if type(module.version) is not int or module.version != SEMANTIC_IR_VERSION:
        raise LanguageFunctionAnalysisError(
            f"unsupported SemanticIR version: {module.version}"
        )
    if not isinstance(module.source_name, str) or not module.source_name:
        raise LanguageFunctionAnalysisError("SemanticIR source_name must be non-empty")

    visits: list[_Visit] = []
    seen_ids: set[int] = set()
    stack: list[tuple[IRNode, int]] = [(module.root, 1)]

    while stack:
        node, depth = stack.pop()
        if depth > MAX_IR_DEPTH:
            raise LanguageFunctionAnalysisError(
                f"semantic analysis depth exceeds {MAX_IR_DEPTH}"
            )
        if len(visits) >= MAX_IR_NODES:
            raise LanguageFunctionAnalysisError(
                f"semantic analysis node count exceeds {MAX_IR_NODES}"
            )
        if not isinstance(node, IRNode):
            raise LanguageFunctionAnalysisError("semantic IR child must be an IRNode")
        if type(node) not in (IRVar, IRLiteral, IRIntrinsic, IRList, IRIndex, IRCall):
            raise LanguageFunctionAnalysisError(
                f"unsupported semantic IR node class: {type(node).__name__}"
            )
        if type(node.node_id) is not int or node.node_id <= 0:
            raise LanguageFunctionAnalysisError(
                "semantic IR node ids must be positive integers"
            )
        if node.node_id in seen_ids:
            raise LanguageFunctionAnalysisError(
                "semantic IR must be a tree with unique node ids"
            )
        if not isinstance(node.span, SourceSpan):
            raise LanguageFunctionAnalysisError("every semantic node needs a SourceSpan")
        if not isinstance(node.origin, NodeOrigin):
            raise LanguageFunctionAnalysisError("every semantic node needs a NodeOrigin")
        if node.origin.primary != node.span:
            raise LanguageFunctionAnalysisError(
                "node origin primary span must match its source span"
            )
        if not isinstance(node.origin.related, tuple) or any(
            not isinstance(span, SourceSpan) for span in node.origin.related
        ):
            raise LanguageFunctionAnalysisError(
                "node origin related spans must be an immutable tuple of SourceSpan values"
            )
        if node.inferred_type is not None and not isinstance(node.inferred_type, str):
            raise LanguageFunctionAnalysisError("inferred_type must be text or None")
        if isinstance(node, IRList) and not isinstance(node.items, tuple):
            raise LanguageFunctionAnalysisError("IRList items must be an immutable tuple")
        if isinstance(node, IRCall) and type(node.from_pipe) is not bool:
            raise LanguageFunctionAnalysisError("IRCall.from_pipe must be a boolean")
        if isinstance(node, IRLiteral) and type(node.value) not in (
            type(None), bool, int, float, str
        ):
            raise LanguageFunctionAnalysisError(
                "semantic literals must be scalar None, bool, int, float or str values"
            )
        if isinstance(node, IRLiteral) and type(node.value) is float and not math.isfinite(node.value):
            raise LanguageFunctionAnalysisError("semantic float literals must be finite")

        children = _children(node)
        visits.append(_Visit(node, depth, len(children)))
        seen_ids.add(node.node_id)
        for child in reversed(children):
            stack.append((child, depth + 1))

    # Reuse the canonical verifier after the bounded iterative preflight. The
    # explicit depth ceiling keeps its recursive walk below Python's call limit.
    verify_semantic_ir(module)
    return tuple(visits)


def _fingerprint(visits: tuple[_Visit, ...]) -> str:
    """Hash tree shape and language values while excluding all source locations."""
    digest = hashlib.sha256()
    for visit in visits:
        node = visit.node
        row: dict[str, Any] = {
            "depth": visit.depth,
            "kind": type(node).__name__,
            "children": visit.child_count,
            "inferred_type": node.inferred_type,
        }
        if isinstance(node, IRVar):
            row["name"] = node.name
        elif isinstance(node, IRLiteral):
            row["literal_type"] = type(node.value).__name__
            row["literal_value"] = repr(node.value)
        elif isinstance(node, IRIntrinsic):
            row["intrinsic"] = node.name
        elif isinstance(node, IRCall):
            row["from_pipe"] = node.from_pipe
        encoded = json.dumps(
            row, ensure_ascii=False, sort_keys=True, separators=(",", ":")
        ).encode("utf-8")
        digest.update(encoded)
        digest.update(b"\n")
    return digest.hexdigest()


def _observation(
    category: str,
    visit: _Visit,
    **details: MetricValue,
) -> LanguageFunctionObservation:
    return LanguageFunctionObservation(
        category=category,
        node_id=visit.node.node_id,
        node_kind=type(visit.node).__name__,
        span=visit.node.span,
        details=tuple(sorted(details.items())),
        related_spans=visit.node.origin.related,
    )


def _profile(
    category_id: str,
    label: str,
    focus: str,
    metrics: Mapping[str, MetricValue],
    observations: list[LanguageFunctionObservation],
    observations_total: int,
    *,
    symbols: set[str] | None = None,
) -> LanguageFunctionProfile:
    symbol_values = sorted(symbols or ())
    symbols_truncated = len(symbol_values) > MAX_DISTINCT_SYMBOLS
    if symbols_truncated:
        symbol_values = symbol_values[:MAX_DISTINCT_SYMBOLS]
    return LanguageFunctionProfile(
        id=category_id,
        label=label,
        focus=focus,
        metrics=tuple(metrics.items()),
        observations=tuple(observations[:MAX_PROFILE_OBSERVATIONS]),
        observations_total=observations_total,
        symbols=tuple(symbol_values),
        symbols_truncated=symbols_truncated,
    )


def analyze_language_functions(module: SemanticIR) -> LanguageFunctionReport:
    """Build seven deterministic, read-only profiles from verified SemanticIR v1."""
    visits = _collect(module)
    node_count = len(visits)
    fingerprint = _fingerprint(visits)
    node_kinds = Counter(type(item.node).__name__ for item in visits)
    max_depth = max(item.depth for item in visits)
    max_fanout = max(item.child_count for item in visits)

    mechanics_observations: list[LanguageFunctionObservation] = []
    for item in visits:
        if len(mechanics_observations) < MAX_PROFILE_OBSERVATIONS:
            mechanics_observations.append(
                _observation(
                    "mechanics",
                    item,
                    depth=item.depth,
                    child_count=item.child_count,
                )
            )
    mechanics = _profile(
        "mechanics",
        "Механика",
        "Детерминированная структура, порядок узлов и ветвление SemanticIR.",
        {
            "node_count": node_count,
            "max_depth": max_depth,
            "max_fanout": max_fanout,
            "node_kinds": ",".join(
                f"{key}:{node_kinds[key]}" for key in sorted(node_kinds)
            ),
        },
        mechanics_observations,
        node_count,
    )

    depth_turns = 0
    kind_switches = 0
    previous_direction = 0
    muhanica_observations: list[LanguageFunctionObservation] = []
    muhanica_observations_total = 0
    for index in range(1, node_count):
        previous = visits[index - 1]
        current = visits[index]
        delta = current.depth - previous.depth
        direction = 1 if delta > 0 else -1 if delta < 0 else 0
        if direction and previous_direction and direction != previous_direction:
            depth_turns += 1
            muhanica_observations_total += 1
            if len(muhanica_observations) < MAX_PROFILE_OBSERVATIONS:
                muhanica_observations.append(
                    _observation("muhanica", current, event="depth-direction-turn")
                )
        if direction:
            previous_direction = direction
        if type(previous.node) is not type(current.node):
            kind_switches += 1
            muhanica_observations_total += 1
            if len(muhanica_observations) < MAX_PROFILE_OBSERVATIONS:
                muhanica_observations.append(
                    _observation(
                        "muhanica",
                        current,
                        event="node-kind-switch",
                        previous_kind=type(previous.node).__name__,
                    )
                )
    denominator = max(1, node_count - 1)
    drift_score = round(
        (
            depth_turns / max(1, node_count - 2)
            + kind_switches / denominator
        ) / 2,
        6,
    )
    muhanica = _profile(
        "muhanica",
        "Муханика",
        "Зигзагообразность обхода структуры: смены глубины и типов узлов.",
        {
            "depth_turns": depth_turns,
            "node_kind_switches": kind_switches,
            "drift_score": drift_score,
            "heuristic_only": True,
        },
        muhanica_observations,
        muhanica_observations_total,
    )

    intrinsic_calls = 0
    named_calls = 0
    dynamic_calls = 0
    piped_calls = 0
    call_observations: list[LanguageFunctionObservation] = []
    call_observations_total = 0
    call_symbols: set[str] = set()
    for item in visits:
        node = item.node
        if not isinstance(node, IRCall):
            continue
        if isinstance(node.callee, IRIntrinsic):
            call_kind = "intrinsic"
            name = node.callee.name
            intrinsic_calls += 1
        elif isinstance(node.callee, IRVar):
            call_kind = "named"
            name = node.callee.name
            named_calls += 1
        else:
            call_kind = "dynamic"
            name = "<expression>"
            dynamic_calls += 1
        if node.from_pipe:
            piped_calls += 1
        call_signature = (
            f"{call_kind}:{name}/{len(node.arguments)}/pipe={int(node.from_pipe)}"
        )
        if len(call_symbols) <= MAX_DISTINCT_SYMBOLS:
            call_symbols.add(call_signature)
        call_observations_total += 1
        if len(call_observations) < MAX_PROFILE_OBSERVATIONS:
            call_observations.append(
                _observation(
                    "functionalator",
                    item,
                    call_kind=call_kind,
                    name=name,
                    arity=len(node.arguments),
                    from_pipe=node.from_pipe,
                )
            )
    functionalator = _profile(
        "functionalator",
        "Функционатор",
        "Вызовы и intrinsic-операторы, их арность и pipeline-происхождение.",
        {
            "intrinsic_call_count": intrinsic_calls,
            "named_call_count": named_calls,
            "dynamic_call_count": dynamic_calls,
            "piped_call_count": piped_calls,
            "distinct_call_shapes": len(call_symbols),
        },
        call_observations,
        call_observations_total,
        symbols=call_symbols,
    )

    related_span_count = sum(len(item.node.origin.related) for item in visits)
    typed_node_count = sum(item.node.inferred_type is not None for item in visits)
    anchor_observations: list[LanguageFunctionObservation] = []
    for item in visits:
        if len(anchor_observations) < MAX_PROFILE_OBSERVATIONS:
            anchor_observations.append(
                _observation(
                    "aplyukator",
                    item,
                    inferred_type=item.node.inferred_type or "untyped",
                    related_span_count=len(item.node.origin.related),
                )
            )
    aplyukator = _profile(
        "aplyukator",
        "Аплюкатор",
        "Привязка каждого semantic-узла к точному исходному диапазону и типу.",
        {
            "anchor_count": node_count,
            "related_span_count": related_span_count,
            "typed_node_count": typed_node_count,
            "untyped_node_count": node_count - typed_node_count,
        },
        anchor_observations,
        node_count,
    )

    delocator = _profile(
        "delocator",
        "Делокатор",
        "Нормализованное представление без имени файла, координат и node_id.",
        {
            "location_independent": True,
            "normalized_fingerprint": fingerprint,
            "source_identity_included": False,
        },
        [
            _observation(
                "delocator",
                visits[0],
                fingerprint=fingerprint,
                normalization="source-location-and-node-id-removed",
            )
        ],
        1,
    )

    transform_counts: Counter[str] = Counter()
    conversion_observations: list[LanguageFunctionObservation] = []
    conversion_observations_total = 0
    conversion_symbols: set[str] = set()
    for item in visits:
        node = item.node
        transformation = node.origin.transformation
        if transformation is None and isinstance(node, IRCall) and isinstance(
            node.callee, IRIntrinsic
        ):
            transformation = "operator-lowering"
        if transformation is None:
            continue
        transform_counts[transformation] += 1
        if len(conversion_symbols) <= MAX_DISTINCT_SYMBOLS:
            conversion_symbols.add(transformation)
        conversion_observations_total += 1
        if len(conversion_observations) < MAX_PROFILE_OBSERVATIONS:
            conversion_observations.append(
                _observation(
                    "conversioner",
                    item,
                    transformation=transformation,
                )
            )
    conversioner = _profile(
        "conversioner",
        "Конверсионер",
        "Фиксация уже выполненных нормализаций AST → SemanticIR.",
        {
            "transformation_count": sum(transform_counts.values()),
            "pipe_lowering_count": transform_counts["pipe-lowering"],
            "call_normalization_count": transform_counts["call-normalization"],
            "operator_lowering_count": transform_counts["operator-lowering"],
            "other_transformation_count": sum(
                count
                for name, count in transform_counts.items()
                if name not in {
                    "pipe-lowering",
                    "call-normalization",
                    "operator-lowering",
                }
            ),
        },
        conversion_observations,
        conversion_observations_total,
        symbols=conversion_symbols,
    )

    earlier_profiles = (
        mechanics,
        muhanica,
        functionalator,
        aplyukator,
        delocator,
        conversioner,
    )
    barrage_evidence = [
        observation
        for item in earlier_profiles
        for observation in item.observations
    ]
    barrage_total = sum(item.observations_total for item in earlier_profiles)
    barrage = _profile(
        "barrage",
        "Барраж",
        "Сводная, ограниченная по объёму лента свидетельств шести профилей.",
        {
            "evidence_count": barrage_total,
            "evidence_returned": min(barrage_total, MAX_BARRAGE_OBSERVATIONS),
            "evidence_truncated": barrage_total > MAX_BARRAGE_OBSERVATIONS,
            "evidence_per_node": round(barrage_total / max(1, node_count), 6),
            "source_profiles": len(earlier_profiles),
        },
        barrage_evidence[:MAX_BARRAGE_OBSERVATIONS],
        barrage_total,
    )

    profiles = (
        mechanics,
        muhanica,
        functionalator,
        aplyukator,
        delocator,
        conversioner,
        barrage,
    )
    return LanguageFunctionReport(
        schema=LANGUAGE_FUNCTIONS_SCHEMA,
        version=LANGUAGE_FUNCTIONS_VERSION,
        source_name=module.source_name,
        node_count=node_count,
        normalized_fingerprint=fingerprint,
        profiles=profiles,
    )


def analyze_language_functions_source(
    source_text: str,
    source_name: str = "<memory>",
    *,
    variables: Mapping[str, str] | None = None,
    functions: Mapping[str, FunctionSignature] | None = None,
) -> LanguageFunctionAnalysis:
    """Run the existing parser and semantic checker, then profile typed SemanticIR."""
    semantic = analyze_expression_source(
        source_text,
        source_name,
        variables=variables,
        functions=functions,
    )
    report = analyze_language_functions(semantic.type_check.typed_module)
    return LanguageFunctionAnalysis(report=report, type_check=semantic.type_check)


def _numeric_metrics(profile: LanguageFunctionProfile) -> dict[str, int | float]:
    return {
        name: value
        for name, value in profile.metrics
        if isinstance(value, (int, float)) and not isinstance(value, bool)
    }


def _symbols(profile: LanguageFunctionProfile) -> set[str]:
    if profile.symbols_truncated:
        raise LanguageFunctionAnalysisError(
            f"cannot produce an exact difference: symbols for {profile.id} were truncated"
        )
    return set(profile.symbols)


def compare_language_functions(
    left: LanguageFunctionReport,
    right: LanguageFunctionReport,
) -> LanguageFunctionDifference:
    """Compare two reports without treating changed source coordinates as semantics."""
    if not isinstance(left, LanguageFunctionReport) or not isinstance(
        right, LanguageFunctionReport
    ):
        raise TypeError("expected two LanguageFunctionReport values")
    if left.schema != LANGUAGE_FUNCTIONS_SCHEMA or right.schema != LANGUAGE_FUNCTIONS_SCHEMA:
        raise LanguageFunctionAnalysisError("unsupported language-function report schema")
    if (
        type(left.version) is not int
        or type(right.version) is not int
        or left.version != LANGUAGE_FUNCTIONS_VERSION
        or right.version != LANGUAGE_FUNCTIONS_VERSION
    ):
        raise LanguageFunctionAnalysisError("unsupported language-function report version")

    categories: list[LanguageCategoryDifference] = []
    for category_id in (
        "mechanics",
        "muhanica",
        "functionalator",
        "aplyukator",
        "delocator",
        "conversioner",
        "barrage",
    ):
        left_profile = left.profile(category_id)
        right_profile = right.profile(category_id)
        left_metrics = _numeric_metrics(left_profile)
        right_metrics = _numeric_metrics(right_profile)
        metric_differences = tuple(
            LanguageMetricDifference(
                name=name,
                left=left_metrics[name],
                right=right_metrics[name],
                delta=right_metrics[name] - left_metrics[name],
            )
            for name in sorted(left_metrics.keys() & right_metrics.keys())
        )

        added: tuple[str, ...] = ()
        removed: tuple[str, ...] = ()
        same: bool | None
        if category_id in {"functionalator", "conversioner"}:
            left_symbols = _symbols(left_profile)
            right_symbols = _symbols(right_profile)
            added = tuple(sorted(right_symbols - left_symbols))
            removed = tuple(sorted(left_symbols - right_symbols))
            same = not added and not removed and all(
                item.delta == 0 for item in metric_differences
            )
        elif category_id == "delocator":
            same = (
                left_profile.metric("normalized_fingerprint")
                == right_profile.metric("normalized_fingerprint")
            )
        else:
            same = all(item.delta == 0 for item in metric_differences)

        categories.append(
            LanguageCategoryDifference(
                id=category_id,
                same=same,
                metrics=metric_differences,
                added=added,
                removed=removed,
            )
        )

    return LanguageFunctionDifference(
        schema=LANGUAGE_DIFFERENCE_SCHEMA,
        left_source=left.source_name,
        right_source=right.source_name,
        same_normalized_structure=(
            left.normalized_fingerprint == right.normalized_fingerprint
        ),
        categories=tuple(categories),
    )
