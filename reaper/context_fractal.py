"""Deterministic backend model for Reaper Studio's two-level FractalContext.

This module is deliberately UI- and transport-independent. It builds a bounded
context scene, expands one of its four axes into terminal actions, computes
read-only preview metadata, and resolves a selected action into an intent.
It never invokes callbacks, runs commands, mutates documents, or contacts a
remote model/provider.
"""
from __future__ import annotations

from dataclasses import dataclass, field
from enum import Enum
import hashlib
import re
from typing import TypeAlias

SCHEMA_VERSION = "1.0"
MAX_OBJECT_ID_LENGTH = 128
MAX_SELECTION_LENGTH = 16_384
MAX_COUNTER_VALUE = 1_000_000_000
MAX_ACTIONS_PER_SCENE = 16

JsonScalar: TypeAlias = str | int | bool | None


class ContextFractalError(ValueError):
    """Base class for invalid context-fractal operations."""


class InvalidContextError(ContextFractalError):
    """The context snapshot or scene identity is invalid."""


class ContextDepthError(ContextFractalError):
    """An attempt was made to expand beyond the supported two levels."""


class StaleContextError(ContextFractalError):
    """The document changed after the root context scene was built."""

    def __init__(self, expected_version: int, actual_version: int) -> None:
        self.expected_version = expected_version
        self.actual_version = actual_version
        super().__init__(
            f"stale context: expected document version {expected_version}, "
            f"received {actual_version}"
        )


class StaleContextTargetError(ContextFractalError):
    """The pointer/selection moved to another object without a document edit."""

    def __init__(self, expected_object_id: str, actual_object_id: str) -> None:
        self.expected_object_id = expected_object_id
        self.actual_object_id = actual_object_id
        super().__init__(
            f"stale context target: expected {expected_object_id!r}, "
            f"received {actual_object_id!r}"
        )


class UnavailableActionError(ContextFractalError):
    """An action is known, but its prerequisites or host policy are missing."""

    def __init__(self, action_id: str, reason: str) -> None:
        self.action_id = action_id
        self.reason = reason
        super().__init__(f"context action {action_id!r} is unavailable: {reason}")


class ContextObjectKind(str, Enum):
    TEXT = "text"
    CODE = "code"
    TABLE_COLUMN = "table_column"
    MEDIA = "media"
    GENERIC = "generic"


class ContextGranularity(str, Enum):
    OBJECT = "object"
    WORD = "word"
    RANGE = "range"
    BLOCK = "block"


class ContextAxis(str, Enum):
    ACTION = "action"
    RELATIONS = "relations"
    TRANSFORM = "transform"
    STATE = "state"


class ActionEffect(str, Enum):
    INSPECT = "inspect"
    TRANSFORM = "transform"
    STATE = "state"
    EXTERNAL = "external"


class PreviewState(str, Enum):
    READY = "ready"
    UNAVAILABLE = "unavailable"


