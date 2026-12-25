"""A deliberately small, checked AOT backend for Reaper's scalar language core.

The reference interpreter remains authoritative for dynamic features.  This
backend compiles a documented, statically checked subset to portable C17 and
uses an installed C compiler for the final host executable.
"""
from __future__ import annotations

import hashlib
import json
import os
import platform
import shutil
import stat
import subprocess
import tempfile
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any

from .fixed_width import fixed_integer_fits, is_fixed_integer_type
from .parser import Node, parse
from .syntax_profiles import supported_source_extensions


class NativeCompileError(ValueError):
    """A source-located diagnostic from the native subset compiler."""


class NativeToolchainError(RuntimeError):
    """The requested host C compiler could not produce the native program."""


_I64 = "i64"
_BOOL = "bool"
_STRING = "string"
_FIXED_TYPES = {"i8", "u8", "i16", "u16", "i32", "u32", "u64"}
_C_TYPES = {
    "i64": "int64_t",
    "i8": "int8_t",
    "u8": "uint8_t",
    "i16": "int16_t",
    "u16": "uint16_t",
    "i32": "int32_t",
    "u32": "uint32_t",
    "u64": "uint64_t",
}
_C_MIN = {
    "i8": "INT8_MIN",
    "i16": "INT16_MIN",
    "i32": "INT32_MIN",
}
_C_MAX = {
    "i8": "INT8_MAX",
    "i16": "INT16_MAX",
    "i32": "INT32_MAX",
    "u8": "UINT8_MAX",
    "u16": "UINT16_MAX",
    "u32": "UINT32_MAX",
    "u64": "UINT64_MAX",
}


def _integer_literal_value(node: Node) -> int | None:
    """Return a signed integer value for an integer literal expression."""
    if node.kind == "literal" and type(node.value) is int:
        return node.value
    if node.kind == "unary" and node.value in {"-", "MINUS"}:
        children = node.children or []
        if len(children) == 1:
            value = _integer_literal_value(children[0])
            return -value if value is not None else None
    return None


def _fixed_integer_c_literal(value: int, type_name: str) -> str:
    """Render an in-range integer literal without relying on C overflow."""
    if not fixed_integer_fits(value, type_name):
        raise ValueError(f"integer literal is outside the {type_name} range")
    c_type = _C_TYPES[type_name]
    if type_name == "i64" and value == -(1 << 63):
        return "INT64_MIN"
    if type_name.startswith("u"):
        return f"(({c_type})UINT64_C({value}))"
    if value < 0:
        return f"(({c_type})(-INT64_C({-value})))"
    return f"(({c_type})INT64_C({value}))"


@dataclass(slots=True)
class Symbol:
    source_name: str
    c_name: str
    type_name: str
    mutable: bool


@dataclass(slots=True)
class Scope:
    parent: "Scope | None" = None
    symbols: dict[str, Symbol] = field(default_factory=dict)

    def find(self, name: str) -> Symbol | None:
        scope: Scope | None = self
        while scope is not None:
            found = scope.symbols.get(name)
            if found is not None:
                return found
            scope = scope.parent
        return None

    def define(self, symbol: Symbol) -> bool:
        if symbol.source_name in self.symbols:
            return False
        self.symbols[symbol.source_name] = symbol
        return True


@dataclass(slots=True)
class FunctionInfo:
    source_name: str
    c_name: str
    parameters: tuple[str, ...]
    node: Node


