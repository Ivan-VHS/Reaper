"""Control-flow-aware ownership validation for Reaper semantic IR.

Unlike the linear event-trace verifier, this pass checks every reachable CFG
edge and requires ownership states to agree at joins. It is deliberately
conservative: path-dependent ownership requires an explicit future merge
contract rather than an implicit merge.
"""
from __future__ import annotations

from collections import deque
from collections.abc import Mapping
from dataclasses import dataclass

from .semantic_obligations import (
    MAX_OWNERSHIP_EVENTS,
    MAX_REGIONS,
    MAX_RESOURCES,
    MemoryRegion,
    OwnershipEvent,
    Resource,
    SemanticObligationError,
    _is_ancestor,
    _uint,
    _validate_regions,
)

MAX_CFG_BLOCKS = 16_384
MAX_CFG_EDGES = 32_768
_OPERATIONS = frozenset({
    "read", "write", "borrow_read", "borrow_write",
    "borrow_shared", "borrow_mut", "end_borrow", "move", "drop",
})


@dataclass(frozen=True, slots=True)
class OwnershipBlock:
    """One basic block's ordered ownership events and possible successors."""

    block_id: str
    events: tuple[OwnershipEvent, ...] = ()
    successors: tuple[str, ...] = ()


@dataclass(frozen=True, slots=True)
class OwnershipCFG:
    """A bounded control-flow graph with explicit function exit blocks."""

    entry_block: str
    exit_blocks: tuple[str, ...]
    blocks: tuple[OwnershipBlock, ...]


@dataclass(frozen=True, slots=True)
class OwnershipCFGReport:
    """Deterministic summary of a successfully checked ownership graph."""

    block_count: int
    edge_count: int
    event_count: int
    reachable_blocks: tuple[str, ...]
    exit_blocks: tuple[str, ...]


@dataclass(frozen=True, slots=True)
class _FlowState:
    resource_states: tuple[tuple[int, str], ...]
    active_borrows: tuple[tuple[int, int, int, bool], ...]


def _fail(path: str, message: str) -> None:
    raise SemanticObligationError("RPR-SEM-0010", path, message)


def _freeze_state(
    states: dict[int, str],
    borrows: dict[int, tuple[int, int, bool]],
) -> _FlowState:
    return _FlowState(
        tuple(sorted(states.items())),
        tuple(sorted(
            (borrow_id, resource_id, region_id, mutable)
            for borrow_id, (resource_id, region_id, mutable) in borrows.items()
        )),
    )


def _thaw_state(
    state: _FlowState,
) -> tuple[dict[int, str], dict[int, tuple[int, int, bool]]]:
    return (
        dict(state.resource_states),
        {
            borrow_id: (resource_id, region_id, mutable)
            for borrow_id, resource_id, region_id, mutable in state.active_borrows
        },
    )


