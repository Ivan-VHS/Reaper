"""ZDMO: four source-level objects sharing one checked semantic kernel.

The reference runtime uses these immutable wrappers; the VM delegates to the same
kernel. Obscura storage is bounded scratch memory, not a hidden long-lived heap.
"""
from __future__ import annotations

from dataclasses import dataclass
from typing import Any, Iterable


class ZDMOError(ValueError):
    """A ZDMO contract, type, quota, or lifetime violation."""


@dataclass(frozen=True, slots=True)
class ZeroBalance:
    left: int | float
    right: int | float
    source: str
    result: int = 0


@dataclass(frozen=True, slots=True)
class Medal:
    medal_id: str
    rank: str
    reason: str
    issued_at: int
    source: str


@dataclass(frozen=True, slots=True)
class MedaledValue:
    value: Any
    medal: Medal


@dataclass(slots=True)
class ObscuraReceipt:
    allocation_id: int
    byte_count: int
    tag: str
    created_at: int
    expires_at: int
    active: bool = True


@dataclass(frozen=True, slots=True)
class ObscuraValue:
    value: Any
    receipt: ObscuraReceipt


@dataclass(slots=True)
class _ObscuraAllocation:
    receipt: ObscuraReceipt
    storage: bytearray


class ObscuraPool:
    """A deterministic scratch pool with explicit byte, entry and lifetime bounds."""

    def __init__(self, max_bytes: int = 4096, max_entries: int = 128) -> None:
        if type(max_bytes) is not int or not 1 <= max_bytes <= 1_048_576:
            raise ValueError("Obscura max_bytes must be between 1 and 1048576")
        if type(max_entries) is not int or not 1 <= max_entries <= 4096:
            raise ValueError("Obscura max_entries must be between 1 and 4096")
        self.max_bytes = max_bytes
        self.max_entries = max_entries
        self._next_id = 1
        self._allocations: dict[int, _ObscuraAllocation] = {}
        self._used_bytes = 0
        self._total_reserved = 0
        self._total_released = 0
        self._peak_bytes = 0

    @property
    def used_bytes(self) -> int:
        return self._used_bytes

    def reserve(self, value: Any, specification: Any, tick: int, memory: Any) -> ObscuraValue:
        if not isinstance(specification, dict):
            raise ZDMOError("=$= expects an Obscura specification map")
        unknown = [key for key in specification if key not in {"bytes", "ttl", "tag"}]
        if unknown:
            raise ZDMOError(f"=$= does not accept specification field {unknown[0]!r}")
        byte_count = specification.get("bytes", 8)
        ttl = specification.get("ttl", 64)
        tag = specification.get("tag", "obscura")
        if type(byte_count) is not int or not 1 <= byte_count <= 64:
            raise ZDMOError("=$= bytes must be a whole number from 1 to 64")
        if type(ttl) is not int or not 1 <= ttl <= 1_000_000:
            raise ZDMOError("=$= ttl must be a whole number from 1 to 1000000 ticks")
        if not isinstance(tag, str) or not 1 <= len(tag) <= 128:
            raise ZDMOError("=$= tag must contain 1..128 characters")
        if len(self._allocations) >= self.max_entries:
            raise ZDMOError("Obscura entry budget exceeded")
        if self._used_bytes + byte_count > self.max_bytes:
            raise ZDMOError("Obscura byte budget exceeded")

        allocation_id = self._next_id
        self._next_id += 1
        storage = bytearray(byte_count)
        memory.track(storage)
        receipt = ObscuraReceipt(
            allocation_id=allocation_id,
            byte_count=byte_count,
            tag=tag,
            created_at=tick,
            expires_at=tick + ttl,
        )
        self._allocations[allocation_id] = _ObscuraAllocation(receipt, storage)
        self._used_bytes += byte_count
        self._total_reserved += byte_count
        self._peak_bytes = max(self._peak_bytes, self._used_bytes)
        return ObscuraValue(value, receipt)

    def expire(self, tick: int, memory: Any) -> int:
        expired = [
            allocation_id
            for allocation_id, allocation in self._allocations.items()
            if allocation.receipt.expires_at <= tick
        ]
        for allocation_id in expired:
            self.release(allocation_id, memory)
        return len(expired)

    def release(self, allocation_id: int, memory: Any) -> bool:
        allocation = self._allocations.pop(allocation_id, None)
        if allocation is None:
            return False
        allocation.receipt.active = False
        self._used_bytes -= allocation.receipt.byte_count
        self._total_released += allocation.receipt.byte_count
        memory.release(allocation.storage)
        allocation.storage.clear()
        return True

    def roots(self) -> list[Any]:
        return [allocation.storage for allocation in self._allocations.values()]

    def stats(self) -> dict[str, int]:
        return {
            "active_entries": len(self._allocations),
            "used_bytes": self._used_bytes,
            "max_bytes": self.max_bytes,
            "max_entries": self.max_entries,
            "peak_bytes": self._peak_bytes,
            "total_reserved_bytes": self._total_reserved,
            "total_released_bytes": self._total_released,
        }

    def close(self, memory: Any) -> int:
        active_ids = tuple(self._allocations)
        for allocation_id in active_ids:
            self.release(allocation_id, memory)
        return len(active_ids)


