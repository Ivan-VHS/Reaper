"""Versioned semantic admission checks for effects, ownership and target budgets.

This module is a compiler-side verifier. It does not grant host capabilities,
execute code, estimate actual runtime cost, or prove borrow safety across CFG
branches. Ownership events are a deterministic, linearized trace supplied by
an earlier compiler pass.
"""
from __future__ import annotations

from dataclasses import dataclass
from typing import Final

SEMANTIC_OBLIGATIONS_VERSION: Final = 1
UINT32_MAX: Final = (1 << 32) - 1
UINT64_MAX: Final = (1 << 64) - 1
NO_ID: Final = UINT32_MAX
MAX_FUNCTIONS: Final = 4096
MAX_CALL_EDGES: Final = 16384
MAX_REGIONS: Final = 4096
MAX_RESOURCES: Final = 4096
MAX_OWNERSHIP_EVENTS: Final = 4096

EFFECTS: Final = (
    "file.read", "file.write", "process", "clock",
    "network", "device.read", "device.write", "randomness",
)
_EFFECT_SET = frozenset(EFFECTS)
_OPERATIONS = frozenset({
    "read", "write", "borrow_read", "borrow_write",
    "borrow_shared", "borrow_mut", "end_borrow", "move", "drop",
})


class SemanticObligationError(ValueError):
    """A stable, path-addressed failure in the semantic admission contract."""

    def __init__(self, code: str, path: str, message: str) -> None:
        self.code = code
        self.path = path
        super().__init__(f"{code} at {path}: {message}")


@dataclass(frozen=True, slots=True)
class TargetABI:
    target_triple: str
    pointer_size: int
    pointer_alignment: int
    calling_convention: str = "host-c"
    abi_version: int = 1


@dataclass(frozen=True, slots=True)
class FunctionEffects:
    function_id: int
    direct_effects: tuple[str, ...] = ()
    declared_effects: tuple[str, ...] = ()
    calls: tuple[int, ...] = ()


@dataclass(frozen=True, slots=True)
class MemoryRegion:
    region_id: int
    parent_region_id: int | None = None


@dataclass(frozen=True, slots=True)
class Resource:
    resource_id: int
    region_id: int
    ownership: str = "owned"
    must_consume: bool = True
    mutable_access: bool = False


@dataclass(frozen=True, slots=True)
class OwnershipEvent:
    resource_id: int
    operation: str
    borrow_id: int | None = None
    region_id: int | None = None


@dataclass(frozen=True, slots=True)
class ResourceBudget:
    max_steps: int
    max_memory_bytes: int
    max_wall_time_ms: int
    max_child_processes: int
    estimated_steps: int = 0
    estimated_memory_bytes: int = 0
    estimated_wall_time_ms: int = 0
    estimated_child_processes: int = 0


@dataclass(frozen=True, slots=True)
class SemanticObligationContract:
    target: TargetABI
    granted_effects: tuple[str, ...] = ()
    functions: tuple[FunctionEffects, ...] = ()
    regions: tuple[MemoryRegion, ...] = ()
    resources: tuple[Resource, ...] = ()
    ownership_events: tuple[OwnershipEvent, ...] = ()
    budget: ResourceBudget = ResourceBudget(1, 0, 0, 0)
    version: int = SEMANTIC_OBLIGATIONS_VERSION


@dataclass(frozen=True, slots=True)
class SemanticAnalysis:
    inferred_effects: tuple[tuple[int, tuple[str, ...]], ...]
    required_effects: tuple[str, ...]


def _fail(code: str, path: str, message: str) -> None:
    raise SemanticObligationError(code, path, message)


def _uint(value: object, maximum: int, path: str) -> int:
    if type(value) is not int or value < 0 or value > maximum:
        _fail("RPR-SEM-0001", path, "expected an unsigned bounded integer")
    return value


def _effect_tuple(value: object, path: str) -> frozenset[str]:
    if not isinstance(value, tuple):
        _fail("RPR-SEM-0003", path, "effects must be an immutable tuple")
    result: set[str] = set()
    for index, effect in enumerate(value):
        if not isinstance(effect, str) or effect not in _EFFECT_SET:
            _fail("RPR-SEM-0003", f"{path}[{index}]", "unknown effect")
        if effect in result:
            _fail("RPR-SEM-0003", f"{path}[{index}]", "duplicate effect")
        result.add(effect)
    return frozenset(result)