def _apply_event(
    event: OwnershipEvent,
    path: str,
    states: dict[int, str],
    active_borrows: dict[int, tuple[int, int, bool]],
    resources: dict[int, Resource],
    parents: dict[int, int | None],
) -> None:
    if not isinstance(event, OwnershipEvent):
        _fail(path, "expected an OwnershipEvent record")

    resource_id = _uint(event.resource_id, (1 << 32) - 2, f"{path}.resource_id")
    resource = resources.get(resource_id)
    if resource is None:
        _fail(f"{path}.resource_id", "event references an unknown resource")

    operation = event.operation
    if not isinstance(operation, str) or operation not in _OPERATIONS:
        _fail(f"{path}.operation", "unknown ownership operation")

    state = states[resource_id]
    if state != "live":
        _fail(path, f"resource is used after {state}")

    if operation in {"borrow_read", "borrow_write"}:
        borrow_id = _uint(event.borrow_id, (1 << 32) - 2, f"{path}.borrow_id")
        if event.region_id is not None:
            _fail(f"{path}.region_id", "borrow access does not accept a region")
        borrow = active_borrows.get(borrow_id)
        if borrow is None or borrow[0] != resource_id:
            _fail(f"{path}.borrow_id", "borrow access requires an active borrow of this resource")
        if operation == "borrow_write" and not borrow[2]:
            _fail(path, "borrow write requires an exclusive mutable borrow")
        return

    if operation in {"borrow_shared", "borrow_mut"}:
        borrow_id = _uint(event.borrow_id, (1 << 32) - 2, f"{path}.borrow_id")
        region_id = _uint(event.region_id, (1 << 32) - 2, f"{path}.region_id")
        if region_id not in parents or not _is_ancestor(parents, resource.region_id, region_id):
            _fail(f"{path}.region_id", "borrow region must be nested inside the resource region")
        if borrow_id in active_borrows:
            _fail(f"{path}.borrow_id", "borrow identifier is already active")
        existing = [
            borrow for borrow in active_borrows.values()
            if borrow[0] == resource_id
        ]
        if operation == "borrow_mut":
            if resource.ownership == "borrowed" and not resource.mutable_access:
                _fail(path, "shared borrowed resource cannot be mutably reborrowed")
            if existing:
                _fail(path, "mutable borrow requires exclusive access")
        elif any(borrow[2] for borrow in existing):
            _fail(path, "shared borrow conflicts with an active mutable borrow")
        active_borrows[borrow_id] = (
            resource_id, region_id, operation == "borrow_mut"
        )
        return

    if operation == "end_borrow":
        borrow_id = _uint(event.borrow_id, (1 << 32) - 2, f"{path}.borrow_id")
        if event.region_id is not None:
            _fail(f"{path}.region_id", "end_borrow does not accept a region")
        borrow = active_borrows.get(borrow_id)
        if borrow is None or borrow[0] != resource_id:
            _fail(f"{path}.borrow_id", "borrow is unknown, already ended or belongs to another resource")
        del active_borrows[borrow_id]
        return

    if event.borrow_id is not None or event.region_id is not None:
        _fail(path, "non-borrow operations cannot carry borrow or region identifiers")

    existing = [
        borrow for borrow in active_borrows.values()
        if borrow[0] == resource_id
    ]
    if operation == "read":
        if any(borrow[2] for borrow in existing):
            _fail(path, "owner read conflicts with an active mutable borrow")
    elif operation == "write":
        if resource.ownership == "borrowed" and not resource.mutable_access:
            _fail(path, "shared borrowed resource cannot be written")
        if existing:
            _fail(path, "write conflicts with an active borrow")
    elif operation in {"move", "drop"}:
        if resource.ownership != "owned":
            _fail(path, f"borrowed resource cannot be {operation}d")
        if existing:
            _fail(path, f"cannot {operation} while borrows are active")
        states[resource_id] = "moved" if operation == "move" else "dropped"