def issue_medal(
    value: Any,
    specification: Any,
    tick: int,
    source: str,
    serial: int,
) -> MedaledValue:
    if not isinstance(specification, dict):
        raise ZDMOError("=+ expects a medal specification map")
    unknown = [key for key in specification if key not in {"rank", "reason", "id"}]
    if unknown:
        raise ZDMOError(f"=+ does not accept specification field {unknown[0]!r}")
    rank = specification.get("rank", "bronze")
    reason = specification.get("reason", "semantic achievement")
    medal_id = specification.get("id", f"zdmo-{serial}")
    if not isinstance(rank, str) or rank not in {"bronze", "silver", "gold", "obscura", "diamond"}:
        raise ZDMOError("=+ rank must be bronze, silver, gold, obscura, or diamond")
    if not isinstance(reason, str) or not 1 <= len(reason) <= 256:
        raise ZDMOError("=+ reason must contain 1..256 characters")
    if not isinstance(medal_id, str) or not 1 <= len(medal_id) <= 128:
        raise ZDMOError("=+ id must contain 1..128 characters")
    return MedaledValue(
        value=value,
        medal=Medal(medal_id, rank, reason, tick, source),
    )


def member_value(value: Any, name: str, tick: int) -> Any:
    """Resolve stable, explicit members; never fall back to arbitrary host reflection."""
    if isinstance(value, ObscuraValue):
        if name == "value":
            return value.value
        if name in {"receipt", "obscura"}:
            return value.receipt
        if name == "live":
            return value.receipt.active and tick < value.receipt.expires_at
        if name in {"medal", "rank", "reason", "medal_id"}:
            return member_value(value.value, name, tick)
        raise KeyError(name)
    if isinstance(value, MedaledValue):
        if name == "value":
            return value.value
        if name == "medal":
            return value.medal
        if name == "rank":
            return value.medal.rank
        if name == "reason":
            return value.medal.reason
        if name == "medal_id":
            return value.medal.medal_id
        raise KeyError(name)
    if isinstance(value, ZeroBalance):
        fields = {
            "left": value.left, "right": value.right,
            "source": value.source, "result": value.result,
        }
        if name in fields:
            return fields[name]
        raise KeyError(name)
    if isinstance(value, Medal):
        fields = {
            "id": value.medal_id, "rank": value.rank, "reason": value.reason,
            "issued_at": value.issued_at, "source": value.source,
        }
        if name in fields:
            return fields[name]
        raise KeyError(name)
    if isinstance(value, ObscuraReceipt):
        fields = {
            "id": value.allocation_id, "bytes": value.byte_count,
            "tag": value.tag, "created_at": value.created_at,
            "expires_at": value.expires_at, "active": value.active,
            "live": value.active and tick < value.expires_at,
        }
        if name in fields:
            return fields[name]
        raise KeyError(name)
    if isinstance(value, dict):
        if name in value:
            return value[name]
        if name == "length":
            return len(value)
        raise KeyError(name)
    if isinstance(value, str) and name == "length":
        return len(value)
    if isinstance(value, (list, tuple)) and name == "length":
        return len(value)
    raise KeyError(name)