@dataclass(frozen=True, slots=True)
class ContextSnapshot:
    """Bounded facts about the object under the pointer/selection.

    The snapshot is supplied by a trusted editor/domain adapter. object_id
    uniquely identifies the selected object/range, not merely its containing
    widget. It contains counts and readiness flags rather than live widget
    objects or callbacks.
    selected_text stays inside this in-process session and is never copied
    into the serialized scene or action intent.
    """

    object_id: str
    object_kind: ContextObjectKind | str
    document_version: int = 0
    selected_text: str = ""
    editable: bool = True
    relation_index_ready: bool = False
    relation_match_count: int = 0
    source_index_ready: bool = False
    source_count: int = 0
    history_count: int = 0
    semantic_index_ready: bool = False
    row_count: int = 0
    null_count: int = 0
    distinct_count: int = 0

    def __post_init__(self) -> None:
        if not isinstance(self.object_id, str) or not self.object_id.strip():
            raise InvalidContextError("object_id must be a non-empty string")
        if len(self.object_id) > MAX_OBJECT_ID_LENGTH or "\x00" in self.object_id:
            raise InvalidContextError("object_id exceeds its bound or contains NUL")
        try:
            kind = ContextObjectKind(self.object_kind)
        except (TypeError, ValueError) as error:
            raise InvalidContextError("unsupported context object kind") from error
        object.__setattr__(self, "object_kind", kind)

        _validate_counter("document_version", self.document_version)
        for name in (
            "relation_match_count", "source_count", "history_count", "row_count",
            "null_count", "distinct_count",
        ):
            _validate_counter(name, getattr(self, name))
        if not isinstance(self.selected_text, str):
            raise InvalidContextError("selected_text must be a string")
        if len(self.selected_text) > MAX_SELECTION_LENGTH:
            raise InvalidContextError("selected_text exceeds the 16 KiB character bound")
        for name in (
            "editable", "relation_index_ready", "source_index_ready", "semantic_index_ready",
        ):
            if not isinstance(getattr(self, name), bool):
                raise InvalidContextError(f"{name} must be a boolean")
        if self.null_count > self.row_count:
            raise InvalidContextError("null_count cannot exceed row_count")
        if self.distinct_count > self.row_count:
            raise InvalidContextError("distinct_count cannot exceed row_count")

    @property
    def word_count(self) -> int:
        return len(re.findall(r"[^\W_]+", self.selected_text, flags=re.UNICODE))

    @property
    def line_count(self) -> int:
        return len(self.selected_text.splitlines()) if self.selected_text else 0

    @property
    def granularity(self) -> ContextGranularity:
        if not self.selected_text:
            return ContextGranularity.OBJECT
        stripped = self.selected_text.strip()
        if stripped and not any(character.isspace() for character in stripped):
            return ContextGranularity.WORD
        if self.line_count >= 3 or self.word_count >= 32:
            return ContextGranularity.BLOCK
        return ContextGranularity.RANGE


def _validate_counter(name: str, value: object) -> None:
    if isinstance(value, bool) or not isinstance(value, int):
        raise InvalidContextError(f"{name} must be an integer")
    if value < 0 or value > MAX_COUNTER_VALUE:
        raise InvalidContextError(f"{name} is outside the supported range")


@dataclass(frozen=True, slots=True)
class ContextOptions:
    """Trusted host policy passed to the context builder.

    External effects are denied by default. Capabilities must come from the
    host's capability service, never from menu text or an untrusted UI payload.
    """

    allowed_effects: frozenset[ActionEffect] = frozenset(
        {ActionEffect.INSPECT, ActionEffect.TRANSFORM, ActionEffect.STATE}
    )
    granted_capabilities: frozenset[str] = frozenset()

    def __post_init__(self) -> None:
        try:
            effects = frozenset(ActionEffect(effect) for effect in self.allowed_effects)
        except (TypeError, ValueError) as error:
            raise InvalidContextError("unknown effect in context policy") from error
        object.__setattr__(self, "allowed_effects", effects)
        try:
            capabilities = frozenset(self.granted_capabilities)
        except TypeError as error:
            raise InvalidContextError("granted_capabilities must be an iterable of identifiers") from error
        object.__setattr__(self, "granted_capabilities", capabilities)
        for capability in capabilities:
            if (
                not isinstance(capability, str)
                or not capability
                or len(capability) > 96
                or not re.fullmatch(r"[a-z][a-z0-9_.-]*", capability)
            ):
                raise InvalidContextError("invalid capability identifier")


@dataclass(frozen=True, slots=True)
class PreviewDescriptor:
    state: PreviewState
    kind: str
    summary_key: str
    values: tuple[tuple[str, JsonScalar], ...] = ()
    reason_code: str | None = None

    def to_dict(self) -> dict[str, object]:
        return {
            "state": self.state.value,
            "kind": self.kind,
            "summary_key": self.summary_key,
            "values": {key: value for key, value in self.values},
            "reason_code": self.reason_code,
        }


