"""Deterministic ownership for files and external runtime resources."""

from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path
from typing import TextIO

from .errors import ReaperRuntimeError


@dataclass(frozen=True, slots=True)
class ResourceHandle:
    manager_id: int
    resource_id: int


class ResourceError(ReaperRuntimeError):
    """Raised when a managed resource cannot be used safely."""


class ResourceManager:
    def __init__(self, max_open: int = 64) -> None:
        self.max_open = max_open
        self._manager_id = id(self)
        self._next_id = 1
        self._files: dict[int, tuple[TextIO, str]] = {}

    def open_text(
        self,
        path: str,
        mode: str = "r",
        base_dir: str | Path | None = None,
    ) -> ResourceHandle:
        if mode not in {"r", "w", "a", "x"}:
            raise ResourceError("file mode must be one of: r, w, a, x")

        if len(self._files) >= self.max_open:
            raise ResourceError(f"open resource limit ({self.max_open}) exceeded")

        target = Path(path)
        if not target.is_absolute() and base_dir is not None:
            target = Path(base_dir) / target

        target = target.resolve()

        try:
            stream = target.open(mode, encoding="utf-8", newline="")
        except OSError as error:
            raise ResourceError(f"cannot open {target}: {error}") from error

        resource_id = self._next_id
        self._next_id += 1
        self._files[resource_id] = (stream, mode)

        return ResourceHandle(self._manager_id, resource_id)

    def _get(
        self,
        handle: ResourceHandle,
        operation: str,
    ) -> tuple[TextIO, str]:
        if not isinstance(handle, ResourceHandle) or handle.manager_id != self._manager_id:
            raise ResourceError("invalid or foreign resource handle")

        try:
            stream, mode = self._files[handle.resource_id]
        except KeyError as error:
            raise ResourceError("resource is already closed or unknown") from error

        if operation == "read" and mode != "r":
            raise ResourceError("resource is not open for reading")

        if operation == "write" and mode not in {"w", "a", "x"}:
            raise ResourceError("resource is not open for writing")

        return stream, mode

    def read(self, handle: ResourceHandle) -> str:
        stream, _ = self._get(handle, "read")

        try:
            return stream.read()
        except OSError as error:
            raise ResourceError(f"file read failed: {error}") from error

    def write(self, handle: ResourceHandle, value: str) -> int:
        stream, _ = self._get(handle, "write")

        if not isinstance(value, str):
            raise ResourceError("file_write expects text")

        try:
            return stream.write(value)
        except OSError as error:
            raise ResourceError(f"file write failed: {error}") from error

    def close(self, handle: ResourceHandle) -> None:
        stream, _ = self._get(handle, "close")

        try:
            stream.close()
        finally:
            self._files.pop(handle.resource_id, None)

    def close_all(self) -> list[str]:
        failures: list[str] = []

        for resource_id, (stream, _mode) in list(self._files.items()):
            try:
                stream.close()
            except OSError as error:
                failures.append(str(error))
            finally:
                self._files.pop(resource_id, None)

        return failures

    def stats(self) -> dict[str, int]:
        return {
            "open_files": len(self._files),
            "limit": self.max_open,
        }



class RegionError(ResourceError):
    """A region operation violates ownership, borrow or lifetime rules."""


@dataclass(slots=True)
class _RegionSlot:
    generation: int
    value: object
    owner_nonce: object
    borrow_modes: dict[int, str]


class RegionReference:
    """Unique owner for one allocation inside a Region."""

    __slots__ = ("_region", "_resource_id", "_generation", "_owner_nonce", "_valid")

    def __init__(self, region, resource_id: int, generation: int, owner_nonce: object) -> None:
        self._region = region
        self._resource_id = resource_id
        self._generation = generation
        self._owner_nonce = owner_nonce
        self._valid = True

    def _slot(self):
        if not self._valid:
            raise RegionError("owner was moved or invalidated")
        return self._region._resolve_owner(self)

    def read(self):
        slot = self._slot()
        if any(mode == "exclusive" for mode in slot.borrow_modes.values()):
            raise RegionError("owner cannot be read while an exclusive borrow is active")
        return slot.value

    def write(self, value) -> None:
        slot = self._slot()
        if slot.borrow_modes:
            raise RegionError("cannot mutate an owner while borrows are active")
        slot.value = value

    def can_move(self) -> bool:
        try:
            slot = self._slot()
        except RegionError:
            return False
        return not slot.borrow_modes

    def move(self) -> "RegionReference":
        slot = self._slot()
        if slot.borrow_modes:
            raise RegionError("cannot move an owner while borrows are active")
        nonce = object()
        slot.owner_nonce = nonce
        self._valid = False
        return RegionReference(self._region, self._resource_id, self._generation, nonce)


class BorrowedReference:
    """Non-owning view valid only while its borrow lease is active."""

    __slots__ = ("_region", "_resource_id", "_generation", "_lease_id", "_active", "_mutable")

    def __init__(self, region, resource_id, generation, lease_id, mutable) -> None:
        self._region = region
        self._resource_id = resource_id
        self._generation = generation
        self._lease_id = lease_id
        self._active = True
        self._mutable = mutable

    def _slot(self):
        if not self._active:
            raise RegionError("borrow has expired")
        return self._region._resolve_borrow(self)

    def read(self):
        return self._slot().value

    def write(self, value) -> None:
        if not self._mutable:
            raise RegionError("shared borrow is read-only")
        self._slot().value = value