class NativeCompiler:
    """Compile the Reaper scalar subset into deterministic C17 source."""

    def __init__(self, filename: str = "<memory>", *, quiet: bool = False) -> None:
        self.filename = filename
        self.quiet = quiet
        self.global_scope = Scope()
        self.function_table: dict[str, FunctionInfo] = {}
        self.function_declarations: list[str] = []
        self.function_definitions: list[str] = []
        self.global_declarations: list[str] = []
        self.main_body: list[str] = []
        self._symbol_counter = 0
        self._function_counter = 0
        self._indent = 1
        self._inside_function = False
        self._current_function: str | None = None
        self._available_functions: set[str] = set()
        self._native_ir_values: list[Any] = []
        self._native_value_ids: dict[int, int] = {}
        self._owned_scopes: list[list[tuple[str, str]]] = []
        self._global_owned: list[tuple[str, str]] = []
        self._expression_preludes: list[list[str]] = []

    def _fail(self, node: Node | None, message: str) -> None:
        token = getattr(node, "token", None)
        line = getattr(token, "line", 1)
        column = getattr(token, "column", 1)
        raise NativeCompileError(
            f"{self.filename}:{line}:{column}: native compile error: {message}"
        )

    def _name(self, prefix: str) -> str:
        self._symbol_counter += 1
        return f"rpr_{prefix}_{self._symbol_counter}"

    @staticmethod
    def _children(node: Node) -> list[Node]:
        return node.children or []

    @staticmethod
    def _known_expression_type(node: Node, scope: Scope) -> str | None:
        if node.kind == "name":
            symbol = scope.find(str(node.value))
            return symbol.type_name if symbol is not None else None
        if node.kind == "literal":
            if isinstance(node.value, bool):
                return _BOOL
            if isinstance(node.value, int):
                return _I64
            if isinstance(node.value, str):
                return _STRING
        if node.kind == "unary" and len(node.children or []) == 1:
            child_type = NativeCompiler._known_expression_type((node.children or [])[0], scope)
            if node.value in {"-", "MINUS"}:
                return child_type if child_type == _I64 or child_type in {"i8", "i16", "i32"} else None
            if node.value in {"NOT", "not", "!"}:
                return _BOOL
        return None

    @staticmethod
    def _quote_c_string(value: str) -> str:
        # Octal escapes avoid the variable-length parsing rules of hexadecimal
        # escapes and preserve UTF-8 bytes independently of source characters.
        encoded = value.encode("utf-8")
        return '"' + "".join(f"\\{byte:03o}" for byte in encoded) + '"'

    def compile(self, program: Node) -> str:
        if program.kind != "program":
            self._fail(program, "expected a parsed program")
        self._owned_scopes = [[]]
        for statement in self._children(program):
            self._compile_top_level(statement)

        prototypes = "\n".join(self.function_declarations)
        functions = "\n\n".join(self.function_definitions)
        globals_text = "\n".join(self.global_declarations)
        main_text = "\n".join(self.main_body)
        global_cleanup = "\n".join(
            f"    rpr_{kind}_release({name});" for name, kind in reversed(self._global_owned)
        )
        from .native_ir import NativeIRModule, verify_native_ir
        from .native_runtime import render_native_runtime
        verify_native_ir(NativeIRModule(tuple(self._native_ir_values), self.filename))
        native_runtime_text = render_native_runtime()
        failure_report = (
            'if (!rpr_failed) fprintf(stderr, "reaper native runtime: %s\\n", message);'
            if not self.quiet else "(void)message;"
        )
        return f'''/* Generated by Reaper AOT. Do not edit this file by hand. */
#include <inttypes.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "reaper/compiler_runtime.h"

static uint64_t rpr_steps = 0;
static unsigned rpr_call_depth = 0;
static int rpr_failed = 0;

static inline int64_t rpr_fail(const char *message) {{
    {failure_report}
    rpr_failed = 1;
    return 0;
}}

static inline int rpr_tick(void) {{
    if (++rpr_steps > UINT64_C(1000000)) {{
        (void)rpr_fail("execution step limit exceeded");
        return 0;
    }}
    return !rpr_failed;
}}

static inline int rpr_truthy(int64_t value) {{ return value != 0; }}

static inline int64_t rpr_add(int64_t a, int64_t b) {{
    if ((b > 0 && a > INT64_MAX - b) || (b < 0 && a < INT64_MIN - b))
        return rpr_fail("signed integer overflow in addition");
    return a + b;
}}

static inline int64_t rpr_sub(int64_t a, int64_t b) {{
    if ((b < 0 && a > INT64_MAX + b) || (b > 0 && a < INT64_MIN + b))
        return rpr_fail("signed integer overflow in subtraction");
    return a - b;
}}

static inline int64_t rpr_mul(int64_t a, int64_t b) {{
    if (a == 0 || b == 0) return 0;
    if ((a == -1 && b == INT64_MIN) || (b == -1 && a == INT64_MIN))
        return rpr_fail("signed integer overflow in multiplication");
    if (a > 0) {{
        if ((b > 0 && a > INT64_MAX / b) || (b < 0 && b < INT64_MIN / a))
            return rpr_fail("signed integer overflow in multiplication");
    }} else {{
        if ((b > 0 && a < INT64_MIN / b) || (b < 0 && a < INT64_MAX / b))
            return rpr_fail("signed integer overflow in multiplication");
    }}
    return a * b;
}}

static inline int64_t rpr_zero_balance(int64_t left, int64_t right) {{
    if (left != right) return rpr_fail("'+-' requires equal balances");
    return 0;
}}

static inline int64_t rpr_double_dash(int64_t left, int64_t right) {{
    int64_t paired = rpr_mul(right, INT64_C(2));
    if (rpr_failed) return 0;
    return rpr_sub(left, paired);
}}

static inline int64_t rpr_floor_div(int64_t a, int64_t b) {{
    if (b == 0) return rpr_fail("division by zero");
    if (a == INT64_MIN && b == -1) return rpr_fail("signed integer overflow in division");
    int64_t quotient = a / b;
    int64_t remainder = a % b;
    if (remainder != 0 && ((remainder < 0) != (b < 0))) --quotient;
    return quotient;
}}

static inline int64_t rpr_mod(int64_t a, int64_t b) {{
    if (b == 0) return rpr_fail("remainder by zero");
    if (a == INT64_MIN && b == -1) return 0;
    int64_t remainder = a % b;
    if (remainder != 0 && ((remainder < 0) != (b < 0))) remainder += b;
    return remainder;
}}

static inline int64_t rpr_pow(int64_t base, int64_t exponent) {{
    if (exponent < 0) return rpr_fail("negative exponent is not supported for i64");
    int64_t result = 1;
    while (exponent != 0 && !rpr_failed) {{
        if ((exponent & 1) != 0) result = rpr_mul(result, base);
        exponent >>= 1;
        if (exponent != 0) base = rpr_mul(base, base);
    }}
    return result;
}}

static inline uint64_t rpr_uadd(uint64_t a, uint64_t b, uint64_t maximum) {{
    if (a > maximum || b > maximum || a > maximum - b)
        return (uint64_t)rpr_fail("unsigned integer overflow in addition");
    return a + b;
}}

static inline uint64_t rpr_usub(uint64_t a, uint64_t b) {{
    if (a < b) return (uint64_t)rpr_fail("unsigned integer underflow in subtraction");
    return a - b;
}}

static inline uint64_t rpr_umul(uint64_t a, uint64_t b, uint64_t maximum) {{
    if (a > maximum || b > maximum || (b != 0 && a > maximum / b))
        return (uint64_t)rpr_fail("unsigned integer overflow in multiplication");
    return a * b;
}}

static inline uint64_t rpr_udiv(uint64_t a, uint64_t b) {{
    if (b == 0) return (uint64_t)rpr_fail("unsigned division by zero");
    return a / b;
}}

static inline uint64_t rpr_umod(uint64_t a, uint64_t b) {{
    if (b == 0) return (uint64_t)rpr_fail("unsigned remainder by zero");
    return a % b;
}}

static inline uint64_t rpr_upow(uint64_t base, uint64_t exponent, uint64_t maximum) {{
    uint64_t result = UINT64_C(1);
    while (exponent != 0 && !rpr_failed) {{
        if ((exponent & UINT64_C(1)) != 0) result = rpr_umul(result, base, maximum);
        exponent >>= 1;
        if (exponent != 0) base = rpr_umul(base, base, maximum);
    }}
    return result;
}}

static inline int64_t rpr_sadd(int64_t a, int64_t b, int64_t minimum, int64_t maximum) {{
    if ((b > 0 && a > maximum - b) || (b < 0 && a < minimum - b))
        return rpr_fail("signed fixed-width overflow in addition");
    return a + b;
}}

static inline int64_t rpr_ssub(int64_t a, int64_t b, int64_t minimum, int64_t maximum) {{
    if ((b < 0 && a > maximum + b) || (b > 0 && a < minimum + b))
        return rpr_fail("signed fixed-width overflow in subtraction");
    return a - b;
}}

static inline int64_t rpr_smul(int64_t a, int64_t b, int64_t minimum, int64_t maximum) {{
    if (a == 0 || b == 0) return 0;
    if (a > 0) {{
        if ((b > 0 && a > maximum / b) || (b < 0 && b < minimum / a))
            return rpr_fail("signed fixed-width overflow in multiplication");
    }} else {{
        if ((b > 0 && a < minimum / b) || (b < 0 && a < maximum / b))
            return rpr_fail("signed fixed-width overflow in multiplication");
    }}
    return a * b;
}}

static inline int64_t rpr_sdiv(int64_t a, int64_t b, int64_t minimum, int64_t maximum) {{
    int64_t result = rpr_floor_div(a, b);
    if (!rpr_failed && (result < minimum || result > maximum))
        return rpr_fail("signed fixed-width overflow in division");
    return result;
}}

static inline int64_t rpr_smod(int64_t a, int64_t b, int64_t minimum, int64_t maximum) {{
    int64_t result = rpr_mod(a, b);
    if (!rpr_failed && (result < minimum || result > maximum))
        return rpr_fail("signed fixed-width overflow in remainder");
    return result;
}}

static inline int64_t rpr_spow(int64_t base, int64_t exponent, int64_t minimum, int64_t maximum) {{
    if (exponent < 0) return rpr_fail("negative exponent is not supported for fixed-width integers");
    int64_t result = 1;
    while (exponent != 0 && !rpr_failed) {{
        if ((exponent & 1) != 0) result = rpr_smul(result, base, minimum, maximum);
        exponent >>= 1;
        if (exponent != 0) base = rpr_smul(base, base, minimum, maximum);
    }}
    return result;
}}

{globals_text}

{prototypes}

{functions}

int main(void) {{
    (void)rpr_call_depth;
{main_text}
rpr_cleanup:
{global_cleanup}
    rpr_string_cleanup();
    return rpr_failed ? EXIT_FAILURE : EXIT_SUCCESS;
}}
'''

    def _compile_top_level(self, node: Node) -> None:
        kind = node.kind
        if kind == "function":
            self._compile_function(node)
            return
        if kind == "declare":
            self._compile_declaration(node, self.global_scope, self.main_body, global_scope=True)
            return
        if kind == "change":
            self._compile_change(node, self.global_scope, self.main_body)
            return
        if kind in {"emit", "when", "while", "expression"}:
            self._compile_statement(node, self.global_scope, self.main_body)
            return
        if kind == "maza":
            self._fail(node, "MAZA live foundation attachment requires the reference runtime or VM; native AOT module loading is not supported yet")
        if kind == "yield":
            self._fail(node, "'yield' is only valid inside a craft function")
        self._fail(node, f"'{kind}' is outside the native scalar subset")

    def _compile_function(self, node: Node) -> None:
        body = self._children(node)[0] if self._children(node) else None
        if body is None or not self._returns_on_all_paths(body):
            self._fail(node, "native craft functions must yield on every control-flow path")
        if self._inside_function:
            self._fail(node, "nested craft declarations are not supported by the native backend")
        if not isinstance(node.value, tuple) or len(node.value) != 2:
            self._fail(node, "malformed craft declaration")
        source_name, raw_parameters = node.value
        if not isinstance(source_name, str) or not isinstance(raw_parameters, list):
            self._fail(node, "malformed craft signature")
        if source_name in self.function_table or self.global_scope.find(source_name) is not None:
            self._fail(node, f"'{source_name}' is already declared")
        if len(raw_parameters) != len(set(raw_parameters)):
            self._fail(node, f"function '{source_name}' has duplicate parameter names")
        if len(self._children(node)) != 1:
            self._fail(node, "craft requires exactly one body block")

        c_name = f"rpr_fn_{self._function_counter}"
        self._function_counter += 1
        info = FunctionInfo(source_name, c_name, tuple(raw_parameters), node)
        # Register before checking the body so direct recursion works. Only
        # functions already encountered in the source are visible to calls.
        self.function_table[source_name] = info
        self._available_functions.add(source_name)
        parameter_names: list[str] = []
        function_scope = Scope(self.global_scope)
        for parameter in raw_parameters:
            c_parameter = self._name("arg")
            parameter_names.append(c_parameter)
            if not function_scope.define(Symbol(parameter, c_parameter, _I64, False)):
                self._fail(node, f"duplicate parameter '{parameter}'")

        signature = ", ".join(f"int64_t {name}" for name in parameter_names) or "void"
        call_arguments = ", ".join(parameter_names)
        prototype = f"static inline int64_t {c_name}({signature});"
        implementation_name = c_name + "_impl"
        implementation_prototype = f"static inline int64_t {implementation_name}({signature});"
        self.function_declarations.extend([prototype, implementation_prototype])

        previous_inside = self._inside_function
        previous_function = self._current_function
        previous_indent = self._indent
        previous_owned_scopes = self._owned_scopes
        self._owned_scopes = [[]]
        self._inside_function = True
        self._current_function = source_name
        self._indent = 1
        body_lines: list[str] = []
        body = self._children(node)[0]
        self._compile_block(body, function_scope, body_lines, create_scope=False)
        body_text = "\n".join(body_lines)
        wrapper_arguments = call_arguments
        wrapper = f'''static inline int64_t {c_name}({signature}) {{
    if (rpr_call_depth >= 256U) return rpr_fail("call-depth limit exceeded");
    ++rpr_call_depth;
    int64_t result = {implementation_name}({wrapper_arguments});
    --rpr_call_depth;
    return result;
}}'''
        implementation = f'''static inline int64_t {implementation_name}({signature}) {{
{body_text}
    return 0;
}}'''
        self.function_definitions.append(wrapper + "\n\n" + implementation)
        self._inside_function = previous_inside
        self._current_function = previous_function
        self._indent = previous_indent
        self._owned_scopes = previous_owned_scopes

    @classmethod
    def _returns_on_all_paths(cls, block: Node) -> bool:
        if block.kind != "block":
            return False
        for statement in cls._children(block):
            if statement.kind == "yield":
                return True
            if statement.kind == "when":
                branches = cls._children(statement)
                if (
                    len(branches) == 3
                    and cls._returns_on_all_paths(branches[1])
                    and cls._returns_on_all_paths(branches[2])
                ):
                    return True
            if statement.kind == "block" and cls._returns_on_all_paths(statement):
                return True
        return False

    def _compile_statement(self, node: Node, scope: Scope, output: list[str]) -> None:
        kind = node.kind
        if kind == "maza":
            self._fail(node, "MAZA live foundation attachment requires the reference runtime or VM; native AOT module loading is not supported yet")
        if kind == "block":
            self._compile_block(node, scope, output)
            return
        if kind == "declare":
            self._compile_declaration(node, scope, output, global_scope=False)
            return
        if kind == "change":
            self._compile_change(node, scope, output)
            return
        if kind == "emit":
            if self._inside_function:
                self._fail(node, "native craft functions cannot emit output; keep functions side-effect free")
            children = self._children(node)
            if len(children) != 1:
                self._fail(node, "emit requires one expression")
            expression, type_name, prelude = self._capture_expression(children[0], scope)
            self._emit_tick_guard(output)
            output.extend(prelude)
            temporary = self._name("emit")
            if type_name == _STRING:
                output.append(self._line(f"const char *{temporary} = {expression};"))
                self._emit_failure_guard(output)
                output.append(self._line(f"(void)printf(\"%s\\n\", {temporary});"))
            elif type_name == "array<i64>":
                output.append(self._line(f"RprArray *{temporary} = {expression};"))
                self._emit_failure_guard(output)
                output.append(self._line(f"rpr_array_print_owned({temporary});"))
            elif type_name == "map<string,i64>":
                output.append(self._line(f"RprMap *{temporary} = {expression};"))
                self._emit_failure_guard(output)
                output.append(self._line(f"rpr_map_print_owned({temporary});"))
            elif type_name == _BOOL:
                output.append(self._line(f"int64_t {temporary} = (int64_t)({expression});"))
                self._emit_failure_guard(output)
                output.append(self._line(f"(void)printf(\"%s\\n\", rpr_truthy({temporary}) ? \"true\" : \"false\");"))
            elif type_name == "u64":
                output.append(self._line(f"uint64_t {temporary} = (uint64_t)({expression});"))
                output.append(self._line("if (rpr_failed) return EXIT_FAILURE;"))
                output.append(self._line(f"(void)printf(\"%\" PRIu64 \"\\n\", {temporary});"))
            elif type_name in {"u8", "u16", "u32"}:
                output.append(self._line(f"uint32_t {temporary} = (uint32_t)({expression});"))
                output.append(self._line("if (rpr_failed) return EXIT_FAILURE;"))
                output.append(self._line(f"(void)printf(\"%\" PRIu32 \"\\n\", {temporary});"))
            elif type_name in {"i8", "i16", "i32"}:
                output.append(self._line(f"int32_t {temporary} = (int32_t)({expression});"))
                output.append(self._line("if (rpr_failed) return EXIT_FAILURE;"))
                output.append(self._line(f"(void)printf(\"%\" PRId32 \"\\n\", {temporary});"))
            else:
                output.append(self._line(f"int64_t {temporary} = (int64_t)({expression});"))
                self._emit_failure_guard(output)
                output.append(self._line(f"(void)printf(\"%\" PRId64 \"\\n\", {temporary});"))
            return
        if kind == "yield":
            if not self._inside_function:
                self._fail(node, "'yield' is only valid inside a craft function")
            children = self._children(node)
            if len(children) != 1:
                self._fail(node, "native craft functions must yield one integer expression")
            expression, type_name, prelude = self._capture_expression(children[0], scope)
            if type_name != _I64:
                self._fail(node, "native craft functions must yield an integer")
            output.extend(prelude)
            temporary = self._name("return")
            output.append(self._line(f"int64_t {temporary} = (int64_t)({expression});"))
            self._emit_failure_guard(output)
            self._emit_active_drops(output)
            output.append(self._line(f"return {temporary};"))
            return
        if kind == "when":
            children = self._children(node)
            if len(children) not in {2, 3}:
                self._fail(node, "when requires a condition and one or two blocks")
            condition, condition_type, prelude = self._capture_expression(children[0], scope)
            self._require_condition(children[0], condition_type)
            tick = "if (!rpr_tick()) return 0;" if self._inside_function else "if (!rpr_tick()) return EXIT_FAILURE;"
            output.append(self._line(tick))
            output.extend(prelude)
            condition_temp = self._name("condition")
            condition_c_type = _C_TYPES.get(condition_type, self._c_type(condition_type))
            output.append(self._line(f"{condition_c_type} {condition_temp} = ({condition});"))
            self._emit_failure_guard(output)
            output.append(self._line(f"if (({condition_temp}) != 0) {{"))
            self._indent += 1
            self._compile_block(children[1], scope, output)
            self._indent -= 1
            if len(children) == 3:
                output.append(self._line("} else {"))
                self._indent += 1
                self._compile_block(children[2], scope, output)
                self._indent -= 1
            output.append(self._line("}"))
            return
        if kind == "while":
            children = self._children(node)
            if len(children) != 2:
                self._fail(node, "loop while requires a condition and body")
            previous_indent = self._indent
            self._indent += 1
            try:
                condition, condition_type, prelude = self._capture_expression(children[0], scope)
            finally:
                self._indent = previous_indent
            self._require_condition(children[0], condition_type)
            output.append(self._line("for (;;) {"))
            self._indent += 1
            output.append(self._line("if (rpr_failed) break;"))
            output.extend(prelude)
            condition_temp = self._name("loop_condition")
            condition_c_type = _C_TYPES.get(condition_type, self._c_type(condition_type))
            output.append(self._line(f"{condition_c_type} {condition_temp} = ({condition});"))
            output.append(self._line(f"if (rpr_failed || (({condition_temp}) == 0)) break;"))
            output.append(self._line("if (!rpr_tick()) break;"))
            self._compile_block(children[1], scope, output)
            self._indent -= 1
            output.append(self._line("}"))
            return
        if kind == "expression":
            children = self._children(node)
            if len(children) != 1:
                self._fail(node, "expression statement requires one expression")
            expression, expression_type, prelude = self._capture_expression(children[0], scope)
            self._emit_tick_guard(output)
            output.extend(prelude)
            if expression_type in {"array<i64>", "map<string,i64>"}:
                kind = "array" if expression_type == "array<i64>" else "map"
                temporary = self._name("discard")
                output.append(self._line(f"{self._c_type(expression_type)} {temporary} = {expression};"))
                self._emit_failure_guard(output)
                output.append(self._line(f"rpr_{kind}_release({temporary});"))
            else:
                output.append(self._line(f"(void)({expression});"))
                self._emit_failure_guard(output)
            return
        if kind == "function":
            self._fail(node, "nested craft declarations are not supported by the native backend")
        self._fail(node, f"statement '{kind}' is outside the native scalar subset")

    def _compile_block(
        self,
        node: Node,
        parent: Scope,
        output: list[str],
        create_scope: bool = True,
    ) -> None:
        if node.kind != "block":
            self._fail(node, "expected a block")
        scope = Scope(parent) if create_scope else parent
        if create_scope:
            self._owned_scopes.append([])
        for statement in self._children(node):
            self._compile_statement(statement, scope, output)
        if create_scope:
            self._emit_drops(self._owned_scopes[-1], output)
            self._owned_scopes.pop()

    def _emit_drops(self, owned: list[tuple[str, str]], output: list[str]) -> None:
        for name, kind in reversed(owned):
            output.append(self._line(f"rpr_{kind}_release({name});"))

    def _emit_active_drops(self, output: list[str]) -> None:
        for scope in reversed(self._owned_scopes):
            self._emit_drops(scope, output)

    def _emit_failure_guard(self, output: list[str]) -> None:
        if self._inside_function:
            output.append(self._line("if (rpr_failed) {"))
            self._indent += 1
            self._emit_active_drops(output)
            output.append(self._line("return 0;"))
            self._indent -= 1
            output.append(self._line("}"))
        else:
            output.append(self._line("if (rpr_failed) {"))
            self._indent += 1
            self._emit_active_drops(output)
            output.append(self._line("goto rpr_cleanup;"))
            self._indent -= 1
            output.append(self._line("}"))

    def _emit_tick_guard(self, output: list[str]) -> None:
        if self._inside_function:
            output.append(self._line("if (!rpr_tick() || rpr_failed) {"))
            self._indent += 1
            self._emit_active_drops(output)
            output.append(self._line("return 0;"))
            self._indent -= 1
            output.append(self._line("}"))
        else:
            output.append(self._line("if (!rpr_tick() || rpr_failed) {"))
            self._indent += 1
            self._emit_active_drops(output)
            output.append(self._line("goto rpr_cleanup;"))
            self._indent -= 1
            output.append(self._line("}"))

    def _c_type(self, type_name: str) -> str:
        return _C_TYPES.get(type_name, {
            _BOOL: "int64_t",
            _STRING: "const char *",
            "array<i64>": "RprArray *",
            "map<string,i64>": "RprMap *",
        }.get(type_name, "void *"))

    def _compile_declaration(
        self,
        node: Node,
        scope: Scope,
        output: list[str],
        *,
        global_scope: bool,
    ) -> None:
        self._append_source_map(output, node)
        if not isinstance(node.value, tuple) or len(node.value) not in {2, 3} or len(self._children(node)) != 1:
            self._fail(node, "malformed make/vary declaration")
        source_name, mutable = node.value[:2]
        metadata = node.metadata or {}
        declared_type = metadata.get("declared_type")
        if declared_type is None and len(node.value) == 3:
            declared_type = node.value[2]
        if not isinstance(source_name, str) or not isinstance(mutable, bool):
            self._fail(node, "malformed declaration name or mutability")
        if declared_type is not None and not is_fixed_integer_type(declared_type):
            self._fail(node, f"unsupported fixed-width integer type '{declared_type}'")
        if global_scope and source_name in self.function_table:
            self._fail(node, f"'{source_name}' is already declared as a function")
        initializer = self._children(node)[0]
        prelude: list[str] = []
        literal_value = _integer_literal_value(initializer)
        if declared_type is not None and literal_value is not None:
            if not fixed_integer_fits(literal_value, declared_type):
                self._fail(initializer, f"integer literal is outside the {declared_type} range")
            expression = _fixed_integer_c_literal(literal_value, declared_type)
            type_name = declared_type
        else:
            expression, type_name, prelude = self._capture_expression(initializer, scope)
            if declared_type is not None and type_name != declared_type:
                self._fail(node, f"cannot initialize {declared_type} with {type_name}; use a value of the same fixed-width type")
        if declared_type is None and type_name not in {_I64, _BOOL, _STRING, *_FIXED_TYPES}:
            self._fail(node, "native variables must be scalar integers, bool, or string")
        c_type = _C_TYPES.get(type_name, "int64_t" if type_name == _BOOL else "const char *")
        c_name = self._name("global" if global_scope else "local")
        symbol = Symbol(source_name, c_name, type_name, mutable)
        if not scope.define(symbol):
            self._fail(node, f"'{source_name}' is already declared in this scope")

        c_type = self._c_type(type_name)
        output.extend(prelude)
        if global_scope:
            self.global_declarations.append(f"static {c_type} {c_name};")
            output.append(self._line(f"{c_name} = {expression};"))
            if type_name in {"array<i64>", "map<string,i64>"}:
                kind = "array" if type_name == "array<i64>" else "map"
                self._global_owned.append((c_name, kind))
        else:
            qualifier = "const " if not mutable else ""
            output.append(self._line(f"{qualifier}{c_type} {c_name} = {expression};"))

    def _compile_change(self, node: Node, scope: Scope, output: list[str]) -> None:
        if not isinstance(node.value, str) or len(self._children(node)) != 1:
            self._fail(node, "malformed change statement")
        symbol = scope.find(node.value)
        if symbol is None:
            self._fail(node, f"unknown name '{node.value}'")
        if not symbol.mutable:
            self._fail(node, f"'{node.value}' was declared with 'make' and cannot be changed; use 'vary'")
        if self._inside_function and any(
            symbol is global_symbol for global_symbol in self.global_scope.symbols.values()
        ):
            self._fail(node, "native craft functions cannot mutate global bindings")
        self._append_source_map(output, node)
        value_node = self._children(node)[0]
        prelude: list[str] = []
        literal_value = _integer_literal_value(value_node)
        if is_fixed_integer_type(symbol.type_name) and literal_value is not None:
            if not fixed_integer_fits(literal_value, symbol.type_name):
                self._fail(value_node, f"integer literal is outside the {symbol.type_name} range")
            expression = _fixed_integer_c_literal(literal_value, symbol.type_name)
            type_name = symbol.type_name
        else:
            expression, type_name, prelude = self._capture_expression(value_node, scope)
        if type_name != symbol.type_name:
            self._fail(node, f"cannot assign {type_name} to {symbol.type_name} variable '{node.value}'")
        self._emit_tick_guard(output)
        output.extend(prelude)

        if type_name in {"array<i64>", "map<string,i64>"}:
            kind = "array" if type_name == "array<i64>" else "map"
            temporary = self._name("replacement")
            output.append(self._line(f"{self._c_type(type_name)} {temporary} = {expression};"))
            self._emit_failure_guard(output)
            output.append(self._line(f"rpr_{kind}_release({symbol.c_name});"))
            output.append(self._line(f"{symbol.c_name} = {temporary};"))
        else:
            temporary = self._name("replacement")
            output.append(self._line(f"{self._c_type(type_name)} {temporary} = {expression};"))
            self._emit_failure_guard(output)
            output.append(self._line(f"{symbol.c_name} = {temporary};"))

    def _capture_expression(
        self, node: Node, scope: Scope
    ) -> tuple[str, str, list[str]]:
        """Compile an expression and capture statements needed before its value is read."""
        prelude: list[str] = []
        self._expression_preludes.append(prelude)
        try:
            expression, type_name = self._compile_expression(node, scope)
        finally:
            self._expression_preludes.pop()
        return expression, type_name, prelude

    def _record_fixed_width_literal(
        self, node: Node, type_name: str, value: int
    ) -> str:
        """Add a contextual integer literal to Native IR with its resolved width."""
        from .native_ir import NativeIRValue, NativeType, Ownership

        type_map = {
            "i64": NativeType.I64,
            "i8": NativeType.I8,
            "u8": NativeType.U8,
            "i16": NativeType.I16,
            "u16": NativeType.U16,
            "i32": NativeType.I32,
            "u32": NativeType.U32,
            "u64": NativeType.U64,
        }
        result_type = type_map.get(type_name)
        if result_type is None or not fixed_integer_fits(value, type_name):
            self._fail(node, f"integer literal is outside the {type_name} range")
        token = node.token
        value_id = len(self._native_ir_values)
        self._native_ir_values.append(NativeIRValue(
            value_id=value_id,
            operation="CONST",
            result_type=result_type,
            symbol=str(value),
            ownership=Ownership.SCALAR,
            source_line=token.line,
            source_column=token.column,
        ))
        self._native_value_ids[id(node)] = value_id
        return _fixed_integer_c_literal(value, type_name)

    def _compile_expression(self, node: Node, scope: Scope) -> tuple[str, str]:
        expression, type_name = self._compile_expression_inner(node, scope)
        from .native_ir import NativeIRValue, NativeType, Ownership, runtime_call

        type_map = {
            _I64: NativeType.I64,
            _BOOL: NativeType.BOOL,
            _STRING: NativeType.STRING,
            "i8": NativeType.I8,
            "u8": NativeType.U8,
            "i16": NativeType.I16,
            "u16": NativeType.U16,
            "i32": NativeType.I32,
            "u32": NativeType.U32,
            "u64": NativeType.U64,
            "array<i64>": NativeType.ARRAY,
            "map<string,i64>": NativeType.MAP,
        }
        result_type = type_map.get(type_name)
        if result_type is None:
            self._fail(node, f"native IR has no type descriptor for {type_name!r}")

        children = self._children(node)
        operands: tuple[int, ...] = ()
        symbol = None
        operation = {
            "literal": "CONST",
            "name": "LOAD",
            "unary": "UNARY",
            "binary": "BINARY",
            "call": "CALL",
            "list": "ARRAY_LITERAL",
            "map": "MAP_LITERAL",
            "index": "INDEX",
        }.get(node.kind)
        if operation is None:
            self._fail(node, f"native IR cannot represent expression kind {node.kind!r}")

        is_minimum_i64 = (
            node.kind == "unary"
            and len(children) == 1
            and children[0].kind == "literal"
            and children[0].value == (1 << 63)
        )
        if is_minimum_i64:
            operation = "CONST"
            symbol = str(-(1 << 63))
        elif node.kind in {"unary", "binary", "index", "list", "map"}:
            operands = tuple(self._native_value_ids[id(child)] for child in children)
        elif node.kind == "call":
            operands = tuple(self._native_value_ids[id(child)] for child in children[1:])
            symbol = str(children[0].value) if children and children[0].kind == "name" else None

        runtime_call_id = None
        if node.kind == "binary":
            candidate = {
                "+": "i64.add",
                "-": "i64.sub",
                "+-": "i64.zero_balance",
                "--": "i64.double_dash",
                "*": "i64.mul",
                "//": "i64.floor_div",
                "%": "i64.mod",
                "**": "i64.pow",
                "++": "string.concat",
            }.get(str(node.value))
            if candidate is not None:
                descriptor = runtime_call(candidate)
                operand_types = tuple(
                    self._native_ir_values[operand].result_type
                    for operand in operands
                )
                if operand_types == descriptor.arguments and result_type == descriptor.result:
                    runtime_call_id = candidate
        elif node.kind == "index" and operands:
            collection_type = self._native_ir_values[operands[0]].result_type.value
            runtime_call_id = {
                "array<i64>": "array.get",
                "map<string,i64>": "map.get",
            }.get(collection_type)
        elif node.kind == "call" and symbol == "text" and operands:
            argument_type = self._native_ir_values[operands[0]].result_type
            if argument_type == NativeType.I64:
                runtime_call_id = "string.from_i64"
        elif node.kind == "call" and symbol in {"contains", "starts_with", "ends_with"} and operands:
            argument_types = tuple(
                self._native_ir_values[operand].result_type
                for operand in operands
            )
            if argument_types == (NativeType.STRING, NativeType.STRING):
                runtime_call_id = {
                    "contains": "string.contains",
                    "starts_with": "string.starts_with",
                    "ends_with": "string.ends_with",
                }[symbol]
        elif node.kind == "call" and symbol == "len" and operands:
            argument_type = self._native_ir_values[operands[0]].result_type.value
            runtime_call_id = {
                "string": "string.length",
                "array<i64>": "array.length",
                "map<string,i64>": "map.length",
            }.get(argument_type)
        elif node.kind == "call" and symbol == "push":
            runtime_call_id = "array.push"
        elif node.kind == "call" and symbol == "put":
            runtime_call_id = "map.put"
        elif node.kind == "call" and symbol == "has":
            runtime_call_id = "map.has"

        ownership = Ownership.SCALAR
        if result_type == NativeType.STRING:
            ownership = Ownership.BORROWED
        elif result_type in {NativeType.ARRAY, NativeType.MAP}:
            ownership = Ownership.OWNED
        if runtime_call_id is not None:
            ownership = runtime_call(runtime_call_id).result_ownership

        token = node.token
        value_id = len(self._native_ir_values)
        self._native_ir_values.append(NativeIRValue(
            value_id=value_id,
            operation=operation,
            result_type=result_type,
            operands=operands,
            symbol=symbol if symbol is not None else (
                str(node.value) if node.kind == "literal" or is_minimum_i64 else None
            ),
            runtime_call=runtime_call_id,
            ownership=ownership,
            source_line=token.line,
            source_column=token.column,
        ))
        self._native_value_ids[id(node)] = value_id
        return expression, type_name

    def _compile_expression_inner(self, node: Node, scope: Scope) -> tuple[str, str]:
        kind = node.kind
        if kind == "literal":
            value = node.value
            if isinstance(value, bool):
                return ("INT64_C(1)" if value else "INT64_C(0)"), _BOOL
            if isinstance(value, int):
                if value < -(1 << 63) or value > (1 << 63) - 1:
                    self._fail(node, "integer literal is outside signed i64 range")
                if value == -(1 << 63):
                    return "INT64_MIN", _I64
                if value < 0:
                    return f"(-INT64_C({-value}))", _I64
                return f"INT64_C({value})", _I64
            if isinstance(value, str):
                return self._quote_c_string(value), _STRING
            self._fail(node, "native backend does not support decimal or nothing literals")

        if kind == "name":
            if not isinstance(node.value, str):
                self._fail(node, "malformed identifier")
            symbol = scope.find(node.value)
            if symbol is None:
                self._fail(node, f"unknown name '{node.value}'")
            if symbol.type_name == "array<i64>":
                return f"rpr_array_retain({symbol.c_name})", symbol.type_name
            if symbol.type_name == "map<string,i64>":
                return f"rpr_map_retain({symbol.c_name})", symbol.type_name
            return symbol.c_name, symbol.type_name

        if kind == "list":
            rendered: list[str] = []
            for item in self._children(node):
                expression, item_type = self._compile_expression(item, scope)
                if item_type != _I64:
                    self._fail(item, "native arrays in this release contain i64 values")
                rendered.append(f"(int64_t)({expression})")
            if not rendered:
                return "rpr_array_from((const int64_t *)NULL, 0U)", "array<i64>"
            return (
                f"rpr_array_from((const int64_t[]){{{', '.join(rendered)}}}, {len(rendered)}U)",
                "array<i64>",
            )

        if kind == "map":
            children = self._children(node)
            if len(children) % 2:
                self._fail(node, "malformed dictionary literal")
            entries: list[str] = []
            for offset in range(0, len(children), 2):
                key_expression, key_type = self._compile_expression(children[offset], scope)
                value_expression, value_type = self._compile_expression(children[offset + 1], scope)
                if key_type != _STRING:
                    self._fail(children[offset], "native dictionary keys must be strings")
                if value_type != _I64:
                    self._fail(children[offset + 1], "native dictionary values must be integers")
                entries.append(f"{{{key_expression}, (int64_t)({value_expression})}}")
            if not entries:
                return "rpr_map_from((const RprMapInit *)NULL, 0U)", "map<string,i64>"
            return (
                f"rpr_map_from((const RprMapInit[]){{{', '.join(entries)}}}, {len(entries)}U)",
                "map<string,i64>",
            )

        if kind == "index":
            children = self._children(node)
            if len(children) != 2:
                self._fail(node, "malformed index expression")
            collection, collection_type = self._compile_expression(children[0], scope)
            key, key_type = self._compile_expression(children[1], scope)
            if collection_type == "array<i64>" and key_type == _I64:
                return f"rpr_array_get_owned({collection}, (int64_t)({key}))", _I64
            if collection_type == "map<string,i64>" and key_type == _STRING:
                return f"rpr_map_get_owned({collection}, {key})", _I64
            self._fail(node, "native indexing supports array<i64>[i64] and map<string,i64>[string]")

        if kind == "unary":
            children = self._children(node)
            if len(children) != 1:
                self._fail(node, "malformed unary expression")
            operator = str(node.value)
            operand = children[0]
            if operator in {"-", "MINUS"} and operand.kind == "literal" and operand.value == (1 << 63):
                return "INT64_MIN", _I64
            expression, operand_type = self._compile_expression(operand, scope)
            if operator in {"-", "MINUS"}:
                if operand_type in {"i8", "i16", "i32"}:
                    minimum = _C_MIN[operand_type]
                    maximum = _C_MAX[operand_type]
                    return f"({_C_TYPES[operand_type]})rpr_ssub(INT64_C(0), (int64_t)({expression}), {minimum}, {maximum})", operand_type
                if operand_type != _I64:
                    self._fail(node, "unary '-' requires a signed integer")
                return f"rpr_sub(INT64_C(0), (int64_t)({expression}))", _I64
            if operator in {"NOT", "not", "!"}:
                if type_name not in {_I64, _BOOL} and not is_fixed_integer_type(type_name):
                    self._fail(node, "'not' requires an integer or boolean")
                return f"(!(({expression}) != 0))", _BOOL
            self._fail(node, f"unary operator '{operator}' is not supported")

        if kind == "binary":
            children = self._children(node)
            if len(children) != 2:
                self._fail(node, "malformed binary expression")
            operator = str(node.value)
            left_node, right_node = children
            if operator in {"=+", "=$="}:
                self._fail(
                    node,
                    f"operator '{operator}' requires the managed wrapper runtime; "
                    "native AOT does not yet support medal/Obscura object ownership",
                )
            if operator in {"AND", "OR"}:
                left, left_type, left_prelude = self._capture_expression(left_node, scope)
                if left_type not in {_I64, _BOOL} and not is_fixed_integer_type(left_type):
                    self._fail(node, f"'{operator.lower()}' requires integer or boolean operands")

                previous_indent = self._indent
                self._indent += 1
                try:
                    right, right_type, right_prelude = self._capture_expression(right_node, scope)
                finally:
                    self._indent = previous_indent

                if right_type not in {_I64, _BOOL} and not is_fixed_integer_type(right_type):
                    self._fail(node, f"'{operator.lower()}' requires integer or boolean operands")

                left_literal = _integer_literal_value(left_node)
                right_literal = _integer_literal_value(right_node)
                if is_fixed_integer_type(right_type) and left_literal is not None:
                    if not fixed_integer_fits(left_literal, right_type):
                        self._fail(left_node, f"integer literal is outside the {right_type} range")
                    left = self._record_fixed_width_literal(left_node, right_type, left_literal)
                    left_type = right_type
                elif is_fixed_integer_type(left_type) and right_literal is not None:
                    if not fixed_integer_fits(right_literal, left_type):
                        self._fail(right_node, f"integer literal is outside the {left_type} range")
                    right = self._record_fixed_width_literal(right_node, left_type, right_literal)
                    right_type = left_type

                if right_type != left_type:
                    self._fail(
                        node,
                        f"native '{operator.lower()}' requires matching operand types, "
                        f"got {left_type} and {right_type}",
                    )
                if not self._expression_preludes:
                    self._fail(node, "internal error: logical expression has no statement context")

                prelude = self._expression_preludes[-1]
                prelude.extend(left_prelude)
                c_type = _C_TYPES.get(left_type, self._c_type(left_type))
                left_temp = self._name("logic_left")
                result_temp = self._name("logic_result")
                prelude.append(self._line(f"{c_type} {left_temp} = ({left});"))
                prelude.append(self._line(f"{c_type} {result_temp};"))
                prelude.append(self._line(f"if (({left_temp}) != 0) {{"))
                self._indent += 1
                if operator == "AND":
                    prelude.extend(right_prelude)
                    prelude.append(self._line(f"{result_temp} = ({right});"))
                else:
                    prelude.append(self._line(f"{result_temp} = {left_temp};"))
                self._indent -= 1
                prelude.append(self._line("} else {"))
                self._indent += 1
                if operator == "AND":
                    prelude.append(self._line(f"{result_temp} = {left_temp};"))
                else:
                    prelude.extend(right_prelude)
                    prelude.append(self._line(f"{result_temp} = ({right});"))
                self._indent -= 1
                prelude.append(self._line("}"))
                return result_temp, left_type

            left_literal = _integer_literal_value(left_node)
            right_literal = _integer_literal_value(right_node)
            left_known = self._known_expression_type(left_node, scope)
            right_known = self._known_expression_type(right_node, scope)
            if is_fixed_integer_type(right_known) and left_literal is not None:
                if not fixed_integer_fits(left_literal, right_known):
                    self._fail(left_node, f"integer literal is outside the {right_known} range")
                left = self._record_fixed_width_literal(left_node, right_known, left_literal)
                left_type = right_known
            else:
                left, left_type = self._compile_expression(left_node, scope)
            if is_fixed_integer_type(left_type) and right_literal is not None:
                if not fixed_integer_fits(right_literal, left_type):
                    self._fail(right_node, f"integer literal is outside the {left_type} range")
                right = self._record_fixed_width_literal(right_node, left_type, right_literal)
                right_type = left_type
            else:
                right, right_type = self._compile_expression(right_node, scope)
            if operator in {"==", "!="} and left_type == right_type == _STRING:
                comparison = "== 0" if operator == "==" else "!= 0"
                return f"(strcmp({left}, {right}) {comparison})", _BOOL
            if operator in {"==", "!="} and left_type == right_type and (
                left_type in {_I64, _BOOL} or is_fixed_integer_type(left_type)
            ):
                return f"(({left}) {operator} ({right}))", _BOOL
            if operator in {"<", "<=", ">", ">="}:
                if left_type != right_type or not (
                    left_type == _I64 or is_fixed_integer_type(left_type)
                ):
                    self._fail(node, f"operator '{operator}' requires matching integer operands")
                return f"(({left}) {operator} ({right}))", _BOOL
            if operator == "++" and left_type == right_type == _STRING:
                return f"rpr_string_concat({left}, {right})", _STRING
            if operator in {"+-", "--"}:
                if left_type != _I64 or right_type != _I64:
                    self._fail(node, f"operator '{operator}' currently requires matching i64 operands in native AOT")
                helper = "rpr_zero_balance" if operator == "+-" else "rpr_double_dash"
                return f"{helper}((int64_t)({left}), (int64_t)({right}))", _I64
            if operator in {"+", "-", "*", "//", "%", "**"}:
                if left_type == right_type and left_type in {"u8", "u16", "u32", "u64"}:
                    maximum = _C_MAX[left_type]
                    helper = {
                        "+": f"rpr_uadd((uint64_t)({{left}}), (uint64_t)({{right}}), {maximum})",
                        "-": f"rpr_usub((uint64_t)({{left}}), (uint64_t)({{right}}))",
                        "*": f"rpr_umul((uint64_t)({{left}}), (uint64_t)({{right}}), {maximum})",
                        "//": f"rpr_udiv((uint64_t)({{left}}), (uint64_t)({{right}}))",
                        "%": f"rpr_umod((uint64_t)({{left}}), (uint64_t)({{right}}))",
                        "**": f"rpr_upow((uint64_t)({{left}}), (uint64_t)({{right}}), {maximum})",
                    }[operator].format(left=left, right=right)
                    return f"({_C_TYPES[left_type]})({helper})", left_type
                if left_type == right_type and left_type in {"i8", "i16", "i32"}:
                    minimum = _C_MIN[left_type]
                    maximum = _C_MAX[left_type]
                    helper = {
                        "+": f"rpr_sadd((int64_t)({{left}}), (int64_t)({{right}}), {minimum}, {maximum})",
                        "-": f"rpr_ssub((int64_t)({{left}}), (int64_t)({{right}}), {minimum}, {maximum})",
                        "*": f"rpr_smul((int64_t)({{left}}), (int64_t)({{right}}), {minimum}, {maximum})",
                        "//": f"rpr_sdiv((int64_t)({{left}}), (int64_t)({{right}}), {minimum}, {maximum})",
                        "%": f"rpr_smod((int64_t)({{left}}), (int64_t)({{right}}), {minimum}, {maximum})",
                        "**": f"rpr_spow((int64_t)({{left}}), (int64_t)({{right}}), {minimum}, {maximum})",
                    }[operator].format(left=left, right=right)
                    return f"({_C_TYPES[left_type]})({helper})", left_type
                if left_type != _I64 or right_type != _I64:
                    self._fail(node, f"operator '{operator}' requires matching integer operands")
                helper = {
                    "+": "rpr_add",
                    "-": "rpr_sub",
                    "*": "rpr_mul",
                    "//": "rpr_floor_div",
                    "%": "rpr_mod",
                    "**": "rpr_pow",
                }[operator]
                return f"{helper}((int64_t)({left}), (int64_t)({right}))", _I64
            self._fail(node, f"binary operator '{operator}' is outside the native scalar subset")

        if kind == "call":
            children = self._children(node)
            if not children or children[0].kind != "name":
                self._fail(node, "native calls require a named function")
            function_name = children[0].value
            if scope.find(function_name) is not None:
                self._fail(node, f"'{function_name}' is a variable, not a function")
            arguments = children[1:]

            if function_name == "text":
                if len(arguments) != 1:
                    self._fail(node, "text() expects one argument")
                value, value_type = self._compile_expression(arguments[0], scope)
                if value_type == _STRING:
                    return value, _STRING
                if value_type == _BOOL:
                    return f"(({value}) ? \"true\" : \"false\")", _STRING
                if value_type == _I64:
                    return f"rpr_string_from_i64((int64_t)({value}))", _STRING
                self._fail(node, "native text() supports string, bool, and i64 values")

            if function_name in {"contains", "starts_with", "ends_with"}:
                if len(arguments) != 2:
                    self._fail(node, f"{function_name}() expects two text arguments")
                value, value_type = self._compile_expression(arguments[0], scope)
                probe, probe_type = self._compile_expression(arguments[1], scope)
                if value_type != _STRING or probe_type != _STRING:
                    self._fail(
                        node,
                        f"{function_name}() in native AOT currently accepts text and text; "
                        "collection membership remains a separate runtime operation",
                    )
                helper = {
                    "contains": "rpr_string_contains",
                    "starts_with": "rpr_string_starts_with",
                    "ends_with": "rpr_string_ends_with",
                }[function_name]
                return f"{helper}({value}, {probe})", _BOOL

            if function_name == "len":
                if len(arguments) != 1:
                    self._fail(node, "len() expects one argument")
                value, value_type = self._compile_expression(arguments[0], scope)
                if value_type == _STRING:
                    return f"rpr_string_length({value})", _I64
                if value_type == "array<i64>":
                    return f"rpr_array_length_owned({value})", _I64
                if value_type == "map<string,i64>":
                    return f"rpr_map_length_owned({value})", _I64
                self._fail(node, "len() expects string, array, or dictionary")

            if function_name == "push":
                if len(arguments) != 2:
                    self._fail(node, "push() expects an array and an integer")
                array, array_type = self._compile_expression(arguments[0], scope)
                value, value_type = self._compile_expression(arguments[1], scope)
                if array_type != "array<i64>" or value_type != _I64:
                    self._fail(node, "push() expects array<i64> and i64")
                return f"rpr_array_push_owned({array}, (int64_t)({value}))", "array<i64>"

            if function_name == "put":
                if len(arguments) != 3:
                    self._fail(node, "put() expects a dictionary, string key, and integer value")
                mapping, map_type = self._compile_expression(arguments[0], scope)
                key, key_type = self._compile_expression(arguments[1], scope)
                value, value_type = self._compile_expression(arguments[2], scope)
                if map_type != "map<string,i64>" or key_type != _STRING or value_type != _I64:
                    self._fail(node, "put() expects map<string,i64>, string, and i64")
                return f"rpr_map_put_owned({mapping}, {key}, (int64_t)({value}))", "map<string,i64>"

            if function_name == "has":
                if len(arguments) != 2:
                    self._fail(node, "has() expects a dictionary and a string key")
                mapping, map_type = self._compile_expression(arguments[0], scope)
                key, key_type = self._compile_expression(arguments[1], scope)
                if map_type != "map<string,i64>" or key_type != _STRING:
                    self._fail(node, "has() expects map<string,i64> and string")
                return f"rpr_map_has_owned({mapping}, {key})", _BOOL

            info = self.function_table.get(function_name)
            if function_name not in self._available_functions or info is None:
                self._fail(node, f"function '{function_name}' is not declared at this point")
            if len(arguments) != len(info.parameters):
                self._fail(node, f"{function_name}() expects {len(info.parameters)} arguments, got {len(arguments)}")
            rendered: list[str] = []
            for argument in arguments:
                expression, argument_type = self._compile_expression(argument, scope)
                if argument_type != _I64:
                    self._fail(argument, f"arguments to '{function_name}' must be integers")
                rendered.append(expression)
            return f"{info.c_name}({', '.join(rendered)})", _I64

        self._fail(node, f"expression '{kind}' is outside the native scalar subset")

    def _require_condition(self, node: Node, type_name: str) -> None:
        if type_name not in {_I64, _BOOL} and not is_fixed_integer_type(type_name):
            self._fail(node, "condition must be an integer or boolean")

    def _require_type(self, node: Node, actual: str, expected: str, message: str) -> None:
        if actual != expected:
            self._fail(node, message)

    def _append_source_map(self, output: list[str], node: Node) -> None:
        token = getattr(node, "token", None)
        line = getattr(token, "line", 1)
        filename = self.filename.replace("\\", "\\\\").replace('"', '\\"')
        output.append(self._line(f'#line {line} "{filename}"'))

    def _line(self, text: str) -> str:
        return "    " * self._indent + text


