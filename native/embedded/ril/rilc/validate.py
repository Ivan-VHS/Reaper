"""Type checking and structural validation for RIL modules."""
from __future__ import annotations

import re

from .errors import RILError
from .model import Function, Instruction, Module

INT_TYPES = {f"i{n}" for n in (1, 8, 16, 32, 64, 128)}
ARITH = {"add", "sub", "mul", "udiv", "sdiv", "urem", "srem", "and", "or", "xor", "shl", "lshr", "ashr"}
ALLOWED = INT_TYPES | {"ptr", "void"}


def validate_module(module: Module) -> None:
    signatures = {}
    for fn in module.functions:
        if fn.name in signatures:
            raise RILError(f"duplicate function '{fn.name}'", path=module.source_path, line=fn.line)
        signatures[fn.name] = ([p.type_name for p in fn.parameters], fn.return_type)
    for fn in module.functions:
        validate_function(module, fn, signatures)


def validate_function(module: Module, fn: Function, signatures) -> None:
    if not re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", fn.name):
        raise RILError(f"invalid function name '{fn.name}'", path=module.source_path, line=fn.line)
    if fn.return_type not in ALLOWED:
        raise RILError(f"unsupported return type '{fn.return_type}'", path=module.source_path, line=fn.line)
    for param in fn.parameters:
        if param.type_name not in ALLOWED - {"void"}:
            raise RILError(f"unsupported parameter type '{param.type_name}'", path=module.source_path, line=fn.line)
    if fn.external:
        return
    values = {f"%{p.name}": p.type_name for p in fn.parameters}
    blocks = {block.name for block in fn.blocks}
    if len(blocks) != len(fn.blocks):
        raise RILError(f"function '{fn.name}' has duplicate block labels", path=module.source_path, line=fn.line)
    if not fn.blocks or fn.blocks[0].name != "entry":
        raise RILError(f"function '{fn.name}' must begin with an 'entry:' block", path=module.source_path, line=fn.line)
    for block in fn.blocks:
        if not block.instructions:
            raise RILError(f"empty basic block '{block.name}'", path=module.source_path, line=block.line)
        terminated = False
        for ins in block.instructions:
            if terminated:
                fail(module, ins, "instruction appears after a block terminator")
            check_instruction(module, fn, ins, values, signatures, blocks)
            terminated = ins.opcode in {"br", "cbr", "ret", "unreachable"}
        if not terminated:
            raise RILError(f"basic block '{block.name}' has no terminator", path=module.source_path, line=block.line)


def fail(module: Module, ins: Instruction, message: str) -> None:
    raise RILError(message, path=module.source_path, line=ins.line)


def value_type(module: Module, ins: Instruction, operand: str, values: dict[str, str]) -> str:
    if operand not in values:
        fail(module, ins, f"use of undefined value '{operand}' (values must be defined before use)")
    return values[operand]


def define(module: Module, ins: Instruction, values: dict[str, str], type_name: str) -> None:
    if ins.result is None:
        fail(module, ins, f"instruction '{ins.opcode}' must assign a result")
    if ins.result in values:
        fail(module, ins, f"value '{ins.result}' is already defined")
    values[ins.result] = type_name


