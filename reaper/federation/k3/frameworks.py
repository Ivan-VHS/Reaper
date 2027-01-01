"""Finite typed Frame–Work composition for Kaskad's framework model.

This module implements only finite, explicit software graphs. It does not alter
K3 axioms, radix semantics, or the epistemic status of mathematical claims.
"""
from __future__ import annotations

from dataclasses import dataclass
from collections import deque
from typing import Iterable


class FrameworkCompositionError(ValueError):
    """A finite framework graph is ill-typed, cyclic, or over budget."""


@dataclass(frozen=True)
class Port:
    name: str
    value_type: str
    direction: str  # "input" or "output"


@dataclass(frozen=True)
class Frame:
    frame_id: str
    ports: tuple[Port, ...]


@dataclass(frozen=True)
class Work:
    work_id: str
    frame_id: str
    dependencies: tuple[str, ...] = ()
    estimated_ms: int = 0
    memory_bytes: int = 0


@dataclass(frozen=True)
class Binding:
    source_work: str
    source_port: str
    target_work: str
    target_port: str


@dataclass(frozen=True)
class FrameworkPlan:
    ordered_work: tuple[str, ...]
    edges: tuple[tuple[str, str], ...]
    total_estimated_ms: int
    total_memory_bytes: int


def compose_framework(
    frames: Iterable[Frame],
    work_items: Iterable[Work],
    bindings: Iterable[Binding] = (),
    *,
    max_estimated_ms: int = 60_000,
    max_memory_bytes: int = 256 * 1024 * 1024,
) -> FrameworkPlan:
    frame_list = tuple(frames)
    work_list = tuple(work_items)
    binding_list = tuple(bindings)
    if not frame_list or not work_list:
        raise FrameworkCompositionError("at least one frame and one work item are required")
    if max_estimated_ms < 0 or max_memory_bytes < 0:
        raise FrameworkCompositionError("resource budgets must be non-negative")

    frame_map: dict[str, Frame] = {}
    for frame in frame_list:
        if not frame.frame_id or frame.frame_id in frame_map:
            raise FrameworkCompositionError("frame ids must be non-empty and unique")
        names: set[str] = set()
        for port in frame.ports:
            if not port.name or port.name in names or not port.value_type:
                raise FrameworkCompositionError(f"{frame.frame_id}: invalid or duplicate port")
            if port.direction not in {"input", "output"}:
                raise FrameworkCompositionError(f"{frame.frame_id}: invalid port direction")
            names.add(port.name)
        frame_map[frame.frame_id] = frame

    work_map: dict[str, Work] = {}
    for item in work_list:
        if not item.work_id or item.work_id in work_map:
            raise FrameworkCompositionError("work ids must be non-empty and unique")
        if item.frame_id not in frame_map:
            raise FrameworkCompositionError(f"{item.work_id}: unknown frame {item.frame_id}")
        if item.estimated_ms < 0 or item.memory_bytes < 0:
            raise FrameworkCompositionError(f"{item.work_id}: negative resource estimate")
        if len(set(item.dependencies)) != len(item.dependencies):
            raise FrameworkCompositionError(f"{item.work_id}: duplicate dependency")
        work_map[item.work_id] = item

    edges: set[tuple[str, str]] = set()
    for item in work_list:
        for dependency in item.dependencies:
            if dependency not in work_map or dependency == item.work_id:
                raise FrameworkCompositionError(f"{item.work_id}: invalid dependency {dependency}")
            edges.add((dependency, item.work_id))

    occupied_inputs: set[tuple[str, str]] = set()
    for binding in binding_list:
        if binding.source_work not in work_map or binding.target_work not in work_map:
            raise FrameworkCompositionError("binding references unknown work")
        source_frame = frame_map[work_map[binding.source_work].frame_id]
        target_frame = frame_map[work_map[binding.target_work].frame_id]
        source = next((p for p in source_frame.ports if p.name == binding.source_port), None)
        target = next((p for p in target_frame.ports if p.name == binding.target_port), None)
        if source is None or target is None:
            raise FrameworkCompositionError("binding references unknown port")
        if source.direction != "output" or target.direction != "input":
            raise FrameworkCompositionError("bindings must connect output ports to input ports")
        if source.value_type != target.value_type:
            raise FrameworkCompositionError(
                f"incompatible port types: {source.value_type} -> {target.value_type}"
            )
        target_key = (binding.target_work, binding.target_port)
        if target_key in occupied_inputs:
            raise FrameworkCompositionError("input port has more than one binding")
        occupied_inputs.add(target_key)
        if binding.source_work != binding.target_work:
            edges.add((binding.source_work, binding.target_work))

    indegree = {work_id: 0 for work_id in work_map}
    successors: dict[str, list[str]] = {work_id: [] for work_id in work_map}
    for source, target in edges:
        indegree[target] += 1
        successors[source].append(target)

    ready = deque(item.work_id for item in work_list if indegree[item.work_id] == 0)
    order: list[str] = []
    while ready:
        current = ready.popleft()
        order.append(current)
        for target in sorted(successors[current]):
            indegree[target] -= 1
            if indegree[target] == 0:
                ready.append(target)
    if len(order) != len(work_map):
        raise FrameworkCompositionError("work graph contains a dependency cycle")

    total_ms = sum(item.estimated_ms for item in work_list)
    total_memory = sum(item.memory_bytes for item in work_list)
    if total_ms > max_estimated_ms:
        raise FrameworkCompositionError("estimated execution time exceeds the framework budget")
    if total_memory > max_memory_bytes:
        raise FrameworkCompositionError("memory estimate exceeds the framework budget")

    return FrameworkPlan(
        ordered_work=tuple(order),
        edges=tuple(sorted(edges)),
        total_estimated_ms=total_ms,
        total_memory_bytes=total_memory,
    )