@dataclass(frozen=True, slots=True)
class AxisDescriptor:
    axis: ContextAxis
    label_key: str
    description_key: str
    action_count: int
    available_action_count: int

    @property
    def enabled(self) -> bool:
        return self.available_action_count > 0

    def to_dict(self) -> dict[str, object]:
        return {
            "id": self.axis.value,
            "label_key": self.label_key,
            "description_key": self.description_key,
            "action_count": self.action_count,
            "available_action_count": self.available_action_count,
            "enabled": self.enabled,
        }


@dataclass(frozen=True, slots=True)
class ActionDescriptor:
    action_id: str
    axis: ContextAxis
    label_key: str
    description_key: str
    effect: ActionEffect
    requires_confirmation: bool
    required_capabilities: tuple[str, ...]
    enabled: bool
    disabled_reason: str | None
    preview: PreviewDescriptor

    def to_dict(self) -> dict[str, object]:
        return {
            "id": self.action_id,
            "axis": self.axis.value,
            "label_key": self.label_key,
            "description_key": self.description_key,
            "effect": self.effect.value,
            "requires_confirmation": self.requires_confirmation,
            "required_capabilities": list(self.required_capabilities),
            "enabled": self.enabled,
            "disabled_reason": self.disabled_reason,
            "preview": self.preview.to_dict(),
        }


@dataclass(frozen=True, slots=True)
class RootScene:
    schema_version: str
    scene_id: str
    context_id: str
    object_id: str
    object_kind: ContextObjectKind
    granularity: ContextGranularity
    document_version: int
    depth: int
    max_depth: int
    axes: tuple[AxisDescriptor, ...]

    def to_dict(self) -> dict[str, object]:
        return {
            "schema_version": self.schema_version,
            "scene_id": self.scene_id,
            "context_id": self.context_id,
            "object_id": self.object_id,
            "object_kind": self.object_kind.value,
            "granularity": self.granularity.value,
            "document_version": self.document_version,
            "depth": self.depth,
            "max_depth": self.max_depth,
            "axes": [axis.to_dict() for axis in self.axes],
        }


@dataclass(frozen=True, slots=True)
class MicroScene:
    schema_version: str
    scene_id: str
    parent_scene_id: str
    context_id: str
    object_kind: ContextObjectKind
    granularity: ContextGranularity
    parent_axis: ContextAxis
    document_version: int
    depth: int
    max_depth: int
    terminal: bool
    actions: tuple[ActionDescriptor, ...]

    def to_dict(self) -> dict[str, object]:
        return {
            "schema_version": self.schema_version,
            "scene_id": self.scene_id,
            "parent_scene_id": self.parent_scene_id,
            "context_id": self.context_id,
            "object_kind": self.object_kind.value,
            "granularity": self.granularity.value,
            "parent_axis": self.parent_axis.value,
            "document_version": self.document_version,
            "depth": self.depth,
            "max_depth": self.max_depth,
            "terminal": self.terminal,
            "actions": [action.to_dict() for action in self.actions],
        }


@dataclass(frozen=True, slots=True)
class ContextSession:
    snapshot: ContextSnapshot = field(repr=False, compare=False)
    options: ContextOptions = field(repr=False, compare=False)
    root: RootScene


@dataclass(frozen=True, slots=True)
class ActionIntent:
    schema_version: str
    intent_id: str
    action_id: str
    context_id: str
    object_id: str
    effect: ActionEffect
    expected_document_version: int
    requires_confirmation: bool
    required_capabilities: tuple[str, ...]
    idempotency_key: str
    preview: PreviewDescriptor

    def to_dict(self) -> dict[str, object]:
        return {
            "schema_version": self.schema_version,
            "intent_id": self.intent_id,
            "action_id": self.action_id,
            "context_id": self.context_id,
            "object_id": self.object_id,
            "effect": self.effect.value,
            "expected_document_version": self.expected_document_version,
            "requires_confirmation": self.requires_confirmation,
            "required_capabilities": list(self.required_capabilities),
            "idempotency_key": self.idempotency_key,
            "preview": self.preview.to_dict(),
        }


@dataclass(frozen=True, slots=True)
class _ActionSpec:
    action_id: str
    axis: ContextAxis
    effect: ActionEffect
    preview_kind: str
    requirement: str | None = None
    requires_editable: bool = False
    requires_confirmation: bool = False
    required_capability: str | None = None