def compile_ast(program: Node, filename: str = "<memory>") -> str:
    """Compile an already parsed AST to deterministic, portable C17 source."""
    return NativeCompiler(filename).compile(program)


def compile_source(
    source: str,
    filename: str = "<memory>",
    syntax: str | None = None,
) -> str:
    """Parse the selected surface syntax and compile the supported subset to C17."""
    return compile_ast(parse(source, filename, syntax=syntax), filename)


def find_c_compiler(explicit: str | None = None) -> str:
    """Find a GCC/Clang-compatible host C compiler without invoking a shell."""
    requested = explicit or os.environ.get("CC")
    candidates = [requested] if requested else ["cc", "clang", "gcc"]
    for candidate in candidates:
        if candidate and shutil.which(candidate):
            return candidate
    raise NativeToolchainError(
        "no GCC/Clang-compatible C compiler found; install clang or GCC, or use --emit-c"
    )


def find_windows_c_compiler(explicit: str | None = None) -> str:
    """Find a MinGW-w64 compiler capable of producing Windows x64 PE images."""
    requested = explicit or os.environ.get("REAPER_WINDOWS_CC")
    candidates = [requested] if requested else [
        "x86_64-w64-mingw32-gcc",
        "x86_64-w64-mingw32-clang",
    ]
    for candidate in candidates:
        if candidate and shutil.which(candidate):
            return candidate
    raise NativeToolchainError(
        "Windows x64 builds need MinGW-w64; install x86_64-w64-mingw32-gcc "
        "or set REAPER_WINDOWS_CC / pass --cc. A .exe suffix alone does not create a Windows executable."
    )