class _BorrowScope:
    def __init__(self, region, reference, mutable: bool) -> None:
        self.region = region
        self.reference = reference
        self.mutable = mutable
        self.borrowed = None

    def __enter__(self):
        self.borrowed = self.region._begin_borrow(self.reference, self.mutable)
        return self.borrowed

    def __exit__(self, exc_type, exc, tb):
        if self.borrowed is not None:
            self.region._end_borrow(self.borrowed)
        return False


class Region:
    """Bounded region with unique owners and scoped shared/exclusive borrows."""

    def __init__(self, name: str = "region", max_items: int = 4096) -> None:
        if isinstance(max_items, bool) or not isinstance(max_items, int) or max_items < 1:
            raise ValueError("max_items must be a positive integer")
        if not isinstance(name, str) or not name:
            raise ValueError("region name must be non-empty")
        self.name = name
        self.max_items = max_items
        self._slots: dict[int, _RegionSlot] = {}
        self._next_resource_id = 1
        self._next_lease_id = 1
        self._closed = False
        self._retired = False

    @property
    def is_closed(self) -> bool:
        return self._closed

    @property
    def is_retired(self) -> bool:
        return self._retired

    def allocate(self, value) -> RegionReference:
        if self._closed or self._retired:
            raise RegionError("region is closed or retired")
        if len(self._slots) >= self.max_items:
            raise RegionError(f"region allocation limit ({self.max_items}) exceeded")
        resource_id = self._next_resource_id
        self._next_resource_id += 1
        nonce = object()
        self._slots[resource_id] = _RegionSlot(1, value, nonce, {})
        return RegionReference(self, resource_id, 1, nonce)

    def _resolve_owner(self, reference: RegionReference) -> _RegionSlot:
        if self._closed or reference._region is not self:
            raise RegionError("owner belongs to a closed or foreign region")
        slot = self._slots.get(reference._resource_id)
        if slot is None or slot.generation != reference._generation or slot.owner_nonce is not reference._owner_nonce:
            raise RegionError("stale, moved or invalid owner handle")
        return slot

    def _resolve_borrow(self, reference: BorrowedReference) -> _RegionSlot:
        if self._closed or reference._region is not self:
            raise RegionError("borrow belongs to a closed or foreign region")
        slot = self._slots.get(reference._resource_id)
        if slot is None or slot.generation != reference._generation:
            raise RegionError("borrow owner has expired")
        if reference._lease_id not in slot.borrow_modes:
            raise RegionError("borrow lease is no longer active")
        return slot

    def borrow(self, reference: RegionReference, *, mutable: bool = False):
        return _BorrowScope(self, reference, mutable)

    def _begin_borrow(self, reference: RegionReference, mutable: bool) -> BorrowedReference:
        slot = self._resolve_owner(reference)
        if mutable and slot.borrow_modes:
            raise RegionError("exclusive borrow conflicts with an active borrow")
        if not mutable and any(mode == "exclusive" for mode in slot.borrow_modes.values()):
            raise RegionError("shared borrow conflicts with an exclusive borrow")
        lease_id = self._next_lease_id
        self._next_lease_id += 1
        slot.borrow_modes[lease_id] = "exclusive" if mutable else "shared"
        return BorrowedReference(self, reference._resource_id, reference._generation, lease_id, mutable)

    def _end_borrow(self, reference: BorrowedReference) -> None:
        slot = self._slots.get(reference._resource_id)
        if slot is not None and slot.generation == reference._generation:
            slot.borrow_modes.pop(reference._lease_id, None)
        reference._active = False

    def close(self) -> None:
        if self._closed:
            return
        active = sum(len(slot.borrow_modes) for slot in self._slots.values())
        if active:
            raise RegionError(f"cannot close region while {active} borrow lease(s) are active")
        for slot in self._slots.values():
            slot.generation += 1
            slot.owner_nonce = object()
        self._slots.clear()
        self._closed = True

    def retire(self) -> None:
        if self._closed:
            raise RegionError("closed region cannot be retired")
        self._retired = True


class EpochManager:
    """Reclaims retired regions only at an explicit epoch boundary."""

    def __init__(self) -> None:
        self.epoch = 0
        self._regions: list[Region] = []
        self._retired: list[Region] = []

    def create_region(self, name: str | None = None, *, max_items: int = 4096) -> Region:
        region = Region(name or f"epoch-{self.epoch}-region-{len(self._regions) + 1}", max_items)
        self._regions.append(region)
        return region

    def retire(self, region: Region) -> None:
        if region not in self._regions:
            raise RegionError("region belongs to another epoch manager")
        if region.is_closed:
            raise RegionError("region is already closed")
        if region not in self._retired:
            region.retire()
            self._retired.append(region)

    def advance(self) -> tuple[str, ...]:
        self.epoch += 1
        reclaimed: list[str] = []
        remaining: list[Region] = []
        for region in self._retired:
            try:
                region.close()
            except RegionError:
                remaining.append(region)
                continue
            reclaimed.append(region.name)
        self._retired = remaining
        self._regions = [region for region in self._regions if not region.is_closed]
        return tuple(reclaimed)
