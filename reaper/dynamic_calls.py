"""Explicit dynamic-call registry with signature, ownership and capability gates."""
from __future__ import annotations

import hashlib
import json
from dataclasses import dataclass
from enum import Enum
from typing import Any, Callable, Mapping, Sequence

from .capabilities import CapabilityAuthority, CapabilityDenied, CapabilityToken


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
        if not 1 <= max_entries <= 65_536:
            raise ValueError("max_entries must be in 1..65536")
        self.max_entries = max_entries
        self._calls: dict[str, _RegisteredCall] = {}

    @staticmethod
    def signature_id(symbol, parameters, result_name, effects, resource_scope):
        payload = {
            "symbol": symbol,
            "parameters": [
                {
                    "name": item.name,
                    "type": getattr(item.accepted_type, "__name__", repr(item.accepted_type)),
                    "ownership": item.ownership.value,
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
        names = [item.name for item in parameters]
        if len(names) != len(set(names)) or any(not name for name in names):
            raise DynamicCallError("parameter names must be unique and non-empty")
        normalized_effects = tuple(sorted(set(effects)))
        signature = self.signature_id(
            symbol, parameters,
            getattr(result_type, "__name__", repr(result_type)),
            normalized_effects, resource_scope,
        )
        if symbol in self._calls:
            raise DynamicCallError(f"dynamic symbol '{symbol}' is already registered")
        if len(self._calls) >= self.max_entries:
            raise DynamicCallError("dynamic call registry capacity exhausted")
        contract = DynamicFunctionContract(
            symbol, signature, tuple(parameters), result_type,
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
        prepared: list[Any] = []
        for parameter, value in zip(contract.parameters, arguments):
            parameter.validate(value)
            if parameter.ownership == OwnershipMode.MOVE:
                mover = getattr(value, "move", None)
                if not callable(mover):
                    raise DynamicCallError(f"argument '{parameter.name}' is not movable")
                try:
                    value = mover()
                except Exception as error:
                    raise DynamicCallError(f"argument '{parameter.name}' could not be moved") from error
            prepared.append(value)
        granted = grants or {}
        for effect in contract.effects:
            token = granted.get(effect)
            if authority is None or token is None:
                raise CapabilityDenied(f"effect '{effect}' is declared but no host grant was supplied")
            authority.verify(token, principal=principal, resource=contract.resource_scope, action=effect)
        result = registered.implementation(*prepared)
        if contract.result_type is not None and not isinstance(result, contract.result_type):
            raise DynamicCallError("dynamic implementation returned a value outside its registered result type")
        return result

    def describe(self) -> tuple[DynamicFunctionContract, ...]:
        return tuple(self._calls[key].contract for key in sorted(self._calls))