def _verify_windows_pe32_plus(executable: Path) -> None:
    """Reject files that are not AMD64 Windows PE32+ executable images."""
    try:
        if executable.is_symlink():
            raise NativeToolchainError("Windows executable output must not be a symbolic link")
        size = executable.stat().st_size
        if size < 0x40:
            raise NativeToolchainError("Windows target compiler did not create a valid PE image (missing DOS header)")
        with executable.open("rb") as stream:
            dos_header = stream.read(0x40)
            if len(dos_header) != 0x40 or dos_header[:2] != b"MZ":
                raise NativeToolchainError("Windows target compiler output is not a PE image (missing MZ signature)")
            pe_offset = int.from_bytes(dos_header[0x3C:0x40], "little")
            if pe_offset < 0x40 or pe_offset > size - 24:
                raise NativeToolchainError("Windows target compiler output has an invalid PE header offset")
            stream.seek(pe_offset)
            coff_header = stream.read(24)
            if len(coff_header) != 24 or coff_header[:4] != b"PE\0\0":
                raise NativeToolchainError("Windows target compiler output is missing the PE signature")
            machine = int.from_bytes(coff_header[4:6], "little")
            section_count = int.from_bytes(coff_header[6:8], "little")
            optional_size = int.from_bytes(coff_header[20:22], "little")
            characteristics = int.from_bytes(coff_header[22:24], "little")
            if machine != 0x8664:
                raise NativeToolchainError(
                    f"Windows target produced machine 0x{machine:04X}; expected AMD64 (0x8664)"
                )
            if section_count < 1 or optional_size < 112 or not (characteristics & 0x0002):
                raise NativeToolchainError("Windows target output is not a complete executable image")
            optional_offset = pe_offset + 24
            section_table_end = optional_offset + optional_size + section_count * 40
            if section_table_end > size:
                raise NativeToolchainError("Windows target compiler output has truncated PE sections")
            stream.seek(optional_offset)
            optional_magic = stream.read(2)
            if optional_magic != b"\x0b\x02":
                raise NativeToolchainError(
                    "Windows target produced PE32 or an unknown optional header; expected PE32+"
                )
    except OSError as error:
        raise NativeToolchainError(f"cannot inspect Windows executable {executable}: {error}") from error


