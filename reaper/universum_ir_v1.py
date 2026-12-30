"""Universum IR v1 adapter for the initial scalar/CFG reference profile.

This module does not implement the full Universum IR operation registry. It
validates the portable scalar profile, normalizes the envelope internally, and
delegates execution to the already-verified VHS-IR v2 scalar engine.
"""
from __future__ import annotations

from collections.abc import Iterable, Mapping
from typing import Any

from .vhs_ir_v2 import (
    ExecutionResult,
    VerificationReport,
    VHSIRDiagnostic,
    VHSIRExecutionError,
    execute_module as _execute_vhs,
    verify_module as _verify_vhs,
)

SCHEMA_ID = "universum.ir.v1"
SCHEMA_VERSION = "1.0.0"
_SUPPORTED_OPCODES = {"const.int", "const.bool", "value.copy", "arith.add.checked"}
_SUPPORTED_TERMINATORS = {"return", "branch", "conditional_branch", "unreachable"}
_SUPPORTED_TYPE_KINDS = {"integer", "boolean", "unit"}


class UniversumIRDiagnostic(ValueError):
    """Stable Universum IR verification diagnostic."""

    def __init__(self, code: str, message: str):
        super().__init__(message)
        self.code = code
        self.message = message


class UniversumIRExecutionError(RuntimeError):
    """Stable Universum IR scalar execution diagnostic."""

    def __init__(self, code: str, message: str):
        super().__init__(message)
        self.code = code
        self.message = message


def _fail(code: str, message: str) -> None:
    raise UniversumIRDiagnostic(code, message)


def _normalize_for_scalar_vm(module: Mapping[str, Any]) -> dict[str, Any]:
    if not isinstance(module, Mapping):
        _fail("UNIV-IR-E0001", "module must be an object")
    if module.get("schema") != SCHEMA_ID or module.get("version") != SCHEMA_VERSION:
        _fail("UNIV-IR-E0005", "unsupported Universum IR schema/version")

    semantic = module.get("semantic_profile")
    if not isinstance(semantic, Mapping):
        _fail("UNIV-IR-E0100", "semantic_profile must be an object")
    required_semantics = {
        "evaluation_order": "left-to-right",
        "integer_overflow": "checked",
        "floating_point": "ieee-754-strict",
        "null_model": "option-result",
        "exception_model": "mixed",
        "allocation_model": "value",
        "concurrency_model": "single-threaded",
        "string_model": "utf8",
        "dynamic_dispatch": "static",
    }
    if set(semantic) != set(required_semantics):
        _fail("UNIV-IR-E0101", "scalar semantic_profile must contain the complete v1 field set")
    for key, expected in required_semantics.items():
        if semantic.get(key) != expected:
            _fail("UNIV-IR-E0101", f"scalar profile requires semantic_profile.{key}={expected}")

    target_policy = module.get("target_policy")
    expected_target_policy = {
        "mode": "portable",
        "permitted_triples": [],
        "required_features": [],
        "forbidden_features": [],
        "abi_binding": "late-bound",
    }
    if not isinstance(target_policy, Mapping) or set(target_policy) != set(expected_target_policy):
        _fail("UNIV-IR-E0102", "scalar target_policy must contain the complete portable v1 field set")
    for key, expected in expected_target_policy.items():
        if target_policy.get(key) != expected:
            _fail("UNIV-IR-E0103", f"scalar profile requires target_policy.{key}={expected}")
    if module.get("target_profile") is not None or module.get("target_profiles") not in (None, []):
        _fail("UNIV-IR-E0103", "portable scalar profile must not embed a target ABI")
    if module.get("layout_sets") not in (None, []):
        _fail("UNIV-IR-E0103", "scalar reference profile does not consume target layout sets")
    if module.get("extensions"):
        _fail("UNIV-IR-E0104", "unqualified extensions are not executable in the scalar profile")
    if module.get("requested_capabilities"):
        _fail("UNIV-IR-E0105", "initial scalar profile does not use host capabilities")

    runtime = module.get("runtime_profile")
    runtime_fields = {"execution_model", "memory_models", "exception_model", "concurrency_model"}
    if not isinstance(runtime, Mapping) or set(runtime) != runtime_fields:
        _fail("UNIV-IR-E0106", "runtime_profile must contain the complete v1 field set")
    if runtime.get("execution_model") != "reference-vm":
        _fail("UNIV-IR-E0106", "scalar profile requires the reference-vm execution model")
    if (runtime.get("memory_models") != ["value"]
            or runtime.get("concurrency_model") != "single-threaded"
            or runtime.get("exception_model") != semantic["exception_model"]):
        _fail("UNIV-IR-E0107", "scalar profile supports value memory, mixed exceptions and single-threaded execution only")

    effects = module.get("declared_effects", [])
    if not isinstance(effects, list) or any(effect != "panic" for effect in effects):
        _fail("UNIV-IR-E0108", "scalar profile supports only the panic effect")

    types = module.get("types")
    if not isinstance(types, list):
        _fail("UNIV-IR-E0109", "types must be an array")
    for record in types:
        if not isinstance(record, Mapping):
            _fail("UNIV-IR-E0110", "type records must be objects")
        if record.get("kind") not in _SUPPORTED_TYPE_KINDS:
            _fail("UNIV-IR-E0111", f"unsupported scalar-profile type kind: {record.get('kind')}")
        if record.get("ownership_model") != "value":
            _fail("UNIV-IR-E0112", "scalar profile requires value ownership")

    functions = module.get("functions")
    if not isinstance(functions, list):
        _fail("UNIV-IR-E0113", "functions must be an array")
    for function in functions:
        if not isinstance(function, Mapping) or function.get("memory_model") != "value":
            _fail("UNIV-IR-E0114", "scalar profile functions must use value memory")
        blocks = function.get("blocks")
        if not isinstance(blocks, list):
            _fail("UNIV-IR-E0115", "function blocks must be an array")
        for block in blocks:
            if not isinstance(block, Mapping):
                _fail("UNIV-IR-E0116", "basic blocks must be objects")
            terminator = block.get("terminator")
            if not isinstance(terminator, Mapping) or terminator.get("kind") not in _SUPPORTED_TERMINATORS:
                _fail("UNIV-IR-E0117", "unsupported scalar-profile terminator")
            instructions = block.get("instructions")
            if not isinstance(instructions, list):
                _fail("UNIV-IR-E0118", "block instructions must be an array")
            for instruction in instructions:
                if not isinstance(instruction, Mapping):
                    _fail("UNIV-IR-E0119", "instructions must be objects")
                opcode = instruction.get("opcode")
                if opcode not in _SUPPORTED_OPCODES:
                    _fail("UNIV-IR-E0120", f"opcode is not executable in scalar profile: {opcode}")
                for token_field in ("memory_token_in", "memory_token_out", "effect_token_in", "effect_token_out"):
                    if instruction.get(token_field) is not None:
                        _fail("UNIV-IR-E0121", f"{token_field} is not implemented by the scalar executor")

    normalized = dict(module)
    normalized["schema"] = "vhs.ir.v2"
    normalized["version"] = "2.0.0"
    return normalized


