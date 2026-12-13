"""Explicit dynamic-call registry with signature, ownership and capability gates."""
from __future__ import annotations

import hashlib
import json
from contextlib import ExitStack
from dataclasses import dataclass
from enum import Enum
from typing import Any, Callable, Mapping, Sequence

from .capabilities import CapabilityAuthority, CapabilityDenied, CapabilityToken
from .effects import SUPPORTED_EFFECTS


class DynamicCallError(RuntimeError):
    """A dynamic call could not satisfy its registered contract."""


class OwnershipMode(str, Enum):
    VALUE = "value"
    BORROW_SHARED = "borrow_shared"
    BORROW_EXCLUSIVE = "borrow_exclusive"
    MOVE = "move"


@dataclass(frozen=True, slots=True)
class ParameterContract:
    name: str
    accepted_type: type | tuple[type, ...]
    ownership: OwnershipMode = OwnershipMode.VALUE
    validator: Callable[[Any], bool] | None = None
    type_id: str | None = None
    validator_id: str | None = None

    def validate(self, value: Any) -> None:
        if not isinstance(value, self.accepted_type):
            raise DynamicCallError(f"argument '{self.name}' has an incompatible runtime type")
        if self.validator is not None:
            try:
                valid = self.validator(value)
            except Exception as error:
                raise DynamicCallError(f"argument '{self.name}' refinement failed") from error
            if valid is not True:
                raise DynamicCallError(f"argument '{self.name}' does not satisfy its refinement")

    def canonical_type_id(self) -> str:
        if self.type_id:
            return self.type_id
        types = self.accepted_type if isinstance(self.accepted_type, tuple) else (self.accepted_type,)
        return "|".join(item.__module__ + "." + item.__qualname__ for item in types)


@dataclass(frozen=True, slots=True)
class DynamicFunctionContract:
    symbol: str
    signature_id: str
    parameters: tuple[ParameterContract, ...]
    result_type: type | tuple[type, ...] | None
    effects: tuple[str, ...]
    resource_scope: str


@dataclass(frozen=True, slots=True)
class _RegisteredCall:
    contract: DynamicFunctionContract
    implementation: Callable[..., Any]