_NATIVE_CACHE_SCHEMA = "reaper.native-build-cache.v1"
_MAX_CACHE_FILE_BYTES = 512 * 1024 * 1024


def _stable_file_hash(path: Path) -> str:
    try:
        before = path.stat(follow_symlinks=False)
        if path.is_symlink() or not stat.S_ISREG(before.st_mode):
            raise NativeToolchainError(f"{path.name} must be a regular, non-symlink file")
        if before.st_size <= 0 or before.st_size > _MAX_CACHE_FILE_BYTES:
            raise NativeToolchainError(f"{path.name} exceeds the native build cache file limit")
        digest = hashlib.sha256()
        total = 0
        with path.open("rb") as stream:
            while chunk := stream.read(1024 * 1024):
                total += len(chunk)
                if total > _MAX_CACHE_FILE_BYTES:
                    raise NativeToolchainError(f"{path.name} exceeds the native build cache file limit")
                digest.update(chunk)
        after = path.stat(follow_symlinks=False)
        before_state = (
            before.st_dev, before.st_ino, before.st_size,
            before.st_mtime_ns, before.st_ctime_ns,
        )
        after_state = (
            after.st_dev, after.st_ino, after.st_size,
            after.st_mtime_ns, after.st_ctime_ns,
        )
        if before_state != after_state or total != before.st_size:
            raise NativeToolchainError(f"{path.name} changed while it was being hashed")
        return digest.hexdigest()
    except OSError as error:
        raise NativeToolchainError(f"cannot hash native build input {path}: {error}") from error