def verify_ownership_cfg(
    regions: tuple[MemoryRegion, ...],
    resources: tuple[Resource, ...],
    cfg: OwnershipCFG,
) -> OwnershipCFGReport:
    """Check ownership safety across all reachable CFG paths.

    Every incoming edge to a join must carry exactly the same resource and
    borrow state. Each declared exit must have no active borrows and must have
    consumed every owned resource whose must_consume flag is true.
    """
    if not isinstance(cfg, OwnershipCFG):
        _fail("$.cfg", "expected an OwnershipCFG record")
    if not isinstance(regions, tuple) or not isinstance(resources, tuple):
        _fail("$", "regions and resources must be immutable tuples")
    if not isinstance(cfg.blocks, tuple) or not isinstance(cfg.exit_blocks, tuple):
        _fail("$.cfg", "blocks and exit_blocks must be immutable tuples")
    if not cfg.blocks or len(cfg.blocks) > MAX_CFG_BLOCKS:
        _fail("$.cfg.blocks", f"block count must be between 1 and {MAX_CFG_BLOCKS}")
    if len(regions) > MAX_REGIONS or len(resources) > MAX_RESOURCES:
        _fail("$.cfg", "region or resource count exceeds the semantic v1 bound")

    parents = _validate_regions(regions)
    resources_by_id: dict[int, Resource] = {}
    initial_states: dict[int, str] = {}
    for index, resource in enumerate(resources):
        path = f"$.resources[{index}]"
        if not isinstance(resource, Resource):
            _fail(path, "expected a Resource record")
        resource_id = _uint(resource.resource_id, (1 << 32) - 2, f"{path}.resource_id")
        region_id = _uint(resource.region_id, (1 << 32) - 2, f"{path}.region_id")
        if resource_id in resources_by_id:
            _fail(f"{path}.resource_id", "duplicate resource identifier")
        if region_id not in parents:
            _fail(f"{path}.region_id", "resource references an unknown region")
        if not isinstance(resource.ownership, str) or resource.ownership not in {"owned", "borrowed"}:
            _fail(f"{path}.ownership", "ownership must be 'owned' or 'borrowed'")
        if type(resource.must_consume) is not bool or type(resource.mutable_access) is not bool:
            _fail(path, "ownership flags must be booleans")
        if resource.ownership == "borrowed" and resource.must_consume:
            _fail(f"{path}.must_consume", "borrowed resources cannot carry an owner drop obligation")
        resources_by_id[resource_id] = resource
        initial_states[resource_id] = "live"

    if (
        not cfg.exit_blocks
        or any(not isinstance(item, str) or not item for item in cfg.exit_blocks)
        or len(set(cfg.exit_blocks)) != len(cfg.exit_blocks)
    ):
        _fail("$.cfg.exit_blocks", "at least one unique non-empty exit identifier is required")
    if not isinstance(cfg.entry_block, str) or not cfg.entry_block:
        _fail("$.cfg.entry_block", "entry block must be non-empty text")

    blocks_by_id: dict[str, OwnershipBlock] = {}
    total_edges = 0
    total_events = 0
    defined_borrow_ids: set[int] = set()
    for index, block in enumerate(cfg.blocks):
        path = f"$.cfg.blocks[{index}]"
        if not isinstance(block, OwnershipBlock):
            _fail(path, "expected an OwnershipBlock record")
        if not isinstance(block.block_id, str) or not block.block_id or len(block.block_id) > 128:
            _fail(f"{path}.block_id", "block identifier must contain 1..128 characters")
        if block.block_id in blocks_by_id:
            _fail(f"{path}.block_id", "duplicate block identifier")
        if not isinstance(block.events, tuple) or not isinstance(block.successors, tuple):
            _fail(path, "events and successors must be immutable tuples")
        if any(not isinstance(item, str) or not item for item in block.successors):
            _fail(f"{path}.successors", "successor identifiers must be non-empty text")
        if len(set(block.successors)) != len(block.successors):
            _fail(f"{path}.successors", "duplicate successor edge")
        total_edges += len(block.successors)
        total_events += len(block.events)
        if total_edges > MAX_CFG_EDGES or total_events > MAX_OWNERSHIP_EVENTS:
            _fail("$.cfg", "CFG edge or ownership-event bound exceeded")
        for event_index, event in enumerate(block.events):
            if not isinstance(event, OwnershipEvent):
                _fail(f"{path}.events[{event_index}]", "expected an OwnershipEvent record")
            if not isinstance(event.operation, str):
                _fail(f"{path}.events[{event_index}].operation", "operation must be text")
            if event.operation in {"borrow_shared", "borrow_mut"}:
                borrow_id = _uint(
                    event.borrow_id, (1 << 32) - 2,
                    f"{path}.events[{event_index}].borrow_id",
                )
                if borrow_id in defined_borrow_ids:
                    _fail(f"{path}.events[{event_index}].borrow_id", "borrow identifiers must be unique across the CFG")
                defined_borrow_ids.add(borrow_id)
        blocks_by_id[block.block_id] = block

    if cfg.entry_block not in blocks_by_id:
        _fail("$.cfg.entry_block", "entry block does not exist")
    if any(exit_id not in blocks_by_id for exit_id in cfg.exit_blocks):
        _fail("$.cfg.exit_blocks", "an exit block does not exist")
    for block_id, block in blocks_by_id.items():
        for successor in block.successors:
            if successor not in blocks_by_id:
                _fail(f"$.cfg.blocks[{block_id}].successors", f"unknown successor {successor!r}")
    terminal_blocks = {
        block_id for block_id, block in blocks_by_id.items()
        if not block.successors
    }
    if terminal_blocks != set(cfg.exit_blocks):
        _fail("$.cfg.exit_blocks", "declared exits must exactly match terminal blocks")

    reachable: set[str] = set()
    pending = [cfg.entry_block]
    while pending:
        current = pending.pop()
        if current in reachable:
            continue
        reachable.add(current)
        pending.extend(blocks_by_id[current].successors)
    if reachable != set(blocks_by_id):
        _fail("$.cfg.blocks", "unreachable basic block")

    predecessors: dict[str, set[str]] = {block_id: set() for block_id in blocks_by_id}
    for block_id, block in blocks_by_id.items():
        for successor in block.successors:
            predecessors[successor].add(block_id)
    can_reach_exit = set(cfg.exit_blocks)
    pending = list(cfg.exit_blocks)
    while pending:
        current = pending.pop()
        for predecessor in predecessors[current] - can_reach_exit:
            can_reach_exit.add(predecessor)
            pending.append(predecessor)
    if can_reach_exit != set(blocks_by_id):
        _fail("$.cfg.blocks", "a reachable block cannot reach a declared function exit")

    incoming: dict[str, _FlowState] = {
        cfg.entry_block: _freeze_state(initial_states, {})
    }
    worklist = deque([cfg.entry_block])
    processed: set[str] = set()

    while worklist:
        block_id = worklist.popleft()
        if block_id in processed:
            continue
        block = blocks_by_id[block_id]
        states, borrows = _thaw_state(incoming[block_id])
        for event_index, event in enumerate(block.events):
            _apply_event(
                event, f"$.cfg.blocks[{block_id}].events[{event_index}]",
                states, borrows, resources_by_id, parents,
            )

        outgoing = _freeze_state(states, borrows)
        if block_id in cfg.exit_blocks:
            if borrows:
                _fail(
                    f"$.cfg.blocks[{block_id}]",
                    "function exit has active borrows: " + ", ".join(map(str, sorted(borrows))),
                )
            for resource_id, resource in resources_by_id.items():
                if resource.ownership == "owned" and resource.must_consume and states[resource_id] == "live":
                    _fail(
                        f"$.cfg.blocks[{block_id}]",
                        f"owned resource {resource_id} must be moved or dropped on every exit",
                    )

        processed.add(block_id)
        for successor in sorted(block.successors):
            previous = incoming.get(successor)
            if previous is None:
                incoming[successor] = outgoing
                worklist.append(successor)
            elif previous != outgoing:
                _fail(
                    f"$.cfg.blocks[{successor}]",
                    "ownership state differs across incoming control-flow paths; "
                    "use an explicit ownership/value merge before this join",
                )

    if processed != reachable:
        _fail("$.cfg", "ownership data-flow did not reach a stable state")
    return OwnershipCFGReport(
        block_count=len(blocks_by_id),
        edge_count=total_edges,
        event_count=total_events,
        reachable_blocks=tuple(sorted(reachable)),
        exit_blocks=tuple(sorted(cfg.exit_blocks)),
    )