def display(value: Any) -> str | None:
    if isinstance(value, ZeroBalance):
        return f"zero({value.left}, {value.right})"
    if isinstance(value, MedaledValue):
        return f"medaled({value.value!r}, rank={value.medal.rank!r}, id={value.medal.medal_id!r})"
    if isinstance(value, ObscuraValue):
        state = "live" if value.receipt.active else "released"
        return (
            f"obscura({value.value!r}, bytes={value.receipt.byte_count}, "
            f"tag={value.receipt.tag!r}, {state})"
        )
    if isinstance(value, Medal):
        return f"Medal({value.medal_id!r}, {value.rank!r}, {value.reason!r})"
    if isinstance(value, ObscuraReceipt):
        return (
            f"ObscuraReceipt(id={value.allocation_id}, bytes={value.byte_count}, "
            f"tag={value.tag!r}, active={value.active})"
        )
    return None


def iter_wrapper_roots(values: Iterable[Any]) -> list[Any]:
    """Keep wrapper payloads visible to the bootstrap heap tracer."""
    roots: list[Any] = []
    for value in values:
        if isinstance(value, (MedaledValue, ObscuraValue)):
            roots.append(value.value)
    return roots


@dataclass(frozen=True, slots=True)
class OperatorContract:
    glyph: str
    name: str
    grammar: str
    type_rule: str
    operational_semantics: str
    denotational_semantics: str
    axioms: tuple[str, ...]
    effects: tuple[str, ...]
    ownership: str
    backends: tuple[str, ...]


CONTRACTS = {
    "+-": OperatorContract(
        "+-", "Zero Balance", "expression \"+-\" expression",
        "Number × Number -> numeric zero; booleans are excluded",
        "Check both operands left-to-right; require exact equality; return zero",
        "The additive identity reached by equality-preserving cancellation",
        ("left = right", "result = 0", "no mutation", "failure is explicit"),
        ("pure", "checked"),
        "scalar; no ownership transfer",
        ("treewalk", "vm", "native-aot:i64", "c17-core"),
    ),
    "--": OperatorContract(
        "--", "Double Dash", "expression \"--\" expression",
        "Number × Number -> Number; fixed-width operands must match",
        "Compute left - (2 * right) with overflow and finiteness checks",
        "A paired debit of two equal right-hand units from the left balance",
        ("result = left - 2*right", "left-to-right", "no mutation", "overflow traps"),
        ("pure", "checked"),
        "scalar; no ownership transfer",
        ("treewalk", "vm", "native-aot:i64", "c17-core"),
    ),
    "=+": OperatorContract(
        "=+", "Medal Assignment", "expression \"=+\" medal-specification",
        "T × MedalSpec -> Medaled<T>",
        "Evaluate value then specification; validate rank/id/reason; create immutable witness",
        "Attach a provenance-bearing achievement witness without changing the payload",
        ("payload is preserved", "medal is immutable", "metadata is validated", "no implicit reflection"),
        ("allocate", "provenance"),
        "owned immutable wrapper; payload remains shared",
        ("treewalk", "vm", "c17-core:i64-record", "native-aot:unsupported"),
    ),
    "=$=": OperatorContract(
        "=$=", "Obscura Accretion", "expression \"=$=\" obscura-specification",
        "T × ObscuraSpec -> Obscura<T>",
        "Reserve at most 64 bytes in a capped pool; attach an expiry tick; release on expiry or scope teardown",
        "A value paired with a finite-lived scratch reservation and an auditable receipt",
        ("pool has byte and entry caps", "ttl is positive", "reservation expires deterministically", "release is idempotent"),
        ("allocate", "mutate-pool", "bounded-resource"),
        "pool-owned scratch bytes; wrapper is tracked; expiry releases storage",
        ("treewalk", "vm", "c17-core:bounded-pool", "native-aot:unsupported"),
    ),
}


def operator_contract(glyph: str) -> OperatorContract:
    try:
        return CONTRACTS[glyph]
    except KeyError as error:
        raise KeyError(f"unknown ZDMO operator: {glyph}") from error