def _rebrand_verifier_error(error: VHSIRDiagnostic) -> UniversumIRDiagnostic:
    code = error.code.replace("VHS-IR-", "UNIV-IR-")
    return UniversumIRDiagnostic(code, error.message)


def _rebrand_execution_error(error: VHSIRExecutionError) -> UniversumIRExecutionError:
    code = error.code.replace("VHS-XR", "UNIV-XR")
    return UniversumIRExecutionError(code, error.message)


def verify_module(module: Mapping[str, Any]) -> VerificationReport:
    """Verify a Universum IR module against the initial scalar/CFG profile."""
    normalized = _normalize_for_scalar_vm(module)
    try:
        return _verify_vhs(normalized)
    except VHSIRDiagnostic as error:
        raise _rebrand_verifier_error(error) from error


def execute_module(
    module: Mapping[str, Any],
    *,
    entry_point: str | None = None,
    arguments: Iterable[Any] = (),
    host_capabilities: Iterable[str] = (),
    max_steps: int | None = None,
    timeout_ms: int | None = None,
) -> ExecutionResult:
    """Execute only the verified scalar/CFG subset of Universum IR."""
    normalized = _normalize_for_scalar_vm(module)
    try:
        return _execute_vhs(
            normalized,
            entry_point=entry_point,
            arguments=arguments,
            host_capabilities=host_capabilities,
            max_steps=max_steps,
            timeout_ms=timeout_ms,
        )
    except VHSIRDiagnostic as error:
        raise _rebrand_verifier_error(error) from error
    except VHSIRExecutionError as error:
        raise _rebrand_execution_error(error) from error


__all__ = [
    "SCHEMA_ID",
    "SCHEMA_VERSION",
    "UniversumIRDiagnostic",
    "UniversumIRExecutionError",
    "VerificationReport",
    "ExecutionResult",
    "verify_module",
    "execute_module",
]