OWNERSHIP_CFG_SCHEMA = "vhs.ownership-cfg.v1"
OWNERSHIP_CFG_VERSION = "1.0.0"


def verify_ownership_cfg_document(document: object) -> OwnershipCFGReport:
    """Validate a portable JSON-compatible CFG ownership document.

    Any language frontend may emit this closed interchange shape, then hand it
    to the common verifier. The function accepts decoded mappings and does not
    parse source code or grant execution capabilities.
    """
    if not isinstance(document, Mapping):
        _fail("$", "ownership CFG document must be an object")
    expected_root = {
        "schema", "version", "regions", "resources",
        "entry_block", "exit_blocks", "blocks",
    }
    if set(document) != expected_root:
        _fail("$", "ownership CFG document has missing or unknown fields")
    if document.get("schema") != OWNERSHIP_CFG_SCHEMA or document.get("version") != OWNERSHIP_CFG_VERSION:
        _fail("$.schema", "unsupported ownership CFG schema or version")

    def array(value: object, path: str) -> list:
        if not isinstance(value, list):
            _fail(path, "expected an array")
        return value

    def record(value: object, path: str, required: set[str], optional: set[str] = set()) -> Mapping:
        if not isinstance(value, Mapping):
            _fail(path, "expected an object")
        keys = set(value)
        if not required.issubset(keys) or keys - required - optional:
            _fail(path, "record has missing or unknown fields")
        return value

    regions: list[MemoryRegion] = []
    for index, value in enumerate(array(document["regions"], "$.regions")):
        path = f"$.regions[{index}]"
        item = record(value, path, {"region_id", "parent_region_id"})
        regions.append(MemoryRegion(item["region_id"], item["parent_region_id"]))

    resources: list[Resource] = []
    for index, value in enumerate(array(document["resources"], "$.resources")):
        path = f"$.resources[{index}]"
        item = record(
            value, path,
            {"resource_id", "region_id", "ownership", "must_consume", "mutable_access"},
        )
        resources.append(Resource(
            item["resource_id"], item["region_id"], item["ownership"],
            item["must_consume"], item["mutable_access"],
        ))

    blocks: list[OwnershipBlock] = []
    for index, value in enumerate(array(document["blocks"], "$.blocks")):
        path = f"$.blocks[{index}]"
        item = record(value, path, {"block_id", "events", "successors"})
        events: list[OwnershipEvent] = []
        for event_index, event_value in enumerate(array(item["events"], f"{path}.events")):
            event_path = f"{path}.events[{event_index}]"
            event = record(
                event_value, event_path, {"resource_id", "operation"},
                {"borrow_id", "region_id"},
            )
            events.append(OwnershipEvent(
                event["resource_id"], event["operation"],
                event.get("borrow_id"), event.get("region_id"),
            ))
        successors = tuple(array(item["successors"], f"{path}.successors"))
        blocks.append(OwnershipBlock(item["block_id"], tuple(events), successors))

    cfg = OwnershipCFG(
        document["entry_block"],
        tuple(array(document["exit_blocks"], "$.exit_blocks")),
        tuple(blocks),
    )
    return verify_ownership_cfg(tuple(regions), tuple(resources), cfg)
