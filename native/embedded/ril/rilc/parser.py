"""Parser for the line-oriented RIL v0.1 source format."""
from __future__ import annotations

import re
from pathlib import Path

from .errors import RILError
from .model import BasicBlock, Function, Instruction, Module, Parameter

IDENT = r"[A-Za-z_][A-Za-z0-9_]*"
VALUE = r"%[A-Za-z_][A-Za-z0-9_]*"
TYPE = r"(?:void|i(?:1|8|16|32|64|128)|ptr)"
FN = re.compile(rf"(extern\s+)?fn\s+({IDENT})\((.*)\)\s*->\s*({TYPE})\s*(\{{)?$")
PARAM = re.compile(rf"({IDENT})\s*:\s*({TYPE})$")
ASSIGN = re.compile(rf"({VALUE})\s*=\s*(.+)$")


def split_args(text: str) -> list[str]:
    if not text.strip():
        return []
    parts, start, depth = [], 0, 0
    for index, char in enumerate(text):
        if char == "(":
            depth += 1
        elif char == ")":
            depth -= 1
            if depth < 0:
                raise ValueError("unbalanced ')' in operand list")
        elif char == "," and depth == 0:
            parts.append(text[start:index].strip())
            start = index + 1
    if depth:
        raise ValueError("unbalanced '(' in operand list")
    parts.append(text[start:].strip())
    return parts


def parse_text(source: str, source_path: str = "<memory>") -> Module:
    module_name = Path(source_path).stem or "anonymous"
    functions: list[Function] = []
    current_fn = None
    current_block = None
    saw_module = False

    def fail(message: str, line: int) -> RILError:
        return RILError(message, path=source_path, line=line)

    for line_no, raw in enumerate(source.splitlines(), 1):
        line = raw.split("#", 1)[0].strip()
        if not line:
            continue
        if current_fn is None:
            if line.startswith("module "):
                match = re.fullmatch(rf"module\s+({IDENT})", line)
                if not match or saw_module:
                    raise fail("invalid or duplicate module declaration", line_no)
                module_name, saw_module = match.group(1), True
                continue
            match = FN.fullmatch(line)
            if not match:
                raise fail("expected function declaration: 'fn name(args) -> type {'", line_no)
            external, name, raw_params, return_type, brace = match.groups()
            if bool(external) == bool(brace):
                raise fail("external declarations have no body; definitions must end with '{'", line_no)
            params = []
            try:
                for item in split_args(raw_params):
                    if not item:
                        continue
                    parsed = PARAM.fullmatch(item)
                    if not parsed:
                        raise ValueError(f"invalid parameter '{item}'; expected name: type")
                    params.append(Parameter(*parsed.groups()))
            except ValueError as exc:
                raise fail(str(exc), line_no) from exc
            if len({item.name for item in params}) != len(params):
                raise fail("duplicate parameter name", line_no)
            current_fn = Function(name, params, return_type, [], bool(external), line_no)
            if external:
                functions.append(current_fn)
                current_fn = None
            continue

        if line == "}":
            if current_block is None:
                raise fail("function body must contain at least one basic block", line_no)
            current_fn.blocks.append(current_block)
            functions.append(current_fn)
            current_fn = current_block = None
            continue

        label = re.fullmatch(rf"({IDENT}):", line)
        if label:
            if current_block is not None:
                current_fn.blocks.append(current_block)
            current_block = BasicBlock(label.group(1), [], line_no)
            continue
        if current_block is None:
            raise fail("instruction must be inside a labeled basic block", line_no)

        match = ASSIGN.fullmatch(line)
        result, body = match.groups() if match else (None, line)
        try:
            ins = parse_instruction(body, result, line_no)
        except ValueError as exc:
            raise fail(str(exc), line_no) from exc
        current_block.instructions.append(ins)

    if current_fn is not None:
        raise fail("unterminated function; expected '}'", len(source.splitlines()) or 1)
    if not functions:
        raise RILError("module contains no functions", path=source_path)
    if len({fn.name for fn in functions}) != len(functions):
        raise RILError("duplicate function name", path=source_path)
    return Module(module_name, functions, source_path)


def parse_instruction(body: str, result: str | None, line: int) -> Instruction:
    def require(op: str) -> None:
        if result is None:
            raise ValueError(f"'{op}' must assign a result")

    def forbid(op: str) -> None:
        if result is not None:
            raise ValueError(f"'{op}' does not produce a result")

    patterns = [
        ("const", rf"const\s+({TYPE})\s+(-?(?:0x[0-9A-Fa-f]+|[0-9]+)|true|false)", True),
        ("alloca", r"alloca\s+(i(?:1|8|16|32|64|128))", True),
        ("load", rf"load\s+({TYPE})\s*,\s*({VALUE})", True),
        ("store", rf"store\s+({TYPE})\s+({VALUE})\s*,\s*({VALUE})", False),
        ("gep", rf"gep\s+(i(?:1|8|16|32|64|128))\s*,\s*({VALUE})\s*,\s*({VALUE})", True),
        ("icmp", rf"icmp\s+(eq|ne|ugt|uge|ult|ule|sgt|sge|slt|sle)\s+({VALUE})\s*,\s*({VALUE})", True),
        ("call", rf"call\s+({TYPE})\s+@({IDENT})\((.*)\)", None),
        ("br", rf"br\s+({IDENT})", False),
        ("cbr", rf"cbr\s+({VALUE})\s*,\s*({IDENT})\s*,\s*({IDENT})", False),
    ]
    if body == "ret void":
        forbid("ret")
        return Instruction("ret", None, ("void",), line)
    if body.startswith("ret "):
        forbid("ret")
        match = re.fullmatch(rf"ret\s+({VALUE})", body)
        if not match:
            raise ValueError("expected 'ret %value' or 'ret void'")
        return Instruction("ret", None, match.groups(), line)
    if body == "unreachable":
        forbid("unreachable")
        return Instruction("unreachable", None, (), line)

    for opcode, pattern, has_result in patterns:
        match = re.fullmatch(pattern, body)
        if not match:
            continue
        if has_result is True:
            require(opcode)
        elif has_result is False:
            forbid(opcode)
        args = match.groups()
        if opcode == "call":
            args = (args[0], args[1], *split_args(args[2]))
        return Instruction(opcode, result, args, line)

    match = re.fullmatch(r"(add|sub|mul|udiv|sdiv|urem|srem|and|or|xor|shl|lshr|ashr)\s+(" + VALUE + r")\s*,\s*(" + VALUE + r")", body)
    if match:
        require(match.group(1))
        return Instruction(match.group(1), result, match.groups()[1:], line)
    match = re.fullmatch(r"(zext|sext|trunc)\s+(" + TYPE + r")\s+(" + VALUE + r")", body)
    if match:
        require(match.group(1))
        return Instruction(match.group(1), result, match.groups()[1:], line)
    raise ValueError(f"unknown instruction '{body.split()[0]}'")


def parse_file(path: str | Path) -> Module:
    file_path = Path(path)
    try:
        source = file_path.read_text(encoding="utf-8")
    except OSError as exc:
        raise RILError(str(exc), path=str(file_path)) from exc
    return parse_text(source, str(file_path))