def _cache_manifest(
    entry: Path, executable_name: str, cache_key: str,
    expected_identity: dict[str, object],
) -> dict[str, object] | None:
    if entry.is_symlink() or not entry.is_dir():
        return None
    manifest_path = entry / "manifest.json"
    executable = entry / executable_name
    if manifest_path.is_symlink() or executable.is_symlink():
        return None
    try:
        if manifest_path.stat().st_size > 1024 * 1024:
            return None
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
        if (
            not isinstance(manifest, dict)
            or manifest.get("schema") != _NATIVE_CACHE_SCHEMA
            or manifest.get("cache_key") != cache_key
            or any(manifest.get(key) != value for key, value in expected_identity.items())
            or not isinstance(manifest.get("executable_sha256"), str)
            or not executable.is_file()
        ):
            return None
        if _stable_file_hash(executable) != manifest["executable_sha256"]:
            return None
        return manifest
    except (OSError, UnicodeError, json.JSONDecodeError, NativeToolchainError):
        return None


def _remove_invalid_cache_entry(entry: Path) -> bool:
    if entry.is_symlink() or not entry.is_dir():
        return False
    quarantine = Path(tempfile.mkdtemp(prefix=".reaper-cache-invalid-", dir=entry.parent))
    quarantine.rmdir()
    try:
        entry.replace(quarantine)
    except OSError:
        return False
    shutil.rmtree(quarantine, ignore_errors=True)
    return True