def _spec(
    action_id: str,
    axis: ContextAxis,
    effect: ActionEffect = ActionEffect.INSPECT,
    preview_kind: str = "selection",
    *,
    requirement: str | None = None,
    editable: bool = False,
    confirmation: bool = False,
    capability: str | None = None,
) -> _ActionSpec:
    return _ActionSpec(
        action_id=action_id,
        axis=axis,
        effect=effect,
        preview_kind=preview_kind,
        requirement=requirement,
        requires_editable=editable,
        requires_confirmation=confirmation,
        required_capability=capability,
    )


_TEXT_WORD_SPECS = (
    _spec("inspect_selection", ContextAxis.ACTION),
    _spec("copy_selection", ContextAxis.ACTION),
    _spec("find_mentions", ContextAxis.RELATIONS, preview_kind="relations", requirement="relations"),
    _spec("related_entities", ContextAxis.RELATIONS, preview_kind="relations", requirement="relations"),
    _spec("find_sources", ContextAxis.RELATIONS, preview_kind="sources", requirement="sources"),
    _spec("suggest_synonyms", ContextAxis.TRANSFORM, ActionEffect.TRANSFORM, "transform", editable=True, confirmation=True),
    _spec("change_register", ContextAxis.TRANSFORM, ActionEffect.TRANSFORM, "transform", editable=True, confirmation=True),
    _spec("translate_selection", ContextAxis.TRANSFORM, ActionEffect.TRANSFORM, "transform", editable=True, confirmation=True),
    _spec("version_history", ContextAxis.STATE, preview_kind="history", requirement="history"),
    _spec("compare_versions", ContextAxis.STATE, preview_kind="history", requirement="history"),
    _spec("bookmark_context", ContextAxis.STATE, ActionEffect.STATE, "state", confirmation=True),
)

_TEXT_BLOCK_SPECS = (
    _spec("inspect_selection", ContextAxis.ACTION),
    _spec("summarize_selection", ContextAxis.ACTION, preview_kind="selection"),
    _spec("extract_claims", ContextAxis.ACTION, preview_kind="selection"),
    _spec("find_mentions", ContextAxis.RELATIONS, preview_kind="relations", requirement="relations"),
    _spec("compare_sections", ContextAxis.RELATIONS, preview_kind="relations", requirement="relations"),
    _spec("show_sources", ContextAxis.RELATIONS, preview_kind="sources", requirement="sources"),
    _spec("create_idea_node", ContextAxis.RELATIONS, ActionEffect.STATE, "relations", requirement="relations", confirmation=True),
    _spec("condense_text", ContextAxis.TRANSFORM, ActionEffect.TRANSFORM, "transform", editable=True, confirmation=True),
    _spec("split_into_points", ContextAxis.TRANSFORM, ActionEffect.TRANSFORM, "transform", editable=True, confirmation=True),
    _spec("rewrite_tone", ContextAxis.TRANSFORM, ActionEffect.TRANSFORM, "transform", editable=True, confirmation=True),
    _spec("translate_selection", ContextAxis.TRANSFORM, ActionEffect.TRANSFORM, "transform", editable=True, confirmation=True),
    _spec("version_history", ContextAxis.STATE, preview_kind="history", requirement="history"),
    _spec("compare_versions", ContextAxis.STATE, preview_kind="history", requirement="history"),
    _spec("bookmark_context", ContextAxis.STATE, ActionEffect.STATE, "state", confirmation=True),
)

