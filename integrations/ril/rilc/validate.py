"""Type checking and structural validation for RIL modules."""
from __future__ import annotations

import re

from .errors import RILError
from .model import Function, Instruction, Module

_INT_TYPES = {f"i{n}" for n in (1, 8, 16, 32, 64, 128)}
_ARITH = {"add", "sub", "mul", "udiv", "sdiv", "urem", "srem", "and", "or", "xor", "shl", "lshr", "ashr"}


def validate_module(module: Module) -> None:
    signatures = {fn.name: ([p.type_name for p in fn.parameters], fn.return_type) for fn in module.functions}
    for fn in module.functions:
        _validate_function(module, fn, signatures)


def _validate_function(module: Module, fn: Function, signatures: dict[str, tuple[list[str], str]]) -> None:
    if not re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", fn.name):
        raise RILError(f"invalid function name '{fn.name}'", path=module.source_path, line=fn.line)
    if fn.return_type not in _INT_TYPES | {"ptr", "void"}:
        raise RILError(f"unsupported return type '{fn.return_type}'", path=module.source_path, line=fn.line)
    for parameter in fn.parameters:
        if parameter.type_name not in _INT_TYPES | {"ptr"}:
            raise RILError(f"unsupported parameter type '{parameter.type_name}'", path=module.source_path, line=fn.line)
    if fn.external:
        return
    values: dict[str, str] = {f"%{p.name}": p.type_name for p in fn.parameters}
    blocks = {block.name for block in fn.blocks}
    if len(blocks) != len(fn.blocks):
        raise RILError(f"function '{fn.name}' has duplicate block labels", path=module.source_path, line=fn.line)
    if not fn.blocks or fn.blocks[0].name != "entry":
        raise RILError(f"function '{fn.name}' must begin with an 'entry:' block", path=module.source_path, line=fn.line)

    for block in fn.blocks:
        if not block.instructions:
            raise RILError(f"empty basic block '{block.name}'", path=module.source_path, line=block.line)
        terminated = False
        for index, ins in enumerate(block.instructions):
            if terminated:
                _fail(module, ins, "instruction appears after a block terminator")
            _check_instruction(module, fn, ins, values, signatures, blocks)
            if ins.opcode in {"br", "cbr", "ret", "unreachable"}:
                terminated = True
        if not terminated:
            raise RILError(f"basic block '{block.name}' has no terminator", path=module.source_path, line=block.line)


def _fail(module: Module, ins: Instruction, message: str) -> None:
    raise RILError(message, path=module.source_path, line=ins.line)


def _value_type(module: Module, ins: Instruction, operand: str, values: dict[str, str]) -> str:
    if operand not in values:
        _fail(module, ins, f"use of undefined value '{operand}' (values must be defined before use)")
    return values[operand]


def _define(module: Module, ins: Instruction, values: dict[str, str], type_name: str) -> None:
    assert ins.result is not None
    if ins.result in values:
        _fail(module, ins, f"value '{ins.result}' is already defined")
    values[ins.result] = type_name