def check_instruction(module: Module, fn: Function, ins: Instruction, values, signatures, blocks) -> None:
    op, args = ins.opcode, ins.args
    if op == "const":
        ty, raw = args
        if ty not in INT_TYPES:
            fail(module, ins, f"const does not support type '{ty}'")
        if ty == "i1" and raw not in {"true", "false", "0", "1"}:
            fail(module, ins, "i1 constant must be true, false, 0 or 1")
        if raw not in {"true", "false"}:
            number = int(raw, 0) if raw.lower().startswith("0x") else int(raw, 10)
            bits = int(ty[1:])
            if number < -(1 << (bits - 1)) or number > (1 << bits) - 1:
                fail(module, ins, f"constant {number} does not fit in {ty}")
        define(module, ins, values, ty)
        return
    if op == "alloca":
        if args[0] not in INT_TYPES:
            fail(module, ins, f"alloca does not support type '{args[0]}'")
        define(module, ins, values, "ptr")
        return
    if op == "load":
        ty, ptr = args
        if ty not in INT_TYPES:
            fail(module, ins, f"load does not support type '{ty}'")
        if value_type(module, ins, ptr, values) != "ptr":
            fail(module, ins, "load address must have type ptr")
        define(module, ins, values, ty)
        return
    if op == "store":
        ty, value, ptr = args
        if value_type(module, ins, value, values) != ty:
            fail(module, ins, f"store value must have type {ty}")
        if value_type(module, ins, ptr, values) != "ptr":
            fail(module, ins, "store address must have type ptr")
        return
    if op == "gep":
        _, base, offset = args
        if value_type(module, ins, base, values) != "ptr":
            fail(module, ins, "gep base must have type ptr")
        if value_type(module, ins, offset, values) not in INT_TYPES - {"i1"}:
            fail(module, ins, "gep index must be an integer wider than i1")
        define(module, ins, values, "ptr")
        return
    if op in ARITH:
        left = value_type(module, ins, args[0], values)
        right = value_type(module, ins, args[1], values)
        if left != right or left not in INT_TYPES - {"i1"}:
            fail(module, ins, f"{op} operands must have the same integer type wider than i1")
        define(module, ins, values, left)
        return
    if op == "icmp":
        _, left, right = args
        left_ty = value_type(module, ins, left, values)
        if value_type(module, ins, right, values) != left_ty or left_ty not in INT_TYPES:
            fail(module, ins, "icmp operands must have the same integer type")
        define(module, ins, values, "i1")
        return
    if op in {"zext", "sext", "trunc"}:
        target, value = args
        source = value_type(module, ins, value, values)
        if source not in INT_TYPES or target not in INT_TYPES:
            fail(module, ins, f"{op} requires integer source and destination types")
        if op == "trunc" and int(target[1:]) >= int(source[1:]):
            fail(module, ins, "trunc destination must be narrower than its source")
        if op in {"zext", "sext"} and int(target[1:]) <= int(source[1:]):
            fail(module, ins, f"{op} destination must be wider than its source")
        define(module, ins, values, target)
        return
    if op == "call":
        return_ty, name, *operands = args
        if name not in signatures:
            fail(module, ins, f"call to undeclared function '@{name}'")
        params, declared_return = signatures[name]
        if return_ty != declared_return:
            fail(module, ins, f"call return type does not match declaration of '@{name}'")
        if len(operands) != len(params):
            fail(module, ins, f"call to '@{name}' has {len(operands)} arguments; expected {len(params)}")
        for operand, expected in zip(operands, params):
            if value_type(module, ins, operand, values) != expected:
                fail(module, ins, f"call argument type mismatch for '@{name}': expected {expected}")
        if return_ty == "void":
            if ins.result is not None:
                fail(module, ins, "void call cannot assign a result")
        else:
            define(module, ins, values, return_ty)
        return
    if op == "br":
        if args[0] not in blocks:
            fail(module, ins, f"branch to unknown block '{args[0]}'")
        return
    if op == "cbr":
        cond, yes, no = args
        if value_type(module, ins, cond, values) != "i1":
            fail(module, ins, "cbr condition must have type i1")
        for target in (yes, no):
            if target not in blocks:
                fail(module, ins, f"branch to unknown block '{target}'")
        return
    if op == "ret":
        if args[0] == "void":
            if fn.return_type != "void":
                fail(module, ins, f"function returns {fn.return_type}, but ret void was used")
        elif value_type(module, ins, args[0], values) != fn.return_type:
            fail(module, ins, f"return type mismatch: function returns {fn.return_type}, value is {value_type(module, ins, args[0], values)}")
        return
    if op == "unreachable":
        return
    fail(module, ins, f"unsupported instruction '{op}'")