_CODE_SPECS = (
    _spec("inspect_ast", ContextAxis.ACTION, preview_kind="selection"),
    _spec("check_selection", ContextAxis.ACTION, preview_kind="selection"),
    _spec("find_definition", ContextAxis.RELATIONS, preview_kind="relations", requirement="semantic"),
    _spec("find_references", ContextAxis.RELATIONS, preview_kind="relations", requirement="semantic"),
    _spec("inspect_dependencies", ContextAxis.RELATIONS, preview_kind="relations", requirement="semantic"),
    _spec("format_selection", ContextAxis.TRANSFORM, ActionEffect.TRANSFORM, "transform", editable=True, confirmation=True),
    _spec("rename_symbol", ContextAxis.TRANSFORM, ActionEffect.TRANSFORM, "transform", requirement="semantic", editable=True, confirmation=True),
    _spec("extract_function", ContextAxis.TRANSFORM, ActionEffect.TRANSFORM, "transform", requirement="semantic", editable=True, confirmation=True),
    _spec("inspect_scope", ContextAxis.STATE, preview_kind="state"),
    _spec("version_history", ContextAxis.STATE, preview_kind="history", requirement="history"),
    _spec("compare_versions", ContextAxis.STATE, preview_kind="history", requirement="history"),
)

_TABLE_SPECS = (
    _spec("column_statistics", ContextAxis.ACTION, preview_kind="column"),
    _spec("filter_by_value", ContextAxis.ACTION, preview_kind="column"),
    _spec("sort_by_value", ContextAxis.ACTION, preview_kind="column"),
    _spec("correlated_columns", ContextAxis.RELATIONS, preview_kind="relations", requirement="relations"),
    _spec("compare_periods", ContextAxis.RELATIONS, preview_kind="relations", requirement="relations"),
    _spec("inspect_lineage", ContextAxis.RELATIONS, preview_kind="relations", requirement="relations"),
    _spec("clean_missing_values", ContextAxis.TRANSFORM, ActionEffect.TRANSFORM, "transform", editable=True, confirmation=True),
    _spec("normalize_values", ContextAxis.TRANSFORM, ActionEffect.TRANSFORM, "transform", editable=True, confirmation=True),
    _spec("derive_column", ContextAxis.TRANSFORM, ActionEffect.TRANSFORM, "transform", editable=True, confirmation=True),
    _spec("export_column", ContextAxis.TRANSFORM, ActionEffect.EXTERNAL, "external", confirmation=True, capability="filesystem.write"),
    _spec("null_profile", ContextAxis.STATE, preview_kind="column"),
    _spec("distinct_values", ContextAxis.STATE, preview_kind="column"),
    _spec("data_history", ContextAxis.STATE, preview_kind="history", requirement="history"),
)

_MEDIA_SPECS = (
    _spec("inspect_metadata", ContextAxis.ACTION, preview_kind="state"),
    _spec("open_preview", ContextAxis.ACTION, preview_kind="state"),
    _spec("copy_asset_reference", ContextAxis.ACTION, preview_kind="state"),
    _spec("find_backlinks", ContextAxis.RELATIONS, preview_kind="relations", requirement="relations"),
    _spec("related_assets", ContextAxis.RELATIONS, preview_kind="relations", requirement="relations"),
    _spec("inspect_attribution", ContextAxis.RELATIONS, preview_kind="sources", requirement="sources"),
    _spec("generate_variant", ContextAxis.TRANSFORM, ActionEffect.TRANSFORM, "transform", editable=True, confirmation=True),
    _spec("convert_asset", ContextAxis.TRANSFORM, ActionEffect.TRANSFORM, "transform", editable=True, confirmation=True),
    _spec("asset_history", ContextAxis.STATE, preview_kind="history", requirement="history"),
    _spec("inspect_provenance", ContextAxis.STATE, preview_kind="sources", requirement="sources"),
    _spec("bookmark_context", ContextAxis.STATE, ActionEffect.STATE, "state", confirmation=True),
)

_GENERIC_SPECS = (
    _spec("inspect_object", ContextAxis.ACTION, preview_kind="state"),
    _spec("copy_reference", ContextAxis.ACTION, preview_kind="state"),
    _spec("find_related", ContextAxis.RELATIONS, preview_kind="relations", requirement="relations"),
    _spec("inspect_sources", ContextAxis.RELATIONS, preview_kind="sources", requirement="sources"),
    _spec("attach_note", ContextAxis.TRANSFORM, ActionEffect.STATE, "transform", confirmation=True),
    _spec("add_tag", ContextAxis.TRANSFORM, ActionEffect.STATE, "transform", confirmation=True),
    _spec("version_history", ContextAxis.STATE, preview_kind="history", requirement="history"),
    _spec("bookmark_context", ContextAxis.STATE, ActionEffect.STATE, "state", confirmation=True),
)