def _check_instruction(module: Module, fn: Function, ins: Instruction, values: dict[str, str], signatures: dict[str, tuple[list[str], str]], blocks: set[str]) -> None:
    op, a = ins.opcode, ins.args
    if op == "const":
        ty, raw = a
        if ty not in _INT_TYPES:
            _fail(module, ins, f"const does not support type '{ty}'")
        if ty == "i1" and raw not in {"true", "false", "0", "1"}:
            _fail(module, ins, "i1 constant must be true, false, 0 or 1")
        if raw not in {"true", "false"}:
            numeric = int(raw, 0) if raw.lower().startswith("0x") else int(raw, 10)
            bits = int(ty[1:])
            low = -(1 << (bits - 1))
            high = (1 << bits) - 1
            if numeric < low or numeric > high:
                _fail(module, ins, f"constant {numeric} does not fit in {ty}")
        _define(module, ins, values, ty)
        return
    if op == "alloca":
        if a[0] not in _INT_TYPES:
            _fail(module, ins, f"alloca does not support type '{a[0]}'")
        _define(module, ins, values, "ptr")
        return
    if op == "load":
        ty, ptr = a
        if ty not in _INT_TYPES:
            _fail(module, ins, f"load does not support type '{ty}'")
        if _value_type(module, ins, ptr, values) != "ptr":
            _fail(module, ins, "load address must have type ptr")
        _define(module, ins, values, ty)
        return
    if op == "store":
        ty, value, ptr = a
        if _value_type(module, ins, value, values) != ty:
            _fail(module, ins, f"store value must have type {ty}")
        if _value_type(module, ins, ptr, values) != "ptr":
            _fail(module, ins, "store address must have type ptr")
        return
    if op == "gep":
        _, base, offset = a
        if _value_type(module, ins, base, values) != "ptr":
            _fail(module, ins, "gep base must have type ptr")
        if _value_type(module, ins, offset, values) not in _INT_TYPES - {"i1"}:
            _fail(module, ins, "gep index must be an integer wider than i1")
        _define(module, ins, values, "ptr")
        return
    if op in _ARITH:
        left_ty = _value_type(module, ins, a[0], values)
        right_ty = _value_type(module, ins, a[1], values)
        if left_ty != right_ty or left_ty not in _INT_TYPES - {"i1"}:
            _fail(module, ins, f"{op} operands must have the same integer type wider than i1")
        _define(module, ins, values, left_ty)
        return
    if op == "icmp":
        pred, left, right = a
        left_ty = _value_type(module, ins, left, values)
        if _value_type(module, ins, right, values) != left_ty or left_ty not in _INT_TYPES:
            _fail(module, ins, "icmp operands must have the same integer type")
        _define(module, ins, values, "i1")
        return
    if op in {"zext", "sext", "trunc"}:
        target_ty, value = a
        source_ty = _value_type(module, ins, value, values)
        if source_ty not in _INT_TYPES or target_ty not in _INT_TYPES:
            _fail(module, ins, f"{op} requires integer source and destination types")
        source_bits = int(source_ty[1:])
        target_bits = int(target_ty[1:])
        if op == "trunc" and target_bits >= source_bits:
            _fail(module, ins, "trunc destination must be narrower than its source")
        if op in {"zext", "sext"} and target_bits <= source_bits:
            _fail(module, ins, f"{op} destination must be wider than its source")
        _define(module, ins, values, target_ty)
        return
    if op == "call":
        return_ty, name, *operands = a
        if name not in signatures:
            _fail(module, ins, f"call to undeclared function '@{name}'")
        parameter_types, declared_return = signatures[name]
        if return_ty != declared_return:
            _fail(module, ins, f"call return type does not match declaration of '@{name}'")
        if len(operands) != len(parameter_types):
            _fail(module, ins, f"call to '@{name}' has {len(operands)} arguments; expected {len(parameter_types)}")
        for operand, expected in zip(operands, parameter_types):
            if _value_type(module, ins, operand, values) != expected:
                _fail(module, ins, f"call argument type mismatch for '@{name}': expected {expected}")
        if return_ty == "void":
            if ins.result is not None:
                _fail(module, ins, "void call cannot assign a result")
        else:
            if ins.result is None:
                _fail(module, ins, "non-void call must assign a result")
            _define(module, ins, values, return_ty)
        return
    if op == "br":
        if a[0] not in blocks:
            _fail(module, ins, f"branch to unknown block '{a[0]}'")
        return
    if op == "cbr":
        cond, yes, no = a
        if _value_type(module, ins, cond, values) != "i1":
            _fail(module, ins, "cbr condition must have type i1")
        for target in (yes, no):
            if target not in blocks:
                _fail(module, ins, f"branch to unknown block '{target}'")
        return
    if op == "ret":
        if a[0] == "void":
            if fn.return_type != "void":
                _fail(module, ins, f"function returns {fn.return_type}, but ret void was used")
        else:
            value_ty = _value_type(module, ins, a[0], values)
            if value_ty != fn.return_type:
                _fail(module, ins, f"return type mismatch: function returns {fn.return_type}, value is {value_ty}")
        return
    if op == "unreachable":
        return
    _fail(module, ins, f"internal validator: unsupported instruction '{op}'")
