"""LLVM IR backend. RIL owns the source semantics; LLVM handles target codegen and ABI."""
from __future__ import annotations

import platform

from .model import Function, Module


def default_triple() -> str:
    machine = platform.machine().lower()
    system = platform.system().lower()
    arch = {
        "x86_64": "x86_64",
        "amd64": "x86_64",
        "aarch64": "aarch64",
        "arm64": "aarch64",
        "i386": "i386",
        "i686": "i686",
    }.get(machine, machine)
    if system == "linux":
        return f"{arch}-unknown-linux-gnu"
    if system == "darwin":
        return f"{arch}-apple-darwin"
    if system == "windows":
        return f"{arch}-pc-windows-msvc"
    return f"{arch}-unknown-unknown"


def emit_llvm(module: Module, target_triple: str | None = None) -> str:
    triple = target_triple or default_triple()
    out = [f"; Reaper Instruction Language module: {module.name}", f'target triple = "{triple}"', ""]
    signatures = {fn.name: fn for fn in module.functions}
    for fn in module.functions:
        params = ", ".join(f"{p.type_name} %{p.name}" for p in fn.parameters)
        if fn.external:
            out.append(f"declare {fn.return_type} @{fn.name}({', '.join(p.type_name for p in fn.parameters)})")
            continue
        out.append(f"define {fn.return_type} @{fn.name}({params}) {{")
        types = {f"%{p.name}": p.type_name for p in fn.parameters}
        constants: dict[str, str] = {}
        for block in fn.blocks:
            out.append(f"{block.name}:")
            for ins in block.instructions:
                rendered = _emit_instruction(ins, types, constants, signatures, fn)
                if rendered:
                    out.append(f"  {rendered}")
                if ins.result is not None:
                    types[ins.result] = _result_type(ins, types, signatures)
        out.append("}")
        out.append("")
    return "\n".join(out).rstrip() + "\n"


def _operand(value: str, constants: dict[str, str]) -> str:
    return constants.get(value, value)


def _result_type(ins, types: dict[str, str], signatures: dict[str, Function]) -> str:
    op, args = ins.opcode, ins.args
    if op == "const":
        return args[0]
    if op == "alloca" or op == "gep":
        return "ptr"
    if op == "load":
        return args[0]
    if op == "icmp":
        return "i1"
    if op in {"zext", "sext", "trunc"}:
        return args[0]
    if op == "call":
        return args[0]
    if op in {"add", "sub", "mul", "udiv", "sdiv", "urem", "srem", "and", "or", "xor", "shl", "lshr", "ashr"}:
        return types[args[0]]
    raise RuntimeError(f"instruction {op} has no result type")


def _emit_instruction(ins, types: dict[str, str], constants: dict[str, str], signatures: dict[str, Function], fn: Function) -> str:
    op, a, result = ins.opcode, ins.args, ins.result
    if op == "const":
        ty, raw = a
        constants[result] = ("1" if raw == "true" else "0") if ty == "i1" and raw in {"true", "false"} else raw
        return ""
    if op == "alloca":
        bits = int(a[0][1:])
        align = max(1, bits // 8)
        return f"{result} = alloca {a[0]}, align {align}"
    if op == "load":
        ty, ptr = a
        align = max(1, int(ty[1:]) // 8)
        return f"{result} = load {ty}, ptr {_operand(ptr, constants)}, align {align}"
    if op == "store":
        ty, value, ptr = a
        align = max(1, int(ty[1:]) // 8)
        return f"store {ty} {_operand(value, constants)}, ptr {_operand(ptr, constants)}, align {align}"
    if op == "gep":
        ty, base, offset = a
        return f"{result} = getelementptr {ty}, ptr {_operand(base, constants)}, {types[offset]} {_operand(offset, constants)}"
    if op == "icmp":
        pred, left, right = a
        return f"{result} = icmp {pred} {types[left]} {_operand(left, constants)}, {_operand(right, constants)}"
    if op in {"zext", "sext", "trunc"}:
        target_ty, value = a
        return f"{result} = {op} {types[value]} {_operand(value, constants)} to {target_ty}"
    if op == "call":
        return_ty, name, *operands = a
        args_text = ", ".join(f"{types[value]} {_operand(value, constants)}" for value in operands)
        call = f"call {return_ty} @{name}({args_text})"
        return f"{result} = {call}" if result else call
    if op in {"add", "sub", "mul", "udiv", "sdiv", "urem", "srem", "and", "or", "xor", "shl", "lshr", "ashr"}:
        left, right = a
        return f"{result} = {op} {types[left]} {_operand(left, constants)}, {_operand(right, constants)}"
    if op == "br":
        return f"br label %{a[0]}"
    if op == "cbr":
        cond, yes, no = a
        return f"br i1 {_operand(cond, constants)}, label %{yes}, label %{no}"
    if op == "ret":
        if a[0] == "void":
            return "ret void"
        return f"ret {fn.return_type} {_operand(a[0], constants)}"
    if op == "unreachable":
        return "unreachable"
    raise RuntimeError(f"unhandled instruction: {op}")