_AXIS_LABELS = {
    ContextAxis.ACTION: ("context.axis.action", "context.axis.action.description"),
    ContextAxis.RELATIONS: ("context.axis.relations", "context.axis.relations.description"),
    ContextAxis.TRANSFORM: ("context.axis.transform", "context.axis.transform.description"),
    ContextAxis.STATE: ("context.axis.state", "context.axis.state.description"),
}


def _stable_id(*parts: str) -> str:
    digest = hashlib.sha256("\x1f".join(parts).encode("utf-8")).hexdigest()[:24]
    return digest


def _catalog(snapshot: ContextSnapshot) -> tuple[_ActionSpec, ...]:
    if snapshot.object_kind is ContextObjectKind.TEXT:
        if snapshot.granularity is ContextGranularity.WORD:
            return _TEXT_WORD_SPECS
        return _TEXT_BLOCK_SPECS
    if snapshot.object_kind is ContextObjectKind.CODE:
        return _CODE_SPECS
    if snapshot.object_kind is ContextObjectKind.TABLE_COLUMN:
        return _TABLE_SPECS
    if snapshot.object_kind is ContextObjectKind.MEDIA:
        return _MEDIA_SPECS
    return _GENERIC_SPECS


def _requirement_available(snapshot: ContextSnapshot, requirement: str | None) -> bool:
    if requirement is None:
        return True
    return {
        "relations": snapshot.relation_index_ready,
        "sources": snapshot.source_index_ready,
        "history": snapshot.history_count > 0,
        "semantic": snapshot.semantic_index_ready,
    }[requirement]


def _disabled_reason(
    snapshot: ContextSnapshot,
    options: ContextOptions,
    spec: _ActionSpec,
) -> str | None:
    if spec.effect not in options.allowed_effects:
        return "effect_not_allowed"
    if spec.requires_editable and not snapshot.editable:
        return "object_not_editable"
    if not _requirement_available(snapshot, spec.requirement):
        return f"missing_{spec.requirement}_index"
    if spec.required_capability and spec.required_capability not in options.granted_capabilities:
        return "missing_host_capability"
    return None


def _preview(
    snapshot: ContextSnapshot,
    spec: _ActionSpec,
    disabled_reason: str | None,
) -> PreviewDescriptor:
    if disabled_reason is not None:
        return PreviewDescriptor(
            state=PreviewState.UNAVAILABLE,
            kind=spec.preview_kind,
            summary_key="context.preview.unavailable",
            reason_code=disabled_reason,
        )

    if spec.preview_kind == "relations":
        return PreviewDescriptor(
            PreviewState.READY,
            "relations",
            "context.preview.relation_matches",
            (("match_count", snapshot.relation_match_count),),
        )
    if spec.preview_kind == "sources":
        return PreviewDescriptor(
            PreviewState.READY,
            "sources",
            "context.preview.source_references",
            (("source_count", snapshot.source_count),),
        )
    if spec.preview_kind == "history":
        return PreviewDescriptor(
            PreviewState.READY,
            "history",
            "context.preview.history_versions",
            (("version_count", snapshot.history_count),),
        )
    if spec.preview_kind == "column":
        return PreviewDescriptor(
            PreviewState.READY,
            "column",
            "context.preview.column_profile",
            (
                ("row_count", snapshot.row_count),
                ("null_count", snapshot.null_count),
                ("distinct_count", snapshot.distinct_count),
            ),
        )
    if spec.preview_kind == "transform":
        return PreviewDescriptor(
            PreviewState.READY,
            "transform",
            "context.preview.proposal_only",
            (("document_version", snapshot.document_version),),
        )
    if spec.preview_kind == "external":
        return PreviewDescriptor(
            PreviewState.READY,
            "external",
            "context.preview.external_confirmation_required",
        )
    if spec.preview_kind == "state":
        return PreviewDescriptor(
            PreviewState.READY,
            "state",
            "context.preview.object_state",
            (("object_kind", snapshot.object_kind.value),),
        )
    return PreviewDescriptor(
        PreviewState.READY,
        "selection",
        "context.preview.selection_shape",
        (
            ("word_count", snapshot.word_count),
            ("line_count", snapshot.line_count),
            ("character_count", len(snapshot.selected_text)),
        ),
    )