def _publish_cache_entry(
    cache_root: Path,
    cache_entry: Path,
    executable: Path,
    executable_name: str,
    manifest: dict[str, object],
    expected_identity: dict[str, object],
) -> None:
    if cache_entry.exists() or cache_entry.is_symlink():
        if _cache_manifest(cache_entry, executable_name, str(manifest["cache_key"]), expected_identity) is not None:
            return
        if not _remove_invalid_cache_entry(cache_entry):
            return

    try:
        with tempfile.TemporaryDirectory(prefix=".reaper-cache-", dir=cache_root) as temporary:
            temporary_root = Path(temporary)
            cached_executable = temporary_root / executable_name
            shutil.copy2(executable, cached_executable)
            (temporary_root / "manifest.json").write_text(
                json.dumps(manifest, ensure_ascii=False, sort_keys=True, indent=2) + "\n",
                encoding="utf-8",
                newline="\n",
            )
            try:
                temporary_root.replace(cache_entry)
            except OSError:
                # Another process may have published the same content key first.
                pass
    except OSError:
        # The cache is disposable. A cache write failure must not fail a valid build.
        return


def _restore_cached_executable(cached: Path, destination: Path, expected_sha256: str) -> None:
    with tempfile.TemporaryDirectory(prefix=".reaper-aot-cache-", dir=destination.parent) as temporary:
        staged = Path(temporary) / destination.name
        shutil.copy2(cached, staged)
        if _stable_file_hash(staged) != expected_sha256:
            raise NativeToolchainError("cached executable changed while it was being restored")
        staged.replace(destination)