class DynamicCallRegistry:
    """Only registered, versioned signatures can cross a dynamic call boundary."""

    def __init__(self, *, max_entries: int = 1024) -> None:
        if isinstance(max_entries, bool) or not isinstance(max_entries, int) or not 1 <= max_entries <= 65_536:
            raise ValueError("max_entries must be in 1..65536")
        self.max_entries = max_entries
        self._calls: dict[str, _RegisteredCall] = {}

    @staticmethod
    def signature_id(symbol, parameters, result_name, effects, resource_scope):
        payload = {
            "contract": "reaper.dynamic-call.v1",
            "symbol": symbol,
            "parameters": [
                {
                    "name": item.name,
                    "type": item.canonical_type_id(),
                    "ownership": item.ownership.value,
                    "validator": item.validator_id,
                }
                for item in parameters
            ],
            "result": result_name,
            "effects": sorted(set(effects)),
            "resource_scope": resource_scope,
        }
        canonical = json.dumps(payload, sort_keys=True, separators=(",", ":")).encode("utf-8")
        return hashlib.sha256(canonical).hexdigest()

    def register(
        self,
        symbol: str,
        parameters: Sequence[ParameterContract],
        implementation: Callable[..., Any],
        *,
        result_type: type | tuple[type, ...] | None = None,
        effects: Sequence[str] = (),
        resource_scope: str,
    ) -> DynamicFunctionContract:
        if not isinstance(symbol, str) or not symbol or len(symbol) > 160:
            raise DynamicCallError("dynamic symbol must be non-empty bounded text")
        if not callable(implementation):
            raise DynamicCallError("registered implementation must be callable")
        if not isinstance(resource_scope, str) or not resource_scope or len(resource_scope) > 512:
            raise DynamicCallError("resource scope must be non-empty bounded text")
        parameters = tuple(parameters)
        names = [item.name for item in parameters]
        if len(names) != len(set(names)) or any(not name for name in names):
            raise DynamicCallError("parameter names must be unique and non-empty")
        if any(not isinstance(item, ParameterContract) for item in parameters):
            raise DynamicCallError("parameters must be ParameterContract values")
        for item in parameters:
            if item.validator is not None and not item.validator_id:
                raise DynamicCallError("custom parameter validators require a stable validator_id")
        if len(effects) > len(SUPPORTED_EFFECTS) or any(
            not isinstance(effect, str) or effect not in SUPPORTED_EFFECTS for effect in effects
        ):
            raise DynamicCallError("effect set contains unknown or unsupported effect names")
        if len(set(effects)) != len(effects):
            raise DynamicCallError("effect set contains duplicate entries")
        normalized_effects = tuple(sorted(effects))
        result_name = (
            "|".join(item.__module__ + "." + item.__qualname__ for item in result_type)
            if isinstance(result_type, tuple)
            else (result_type.__module__ + "." + result_type.__qualname__ if result_type else "Any")
        )
        signature = self.signature_id(
            symbol, parameters, result_name, normalized_effects, resource_scope,
        )
        if symbol in self._calls:
            raise DynamicCallError(f"dynamic symbol '{symbol}' is already registered")
        if len(self._calls) >= self.max_entries:
            raise DynamicCallError("dynamic call registry capacity exhausted")
        contract = DynamicFunctionContract(
            symbol, signature, parameters, result_type,
            normalized_effects, resource_scope,
        )
        self._calls[symbol] = _RegisteredCall(contract, implementation)
        return contract

    def dispatch(
        self,
        symbol: str,
        signature_id: str,
        arguments: Sequence[Any],
        *,
        principal: str,
        authority: CapabilityAuthority | None = None,
        grants: Mapping[str, CapabilityToken] | None = None,
    ) -> Any:
        registered = self._calls.get(symbol)
        if registered is None:
            raise DynamicCallError(f"unregistered dynamic symbol '{symbol}'")
        contract = registered.contract
        if signature_id != contract.signature_id:
            raise DynamicCallError("dynamic call signature identity mismatch")
        if len(arguments) != len(contract.parameters):
            raise DynamicCallError("dynamic call argument count mismatch")

        # Validate every argument before capability checks or ownership changes.
        values = list(arguments)
        linear_ids: set[int] = set()
        for parameter, value in zip(contract.parameters, values):
            parameter.validate(value)
            if parameter.ownership != OwnershipMode.VALUE:
                identity = id(value)
                if identity in linear_ids:
                    raise DynamicCallError("the same resource cannot satisfy multiple linear/borrow parameters")
                linear_ids.add(identity)
            if parameter.ownership == OwnershipMode.MOVE:
                can_move = getattr(value, "can_move", None)
                mover = getattr(value, "move", None)
                if not callable(can_move) or not callable(mover) or can_move() is not True:
                    raise DynamicCallError(f"argument '{parameter.name}' cannot be moved in its current state")
            elif parameter.ownership in {OwnershipMode.BORROW_SHARED, OwnershipMode.BORROW_EXCLUSIVE}:
                if not callable(getattr(value, "borrow", None)):
                    raise DynamicCallError(f"argument '{parameter.name}' does not expose a scoped borrow")

        # Host authority is checked before a move or borrow can alter resource state.
        granted = grants or {}
        for effect in contract.effects:
            token = granted.get(effect)
            if authority is None or token is None:
                raise CapabilityDenied(f"effect '{effect}' is declared but no host grant was supplied")
            authority.verify(
                token, principal=principal,
                resource=contract.resource_scope, action=effect,
            )

        with ExitStack() as leases:
            prepared: list[Any] = []
            for parameter, value in zip(contract.parameters, values):
                if parameter.ownership == OwnershipMode.MOVE:
                    prepared.append(value.move())
                elif parameter.ownership == OwnershipMode.BORROW_SHARED:
                    prepared.append(leases.enter_context(value.borrow(mutable=False)))
                elif parameter.ownership == OwnershipMode.BORROW_EXCLUSIVE:
                    prepared.append(leases.enter_context(value.borrow(mutable=True)))
                else:
                    prepared.append(value)
            result = registered.implementation(*prepared)
            if contract.result_type is not None and not isinstance(result, contract.result_type):
                raise DynamicCallError("dynamic implementation returned a value outside its registered result type")
            return result

    def describe(self) -> tuple[DynamicFunctionContract, ...]:
        return tuple(self._calls[key].contract for key in sorted(self._calls))