def _validate_target(target: TargetABI) -> None:
    if not isinstance(target, TargetABI):
        _fail("RPR-SEM-0002", "$.target", "expected a TargetABI")
    if (
        not isinstance(target.target_triple, str)
        or not target.target_triple.strip()
        or len(target.target_triple) > 256
    ):
        _fail("RPR-SEM-0002", "$.target.target_triple", "target triple must contain 1..256 characters")
    _uint(target.abi_version, UINT32_MAX, "$.target.abi_version")
    if target.abi_version != 1:
        _fail("RPR-SEM-0002", "$.target.abi_version", "unsupported ABI contract version")
    pointer_size = _uint(target.pointer_size, 16, "$.target.pointer_size")
    if pointer_size not in {4, 8, 16}:
        _fail("RPR-SEM-0002", "$.target.pointer_size", "pointer size must be 4, 8 or 16 bytes")
    if not isinstance(target.calling_convention, str):
        _fail("RPR-SEM-0002", "$.target.calling_convention", "calling convention must be text")
    alignment = _uint(target.pointer_alignment, 64, "$.target.pointer_alignment")
    if alignment == 0 or alignment & (alignment - 1) or alignment > pointer_size:
        _fail("RPR-SEM-0002", "$.target.pointer_alignment", "pointer alignment must be a power of two no larger than pointer size")
    if target.calling_convention == "dabi64":
        if pointer_size != 8 or alignment != 8 or not any(
            marker in target.target_triple.casefold() for marker in ("x86_64", "amd64")
        ):
            _fail("RPR-SEM-0002", "$.target", "DABI64 v1 requires an x86-64 target with 8-byte pointers and alignment")
    elif target.calling_convention != "host-c":
        _fail("RPR-SEM-0002", "$.target.calling_convention", "unsupported calling convention")


def _validate_budget(budget: ResourceBudget) -> None:
    if not isinstance(budget, ResourceBudget):
        _fail("RPR-SEM-0007", "$.budget", "expected a ResourceBudget")
    fields = (
        "max_steps", "max_memory_bytes", "max_wall_time_ms", "max_child_processes",
        "estimated_steps", "estimated_memory_bytes", "estimated_wall_time_ms",
        "estimated_child_processes",
    )
    for name in fields:
        _uint(getattr(budget, name), UINT64_MAX, f"$.budget.{name}")
    for estimate, ceiling in (
        ("estimated_steps", "max_steps"),
        ("estimated_memory_bytes", "max_memory_bytes"),
        ("estimated_wall_time_ms", "max_wall_time_ms"),
        ("estimated_child_processes", "max_child_processes"),
    ):
        if getattr(budget, estimate) > getattr(budget, ceiling):
            _fail("RPR-SEM-0007", f"$.budget.{estimate}", f"estimated usage exceeds {ceiling}")