def _normalize_link_directories(values: tuple[str | Path, ...], label: str) -> tuple[Path, ...]:
    resolved: list[Path] = []
    for raw in values:
        path = Path(raw).expanduser()
        if path.is_symlink():
            raise ValueError(f"{label} must not be a symbolic link: {path}")
        try:
            target = path.resolve(strict=True)
        except OSError as error:
            raise ValueError(f"{label} does not exist: {path}") from error
        if not target.is_dir():
            raise ValueError(f"{label} must be a directory: {path}")
        resolved.append(target)
    return tuple(resolved)


def _normalize_link_libraries(values: tuple[str, ...]) -> tuple[str, ...]:
    libraries: list[str] = []
    for name in values:
        if (
            not isinstance(name, str)
            or not name
            or name.startswith("-")
            or name in {".", ".."}
            or not all(char.isascii() and (char.isalnum() or char in "_.+-") for char in name)
        ):
            raise ValueError(f"invalid link library name: {name!r}")
        libraries.append(name)
    return tuple(libraries)


def build_executable(
    source: str,
    output: str | Path,
    *,
    filename: str = "<memory>",
    compiler: str | None = None,
    optimization: str = "2",
    timeout: float = 120.0,
    cache_dir: str | Path | None = None,
    include_dirs: tuple[str | Path, ...] = (),
    library_dirs: tuple[str | Path, ...] = (),
    link_libraries: tuple[str, ...] = (),
) -> Path:
    """Build a host executable or a verified Windows x64 PE32+ executable.

    Reaper emits its checked C17 subset and invokes a GCC/Clang-compatible
    toolchain as an argument vector (never through a shell). Windows cross
    builds use MinGW-w64; a .exe filename by itself never selects that target.
    Cache entries are target-specific, content-addressed and integrity-checked.
    """
    if optimization not in {"0", "1", "2", "3", "s"}:
        raise ValueError("optimization must be one of 0, 1, 2, 3, or s")
    if not isinstance(timeout, (int, float)) or timeout <= 0:
        raise ValueError("timeout must be a positive number of seconds")
    normalized_includes = _normalize_link_directories(include_dirs, "include directory")
    normalized_library_dirs = _normalize_link_directories(library_dirs, "library directory")
    normalized_libraries = _normalize_link_libraries(link_libraries)
    has_external_dependencies = bool(
        normalized_includes or normalized_library_dirs or normalized_libraries
    )
    cc = find_c_compiler(compiler)
    compiler_location = shutil.which(cc)
    if not compiler_location:
        raise NativeToolchainError("resolved C compiler disappeared from PATH")
    compiler_path = Path(compiler_location).resolve()
    destination = Path(output).expanduser().resolve()
    if filename != "<memory>" and destination == Path(filename).expanduser().resolve():
        raise ValueError("native output must not overwrite its Reaper source file")
    if destination.suffix.casefold() in {".c", ".h"} | supported_source_extensions():
        raise ValueError("native output must be an executable path, not a Reaper source or C header/source path")
    if target == "windows-x64" and destination.suffix.casefold() != ".exe":
        raise ValueError("the windows-x64 target requires an output path ending in .exe")

    cc = find_windows_c_compiler(compiler) if target == "windows-x64" else find_c_compiler(compiler)
    compiler_location = shutil.which(cc)
    if not compiler_location:
        raise NativeToolchainError("resolved C compiler disappeared from PATH")
    compiler_path = Path(compiler_location).resolve()
    destination.parent.mkdir(parents=True, exist_ok=True)
    generated = compile_source(source, filename, syntax=syntax)
    repository_root = Path(__file__).resolve().parents[1]
    compiler_runtime_source = repository_root / "src" / "compiler_runtime.c"
    compiler_include_dir = repository_root / "include"
    compiler_runtime_header = compiler_include_dir / "reaper" / "compiler_runtime.h"
    if not compiler_runtime_source.is_file() or not compiler_runtime_header.is_file():
        raise NativeToolchainError(
            "the Reaper C17 compiler runtime sources are required for native builds"
        )
    compiler_runtime_hashes = [
        {
            "path": path.relative_to(repository_root).as_posix(),
            "sha256": _stable_file_hash(path),
        }
        for path in (compiler_runtime_header, compiler_runtime_source)
    ]

    executable_name = "program.exe" if target == "windows-x64" or os.name == "nt" else "program"
    compiler_basename = Path(cc).name.casefold()
    compiler_target_flags = (
        ["--target=x86_64-w64-windows-gnu"]
        if target == "windows-x64" and "clang" in compiler_basename and "mingw" not in compiler_basename
        else []
    )
    link_flags = ["-static", "-static-libgcc"] if target == "windows-x64" else []
    cache_root: Path | None = None
    cache_entry: Path | None = None
    if cache_dir is not None and not has_external_dependencies:
        raw_cache_root = Path(cache_dir).expanduser()
        if raw_cache_root.is_symlink():
            raise ValueError("native build cache directory must not be a symbolic link")
        raw_cache_root.mkdir(parents=True, exist_ok=True)
        cache_root = raw_cache_root.resolve()
        if not cache_root.is_dir():
            raise ValueError("native build cache path must be a directory")

        generated_sha256 = hashlib.sha256(generated.encode("utf-8")).hexdigest()
        source_sha256 = hashlib.sha256(source.encode("utf-8")).hexdigest()
        compiler_sha256 = _stable_file_hash(compiler_path)
        command_flags = [
            *compiler_target_flags,
            "-std=c17", f"-O{optimization}", "-Wall", "-Wextra", "-Wpedantic",
            f"-I{compiler_include_dir}",
            *link_flags,
        ]
        environment = {
            key: os.environ.get(key)
            for key in ("PATH", "CPATH", "C_INCLUDE_PATH", "LIBRARY_PATH", "SDKROOT", "COMPILER_PATH", "GCC_EXEC_PREFIX")
        }
        identity = {
            "schema": _NATIVE_CACHE_SCHEMA,
            "source_sha256": source_sha256,
            "generated_c_sha256": generated_sha256,
            "compiler_path": str(compiler_path),
            "compiler_sha256": compiler_sha256,
            "target": target,
            "flags": command_flags,
            "support_inputs": compiler_runtime_hashes,
            "environment": environment,
            "system": platform.system(),
            "machine": platform.machine(),
        }
        cache_key = hashlib.sha256(json.dumps(
            identity, sort_keys=True, separators=(",", ":"), allow_nan=False
        ).encode("utf-8")).hexdigest()
        cache_entry = cache_root / cache_key
        executable_suffix = ".exe" if target == "windows-x64" or os.name == "nt" else ""
        cached_executable = cache_entry / f"program{executable_suffix}"
        cached_manifest = _cache_manifest(
            cache_entry, f"program{executable_suffix}", cache_key, identity
        )
        if cached_manifest is not None:
            try:
                _restore_cached_executable(
                    cached_executable, destination,
                    str(cached_manifest["executable_sha256"]),
                )
            except (OSError, NativeToolchainError):
                pass
            else:
                if target == "windows-x64":
                    try:
                        _verify_windows_pe32_plus(destination)
                    except NativeToolchainError:
                        pass
                    else:
                        return destination
                else:
                    return destination

    # Build beside the requested output so a failed compiler invocation never
    # destroys a previously working binary.
    with tempfile.TemporaryDirectory(prefix=".reaper-aot-", dir=destination.parent) as temporary:
        temporary_root = Path(temporary)
        c_file = temporary_root / "program.c"
        temporary_executable = temporary_root / executable_name
        c_file.write_text(generated, encoding="utf-8", newline="\n")
        command = [
            cc, "-std=c17", f"-O{optimization}", "-Wall", "-Wextra",
            "-Wpedantic",
            f"-I{compiler_include_dir}",
            *(f"-I{directory}" for directory in normalized_includes),
            str(c_file),
            str(compiler_runtime_source),
            *(f"-L{directory}" for directory in normalized_library_dirs),
            *(f"-l{library}" for library in normalized_libraries),
            "-o", str(temporary_executable),
        ]
        try:
            result = subprocess.run(
                command,
                capture_output=True,
                text=True,
                check=False,
                timeout=timeout,
            )
        except subprocess.TimeoutExpired as error:
            raise NativeToolchainError(
                f"C compiler exceeded the {timeout:g}-second build limit"
            ) from error
        if result.returncode != 0:
            details = result.stderr.strip() or result.stdout.strip() or "compiler returned a non-zero status"
            raise NativeToolchainError(f"C compiler failed:\n{details}")
        if not temporary_executable.is_file():
            raise NativeToolchainError("C compiler reported success but did not create an executable")
        if target == "windows-x64":
            _verify_windows_pe32_plus(temporary_executable)
        if cache_root is not None and _stable_file_hash(compiler_path) != compiler_sha256:
            raise NativeToolchainError("C compiler changed while the native build was running")

        if cache_root is not None and cache_entry is not None:
            try:
                executable_sha256 = _stable_file_hash(temporary_executable)
                manifest = {
                    **identity,
                    "cache_key": cache_entry.name,
                    "executable_sha256": executable_sha256,
                }
                _publish_cache_entry(
                    cache_root, cache_entry, temporary_executable,
                    executable_name, manifest, identity,
                )
            except NativeToolchainError:
                # Oversized or unhashable executables can still be used for this build.
                pass
        temporary_executable.replace(destination)
    return destination
