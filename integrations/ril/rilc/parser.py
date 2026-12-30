"""Parser for the deliberately small, line-oriented RIL v0.1 language."""
from __future__ import annotations

import re
from pathlib import Path

from .errors import RILError
from .model import BasicBlock, Function, Instruction, Module, Parameter

_IDENT = r"[A-Za-z_][A-Za-z0-9_]*"
_VALUE = r"%[A-Za-z_][A-Za-z0-9_]*"
_TYPE = r"(?:void|i(?:1|8|16|32|64|128)|ptr)"
_MODULE_RE = re.compile(rf"module\s+({_IDENT})$")
_FN_RE = re.compile(rf"(extern\s+)?fn\s+({_IDENT})\((.*)\)\s*->\s*({_TYPE})\s*(\{{)?$")
_PARAM_RE = re.compile(rf"({_IDENT})\s*:\s*({_TYPE})$")
_LABEL_RE = re.compile(rf"({_IDENT}):$")
_ASSIGN_RE = re.compile(rf"({_VALUE})\s*=\s*(.+)$")


def _split_args(text: str) -> list[str]:
    """Split comma-separated operands; nested call parentheses are supported."""
    if not text.strip():
        return []
    parts: list[str] = []
    depth = 0
    start = 0
    for i, char in enumerate(text):
        if char == "(":
            depth += 1
        elif char == ")":
            depth -= 1
            if depth < 0:
                raise ValueError("unbalanced ')' in operand list")
        elif char == "," and depth == 0:
            parts.append(text[start:i].strip())
            start = i + 1
    if depth != 0:
        raise ValueError("unbalanced '(' in operand list")
    parts.append(text[start:].strip())
    return parts


def parse_text(source: str, source_path: str = "<memory>") -> Module:
    lines = source.splitlines()
    module_name = Path(source_path).stem or "anonymous"
    functions: list[Function] = []
    current_fn: Function | None = None
    current_block: BasicBlock | None = None
    saw_module = False
    in_function = False

    def fail(message: str, line_no: int) -> RILError:
        return RILError(message, path=source_path, line=line_no)

    for line_no, raw in enumerate(lines, start=1):
        # Strip comments while preserving '#' inside no string literals (RIL v0.1 has none).
        line = raw.split("#", 1)[0].strip()
        if not line:
            continue

        if current_fn is None:
            if line.startswith("module "):
                match = _MODULE_RE.fullmatch(line)
                if not match:
                    raise fail("invalid module declaration; expected 'module name'", line_no)
                if saw_module:
                    raise fail("module may be declared only once", line_no)
                module_name = match.group(1)
                saw_module = True
                continue

            match = _FN_RE.fullmatch(line)
            if not match:
                raise fail("expected function declaration: 'fn name(args) -> type {'", line_no)
            external, name, params_text, return_type, has_brace = match.groups()
            if not external and not has_brace:
                raise fail("function body must start with '{' on the declaration line", line_no)
            if external and has_brace:
                raise fail("external function cannot have a body", line_no)
            params: list[Parameter] = []
            try:
                for item in _split_args(params_text):
                    if not item:
                        continue
                    p_match = _PARAM_RE.fullmatch(item)
                    if not p_match:
                        raise ValueError(f"invalid parameter '{item}'; expected name: type")
                    params.append(Parameter(p_match.group(1), p_match.group(2)))
            except ValueError as exc:
                raise fail(str(exc), line_no) from exc
            if len({p.name for p in params}) != len(params):
                raise fail("duplicate parameter name", line_no)
            current_fn = Function(name, params, return_type, [], bool(external), line_no)
            if external:
                functions.append(current_fn)
                current_fn = None
            else:
                in_function = True
            continue

        # Function body.
        if line == "}":
            if current_block is None:
                raise fail("function body must contain at least one basic block", line_no)
            current_fn.blocks.append(current_block)
            functions.append(current_fn)
            current_fn = None
            current_block = None
            in_function = False
            continue

        label_match = _LABEL_RE.fullmatch(line)
        if label_match:
            if current_block is not None:
                current_fn.blocks.append(current_block)
            current_block = BasicBlock(label_match.group(1), [], line_no)
            continue

        if current_block is None:
            raise fail("instruction must be inside a labeled basic block (for example 'entry:')", line_no)

        assign_match = _ASSIGN_RE.fullmatch(line)
        result = None
        body = line
        if assign_match:
            result, body = assign_match.groups()

        try:
            instruction = _parse_instruction(body, result, line_no)
        except ValueError as exc:
            raise fail(str(exc), line_no) from exc
        current_block.instructions.append(instruction)

    if current_fn is not None or in_function:
        raise fail("unterminated function; expected '}'", len(lines) or 1)
    if not functions:
        raise RILError("module contains no functions", path=source_path)
    names = [fn.name for fn in functions]
    if len(names) != len(set(names)):
        raise RILError("duplicate function name", path=source_path)
    return Module(module_name, functions, source_path)