def _effect_closure(
    functions: tuple[FunctionEffects, ...],
    granted: frozenset[str],
) -> SemanticAnalysis:
    if len(functions) > MAX_FUNCTIONS:
        _fail("RPR-SEM-0001", "$.functions", f"function count exceeds {MAX_FUNCTIONS}")
    by_id: dict[int, FunctionEffects] = {}
    inferred: dict[int, set[str]] = {}
    total_edges = 0
    for index, function in enumerate(functions):
        path = f"$.functions[{index}]"
        if not isinstance(function, FunctionEffects):
            _fail("RPR-SEM-0001", path, "expected a FunctionEffects record")
        function_id = _uint(function.function_id, UINT32_MAX - 1, f"{path}.function_id")
        if function_id in by_id:
            _fail("RPR-SEM-0001", f"{path}.function_id", "duplicate function identifier")
        direct = _effect_tuple(function.direct_effects, f"{path}.direct_effects")
        _effect_tuple(function.declared_effects, f"{path}.declared_effects")
        if not isinstance(function.calls, tuple):
            _fail("RPR-SEM-0004", f"{path}.calls", "calls must be an immutable tuple")
        total_edges += len(function.calls)
        if total_edges > MAX_CALL_EDGES:
            _fail("RPR-SEM-0004", "$.functions", f"call edge count exceeds {MAX_CALL_EDGES}")
        call_ids: set[int] = set()
        for call_index, callee_id in enumerate(function.calls):
            _uint(callee_id, UINT32_MAX - 1, f"{path}.calls[{call_index}]")
            if callee_id in call_ids:
                _fail("RPR-SEM-0004", f"{path}.calls[{call_index}]", "duplicate call edge")
            call_ids.add(callee_id)
        by_id[function_id] = function
        inferred[function_id] = set(direct)

    for index, function in enumerate(functions):
        for call_index, callee_id in enumerate(function.calls):
            if callee_id not in by_id:
                _fail("RPR-SEM-0004", f"$.functions[{index}].calls[{call_index}]", "call references an unknown function")

    # Monotone set union reaches a fixed point even for mutually recursive functions.
    changed = True
    remaining_changes = max(1, len(functions) * len(EFFECTS) + 1)
    while changed and remaining_changes:
        changed = False
        remaining_changes -= 1
        for function_id in sorted(by_id):
            expanded = set(inferred[function_id])
            for callee_id in by_id[function_id].calls:
                expanded.update(inferred[callee_id])
            if expanded != inferred[function_id]:
                inferred[function_id] = expanded
                changed = True
    if changed:
        _fail("RPR-SEM-0004", "$.functions", "effect fixed-point analysis exceeded its finite bound")

    required: set[str] = set()
    rows: list[tuple[int, tuple[str, ...]]] = []
    for index, function in enumerate(functions):
        required_by_function = inferred[function.function_id]
        required.update(required_by_function)
        declared = _effect_tuple(function.declared_effects, f"$.functions[{index}].declared_effects")
        missing = required_by_function - declared
        if missing:
            _fail("RPR-SEM-0005", f"$.functions[{index}].declared_effects", f"transitive effects not declared: {', '.join(sorted(missing))}")
        denied = required_by_function - granted
        if denied:
            _fail("RPR-SEM-0006", f"$.functions[{index}]", f"required capabilities not granted: {', '.join(sorted(denied))}")
        rows.append((function.function_id, tuple(sorted(required_by_function))))
    rows.sort(key=lambda row: row[0])
    return SemanticAnalysis(tuple(rows), tuple(sorted(required)))


def _validate_regions(regions: tuple[MemoryRegion, ...]) -> dict[int, int | None]:
    if len(regions) > MAX_REGIONS:
        _fail("RPR-SEM-0008", "$.regions", f"region count exceeds {MAX_REGIONS}")
    parents: dict[int, int | None] = {}
    for index, region in enumerate(regions):
        path = f"$.regions[{index}]"
        if not isinstance(region, MemoryRegion):
            _fail("RPR-SEM-0008", path, "expected a MemoryRegion record")
        region_id = _uint(region.region_id, UINT32_MAX - 1, f"{path}.region_id")
        if region_id in parents:
            _fail("RPR-SEM-0008", f"{path}.region_id", "duplicate region identifier")
        parent = region.parent_region_id
        if parent is not None:
            _uint(parent, UINT32_MAX - 1, f"{path}.parent_region_id")
        parents[region_id] = parent
    for index, (region_id, parent) in enumerate(parents.items()):
        if parent is not None and parent not in parents:
            _fail("RPR-SEM-0008", f"$.regions[{index}].parent_region_id", "unknown parent region")
        visited: set[int] = set()
        current: int | None = region_id
        while current is not None:
            if current in visited:
                _fail("RPR-SEM-0008", f"$.regions[{index}]", "region hierarchy contains a cycle")
            visited.add(current)
            current = parents[current]
    return parents


def _is_ancestor(parents: dict[int, int | None], ancestor: int, region_id: int) -> bool:
    current: int | None = region_id
    while current is not None:
        if current == ancestor:
            return True
        current = parents[current]
    return False