class ContextFractalEngine:
    """Build and resolve deterministic, exactly-two-level context scenes."""

    max_depth = 2
    axes = tuple(ContextAxis)

    def build(self, snapshot: ContextSnapshot, options: ContextOptions | None = None) -> ContextSession:
        if not isinstance(snapshot, ContextSnapshot):
            raise InvalidContextError("build expects a ContextSnapshot")
        policy = options if options is not None else ContextOptions()
        if not isinstance(policy, ContextOptions):
            raise InvalidContextError("options must be a ContextOptions instance")

        # object_id is the host-issued identity of the selected object/range.
        # Do not hash selected text into a public identifier: short selections
        # are vulnerable to dictionary attacks against unsalted content hashes.
        context_id = _stable_id(
            snapshot.object_id,
            str(snapshot.document_version),
            snapshot.object_kind.value,
        )
        scene_id = f"context-root-{_stable_id(context_id, '1')}"
        specs = _catalog(snapshot)
        axis_descriptors: list[AxisDescriptor] = []
        for axis in self.axes:
            axis_specs = tuple(spec for spec in specs if spec.axis is axis)
            available = sum(
                _disabled_reason(snapshot, policy, spec) is None for spec in axis_specs
            )
            label_key, description_key = _AXIS_LABELS[axis]
            axis_descriptors.append(
                AxisDescriptor(
                    axis=axis,
                    label_key=label_key,
                    description_key=description_key,
                    action_count=len(axis_specs),
                    available_action_count=available,
                )
            )

        root = RootScene(
            schema_version=SCHEMA_VERSION,
            scene_id=scene_id,
            context_id=context_id,
            object_id=snapshot.object_id,
            object_kind=snapshot.object_kind,
            granularity=snapshot.granularity,
            document_version=snapshot.document_version,
            depth=1,
            max_depth=self.max_depth,
            axes=tuple(axis_descriptors),
        )
        return ContextSession(snapshot=snapshot, options=policy, root=root)

    def _validate_session(self, session: ContextSession) -> None:
        if not isinstance(session.snapshot, ContextSnapshot) or not isinstance(session.options, ContextOptions):
            raise InvalidContextError("context session contains invalid source state")
        canonical_root = self.build(session.snapshot, session.options).root
        if session.root != canonical_root:
            raise InvalidContextError("context session root does not match its canonical snapshot")

    def expand(self, session: ContextSession, axis: ContextAxis | str) -> MicroScene:
        if isinstance(session, MicroScene):
            raise ContextDepthError("micro-scenes are terminal and cannot be expanded")
        if not isinstance(session, ContextSession):
            raise InvalidContextError("expand expects a ContextSession")
        self._validate_session(session)
        try:
            selected_axis = ContextAxis(axis)
        except (TypeError, ValueError) as error:
            raise InvalidContextError("unknown context axis") from error
        if session.root.depth >= self.max_depth:
            raise ContextDepthError("the context scene is already at maximum depth")

        specs = tuple(spec for spec in _catalog(session.snapshot) if spec.axis is selected_axis)
        if len(specs) > MAX_ACTIONS_PER_SCENE:
            raise InvalidContextError("micro-scene exceeds its action bound")
        actions: list[ActionDescriptor] = []
        for spec in specs:
            reason = _disabled_reason(session.snapshot, session.options, spec)
            actions.append(
                ActionDescriptor(
                    action_id=spec.action_id,
                    axis=spec.axis,
                    label_key=f"context.action.{spec.action_id}",
                    description_key=f"context.action.{spec.action_id}.description",
                    effect=spec.effect,
                    requires_confirmation=(
                        spec.requires_confirmation
                        or spec.effect in {ActionEffect.TRANSFORM, ActionEffect.EXTERNAL}
                    ),
                    required_capabilities=(
                        (spec.required_capability,) if spec.required_capability else ()
                    ),
                    enabled=reason is None,
                    disabled_reason=reason,
                    preview=_preview(session.snapshot, spec, reason),
                )
            )

        return MicroScene(
            schema_version=SCHEMA_VERSION,
            scene_id=f"context-micro-{_stable_id(session.root.scene_id, selected_axis.value)}",
            parent_scene_id=session.root.scene_id,
            context_id=session.root.context_id,
            object_kind=session.snapshot.object_kind,
            granularity=session.snapshot.granularity,
            parent_axis=selected_axis,
            document_version=session.snapshot.document_version,
            depth=2,
            max_depth=self.max_depth,
            terminal=True,
            actions=tuple(actions),
        )

    def resolve(
        self,
        session: ContextSession,
        micro_scene: MicroScene,
        action_id: str,
        *,
        current_document_version: int,
        current_object_id: str,
    ) -> ActionIntent:
        if not isinstance(session, ContextSession) or not isinstance(micro_scene, MicroScene):
            raise InvalidContextError("resolve expects a session and a micro-scene")
        self._validate_session(session)
        _validate_counter("current_document_version", current_document_version)
        if (
            not isinstance(current_object_id, str)
            or not current_object_id.strip()
            or len(current_object_id) > MAX_OBJECT_ID_LENGTH
            or "\x00" in current_object_id
        ):
            raise InvalidContextError("current_object_id is invalid")
        if current_object_id != session.snapshot.object_id:
            raise StaleContextTargetError(session.snapshot.object_id, current_object_id)
        if micro_scene.context_id != session.root.context_id:
            raise InvalidContextError("micro-scene belongs to a different context")
        if micro_scene.parent_scene_id != session.root.scene_id or micro_scene.depth != 2:
            raise InvalidContextError("micro-scene is not a child of this root scene")
        if not micro_scene.terminal or micro_scene.max_depth != self.max_depth:
            raise ContextDepthError("micro-scene violates the two-level contract")
        if current_document_version != session.snapshot.document_version:
            raise StaleContextError(session.snapshot.document_version, current_document_version)
        canonical_micro = self.expand(session, micro_scene.parent_axis)
        if micro_scene != canonical_micro:
            raise InvalidContextError("micro-scene does not match the canonical action registry")
        if not isinstance(action_id, str) or not action_id:
            raise InvalidContextError("action_id must be a non-empty string")

        action = next((item for item in micro_scene.actions if item.action_id == action_id), None)
        if action is None:
            raise InvalidContextError("action does not belong to this micro-scene")
        if not action.enabled:
            raise UnavailableActionError(action.action_id, action.disabled_reason or "unavailable")

        idempotency_key = _stable_id(
            session.root.context_id,
            str(session.snapshot.document_version),
            action.action_id,
        )
        intent_id = f"context-intent-{idempotency_key}"
        return ActionIntent(
            schema_version=SCHEMA_VERSION,
            intent_id=intent_id,
            action_id=action.action_id,
            context_id=session.root.context_id,
            object_id=session.snapshot.object_id,
            effect=action.effect,
            expected_document_version=session.snapshot.document_version,
            requires_confirmation=action.requires_confirmation,
            required_capabilities=action.required_capabilities,
            idempotency_key=idempotency_key,
            preview=action.preview,
        )


def build_context_scene(
    snapshot: ContextSnapshot,
    options: ContextOptions | None = None,
) -> ContextSession:
    """Convenience entry point for callers that do not need a custom engine."""
    return ContextFractalEngine().build(snapshot, options)


def expand_context_scene(session: ContextSession, axis: ContextAxis | str) -> MicroScene:
    """Expand one first-level axis; second-level actions are always terminal."""
    return ContextFractalEngine().expand(session, axis)