def _parse_instruction(body: str, result: str | None, line_no: int) -> Instruction:
    def need_result(op: str) -> None:
        if result is None:
            raise ValueError(f"'{op}' must assign a result")

    def no_result(op: str) -> None:
        if result is not None:
            raise ValueError(f"'{op}' does not produce a result")

    if body.startswith("const "):
        need_result("const")
        m = re.fullmatch(rf"const\s+({_TYPE})\s+(-?(?:0x[0-9A-Fa-f]+|[0-9]+)|true|false)", body)
        if not m:
            raise ValueError("expected 'const iN integer' or 'const i1 true|false'")
        return Instruction("const", result, m.groups(), line_no)

    if body.startswith("alloca "):
        need_result("alloca")
        m = re.fullmatch(rf"alloca\s+(i(?:1|8|16|32|64|128))", body)
        if not m:
            raise ValueError("expected 'alloca iN'")
        return Instruction("alloca", result, (m.group(1),), line_no)

    if body.startswith("load "):
        need_result("load")
        m = re.fullmatch(rf"load\s+({_TYPE})\s*,\s*({_VALUE})", body)
        if not m:
            raise ValueError("expected 'load iN, %pointer'")
        return Instruction("load", result, m.groups(), line_no)

    if body.startswith("store "):
        no_result("store")
        m = re.fullmatch(rf"store\s+({_TYPE})\s+({_VALUE})\s*,\s*({_VALUE})", body)
        if not m:
            raise ValueError("expected 'store iN %value, %pointer'")
        return Instruction("store", None, m.groups(), line_no)

    if body.startswith("gep "):
        need_result("gep")
        m = re.fullmatch(rf"gep\s+(i(?:1|8|16|32|64|128))\s*,\s*({_VALUE})\s*,\s*({_VALUE})", body)
        if not m:
            raise ValueError("expected 'gep iN, %base, %index'")
        return Instruction("gep", result, m.groups(), line_no)

    if body.startswith("icmp "):
        need_result("icmp")
        m = re.fullmatch(rf"icmp\s+(eq|ne|ugt|uge|ult|ule|sgt|sge|slt|sle)\s+({_VALUE})\s*,\s*({_VALUE})", body)
        if not m:
            raise ValueError("expected 'icmp predicate %left, %right'")
        return Instruction("icmp", result, m.groups(), line_no)

    if body.startswith("call "):
        m = re.fullmatch(rf"call\s+({_TYPE})\s+@({_IDENT})\((.*)\)", body)
        if not m:
            raise ValueError("expected 'call type @function(%arg, ...)' ")
        return Instruction("call", result, (m.group(1), m.group(2), *_split_args(m.group(3))), line_no)

    if body.startswith("br "):
        no_result("br")
        m = re.fullmatch(rf"br\s+({_IDENT})", body)
        if not m:
            raise ValueError("expected 'br label_name'")
        return Instruction("br", None, m.groups(), line_no)

    if body.startswith("cbr "):
        no_result("cbr")
        m = re.fullmatch(rf"cbr\s+({_VALUE})\s*,\s*({_IDENT})\s*,\s*({_IDENT})", body)
        if not m:
            raise ValueError("expected 'cbr %condition, true_block, false_block'")
        return Instruction("cbr", None, m.groups(), line_no)

    if body == "ret void":
        no_result("ret")
        return Instruction("ret", None, ("void",), line_no)
    if body.startswith("ret "):
        no_result("ret")
        m = re.fullmatch(rf"ret\s+({_VALUE})", body)
        if not m:
            raise ValueError("expected 'ret %value' or 'ret void'")
        return Instruction("ret", None, m.groups(), line_no)

    if body == "unreachable":
        no_result("unreachable")
        return Instruction("unreachable", None, (), line_no)

    m = re.fullmatch(rf"(add|sub|mul|udiv|sdiv|urem|srem|and|or|xor|shl|lshr|ashr)\s+({_VALUE})\s*,\s*({_VALUE})", body)
    if m:
        need_result(m.group(1))
        return Instruction(m.group(1), result, m.groups()[1:], line_no)

    m = re.fullmatch(rf"(zext|sext|trunc)\s+({_TYPE})\s+({_VALUE})", body)
    if m:
        need_result(m.group(1))
        return Instruction(m.group(1), result, m.groups()[1:], line_no)

    raise ValueError(f"unknown instruction '{body.split()[0]}'")


def parse_file(path: str | Path) -> Module:
    file_path = Path(path)
    try:
        source = file_path.read_text(encoding="utf-8")
    except OSError as exc:
        raise RILError(str(exc), path=str(file_path)) from exc
    return parse_text(source, str(file_path))