def _validate_ownership(
    regions: tuple[MemoryRegion, ...],
    resources: tuple[Resource, ...],
    events: tuple[OwnershipEvent, ...],
) -> None:
    if len(resources) > MAX_RESOURCES:
        _fail("RPR-SEM-0009", "$.resources", f"resource count exceeds {MAX_RESOURCES}")
    if len(events) > MAX_OWNERSHIP_EVENTS:
        _fail("RPR-SEM-0009", "$.ownership_events", f"ownership event count exceeds {MAX_OWNERSHIP_EVENTS}")
    parents = _validate_regions(regions)
    resources_by_id: dict[int, Resource] = {}
    states: dict[int, str] = {}
    active_borrows: dict[int, tuple[int, int, bool]] = {}
    used_borrow_ids: set[int] = set()

    for index, resource in enumerate(resources):
        path = f"$.resources[{index}]"
        if not isinstance(resource, Resource):
            _fail("RPR-SEM-0009", path, "expected a Resource record")
        resource_id = _uint(resource.resource_id, UINT32_MAX - 1, f"{path}.resource_id")
        region_id = _uint(resource.region_id, UINT32_MAX - 1, f"{path}.region_id")
        if resource_id in resources_by_id:
            _fail("RPR-SEM-0009", f"{path}.resource_id", "duplicate resource identifier")
        if region_id not in parents:
            _fail("RPR-SEM-0009", f"{path}.region_id", "resource references an unknown region")
        if not isinstance(resource.ownership, str) or resource.ownership not in {"owned", "borrowed"}:
            _fail("RPR-SEM-0009", f"{path}.ownership", "ownership must be 'owned' or 'borrowed'")
        if type(resource.must_consume) is not bool:
            _fail("RPR-SEM-0009", f"{path}.must_consume", "must_consume must be boolean")
        if type(resource.mutable_access) is not bool:
            _fail("RPR-SEM-0009", f"{path}.mutable_access", "mutable_access must be boolean")
        if resource.ownership == "borrowed" and resource.must_consume:
            _fail("RPR-SEM-0009", f"{path}.must_consume", "borrowed resources cannot carry an owner drop obligation")
        resources_by_id[resource_id] = resource
        states[resource_id] = "live"

    for index, event in enumerate(events):
        path = f"$.ownership_events[{index}]"
        if not isinstance(event, OwnershipEvent):
            _fail("RPR-SEM-0009", path, "expected an OwnershipEvent record")
        resource_id = _uint(event.resource_id, UINT32_MAX - 1, f"{path}.resource_id")
        resource = resources_by_id.get(resource_id)
        if resource is None:
            _fail("RPR-SEM-0009", f"{path}.resource_id", "event references an unknown resource")
        operation = event.operation
        if not isinstance(operation, str) or operation not in _OPERATIONS:
            _fail("RPR-SEM-0009", f"{path}.operation", "unknown ownership operation")
        state = states[resource_id]
        if state != "live":
            _fail("RPR-SEM-0009", path, f"resource is used after {state}")

        if operation in {"borrow_read", "borrow_write"}:
            borrow_id = _uint(event.borrow_id, UINT32_MAX - 1, f"{path}.borrow_id")
            if event.region_id is not None:
                _fail("RPR-SEM-0009", f"{path}.region_id", "borrow access does not accept a region")
            borrow = active_borrows.get(borrow_id)
            if borrow is None or borrow[0] != resource_id:
                _fail("RPR-SEM-0009", f"{path}.borrow_id", "borrow access requires an active borrow of this resource")
            if operation == "borrow_write" and not borrow[2]:
                _fail("RPR-SEM-0009", path, "borrow write requires an exclusive mutable borrow")
            continue

        if operation in {"borrow_shared", "borrow_mut"}:
            borrow_id = _uint(event.borrow_id, UINT32_MAX - 1, f"{path}.borrow_id")
            region_id = _uint(event.region_id, UINT32_MAX - 1, f"{path}.region_id")
            if borrow_id in used_borrow_ids:
                _fail("RPR-SEM-0009", f"{path}.borrow_id", "borrow identifiers must never be reused")
            if region_id not in parents or not _is_ancestor(parents, resource.region_id, region_id):
                _fail("RPR-SEM-0009", f"{path}.region_id", "borrow region must be nested inside the resource region")
            existing = [borrow for borrow in active_borrows.values() if borrow[0] == resource_id]
            if operation == "borrow_mut" and resource.ownership == "borrowed" and not resource.mutable_access:
                _fail("RPR-SEM-0009", path, "shared borrowed resource cannot be mutably reborrowed")
            if operation == "borrow_mut" and existing:
                _fail("RPR-SEM-0009", path, "mutable borrow requires exclusive access")
            if operation == "borrow_shared" and any(borrow[2] for borrow in existing):
                _fail("RPR-SEM-0009", path, "shared borrow conflicts with an active mutable borrow")
            used_borrow_ids.add(borrow_id)
            active_borrows[borrow_id] = (resource_id, region_id, operation == "borrow_mut")
            continue

        if operation == "end_borrow":
            borrow_id = _uint(event.borrow_id, UINT32_MAX - 1, f"{path}.borrow_id")
            if event.region_id is not None:
                _fail("RPR-SEM-0009", f"{path}.region_id", "end_borrow does not accept a region")
            borrow = active_borrows.get(borrow_id)
            if borrow is None or borrow[0] != resource_id:
                _fail("RPR-SEM-0009", f"{path}.borrow_id", "borrow is unknown, already ended or belongs to another resource")
            del active_borrows[borrow_id]
            continue

        if event.borrow_id is not None or event.region_id is not None:
            _fail("RPR-SEM-0009", path, "non-borrow operations cannot carry borrow or region identifiers")
        existing = [borrow for borrow in active_borrows.values() if borrow[0] == resource_id]
        if operation == "read":
            if any(borrow[2] for borrow in existing):
                _fail("RPR-SEM-0009", path, "owner read conflicts with an active mutable borrow")
        elif operation == "write":
            if resource.ownership == "borrowed" and not resource.mutable_access:
                _fail("RPR-SEM-0009", path, "shared borrowed resource cannot be written")
            if existing:
                _fail("RPR-SEM-0009", path, "write conflicts with an active borrow")
        elif operation in {"move", "drop"}:
            if resource.ownership != "owned":
                _fail("RPR-SEM-0009", path, f"borrowed resource cannot be {operation}d")
            if existing:
                _fail("RPR-SEM-0009", path, f"cannot {operation} while borrows are active")
            states[resource_id] = "moved" if operation == "move" else "dropped"

    if active_borrows:
        borrow_id = min(active_borrows)
        _fail("RPR-SEM-0009", "$.ownership_events", f"borrow {borrow_id} is not ended")
    for index, resource in enumerate(resources):
        if resource.ownership == "owned" and resource.must_consume and states[resource.resource_id] == "live":
            _fail("RPR-SEM-0009", f"$.resources[{index}]", "owned resource must be moved or dropped exactly once")


def analyze_semantic_obligations(
    contract: SemanticObligationContract,
    *,
    ownership_cfg: object | None = None,
) -> SemanticAnalysis:
    """Verify execution obligations, optionally using control-flow ownership.

    The legacy linear event trace remains the default for compatibility.
    Supplying ownership_cfg selects the CFG-aware path and requires an empty
    linear trace so the two ownership representations cannot conflict.
    """
    if not isinstance(contract, SemanticObligationContract):
        _fail("RPR-SEM-0001", "$", "expected a SemanticObligationContract")
    if type(contract.version) is not int or contract.version != SEMANTIC_OBLIGATIONS_VERSION:
        _fail("RPR-SEM-0001", "$.version", "unsupported semantic obligation version")
    _validate_target(contract.target)
    if not isinstance(contract.granted_effects, tuple):
        _fail("RPR-SEM-0003", "$.granted_effects", "granted effects must be an immutable tuple")
    granted = _effect_tuple(contract.granted_effects, "$.granted_effects")
    for name in ("functions", "regions", "resources", "ownership_events"):
        if not isinstance(getattr(contract, name), tuple):
            _fail("RPR-SEM-0001", f"$.{name}", "collection must be an immutable tuple")
    _validate_budget(contract.budget)
    analysis = _effect_closure(contract.functions, granted)
    if ownership_cfg is None:
        _validate_ownership(contract.regions, contract.resources, contract.ownership_events)
    else:
        if contract.ownership_events:
            _fail(
                "RPR-SEM-0009", "$.ownership_events",
                "use either the linear ownership trace or ownership_cfg, not both",
            )
        from .ownership_cfg import verify_ownership_cfg

        verify_ownership_cfg(contract.regions, contract.resources, ownership_cfg)
    return analysis


def verify_semantic_obligations(
    contract: SemanticObligationContract,
    *,
    ownership_cfg: object | None = None,
) -> bool:
    """Return True only when all static obligations are valid; failures raise."""
    analyze_semantic_obligations(contract, ownership_cfg=ownership_cfg)
    return True
