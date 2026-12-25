#!/usr/bin/env python3
"""Compile Reaper web event handlers into an app-specific WASM C17 module.

The accepted handler ABI is deliberately scalar and bounded:
    craft handler(node_id, event_kind, payload_kind, payload_length, payload_value)
        { yield integer_expression }

Handlers are compiled by Reaper's existing checked C17 AOT subset. Unsupported
effects, signatures, types and syntax fail the build; no JavaScript handler
source is generated or evaluated.
"""

from __future__ import annotations

import hashlib
import re
from typing import Any

from reaper.native_compiler import NativeCompileError, NativeCompiler
from reaper.parser import Node, parse


HANDLER_ABI = "reaper.web.handler.scalar/1"
HANDLER_ABI_VERSION = 1
HANDLER_PARAMETER_COUNT = 5


class WebHandlerCompileError(ValueError):
    """Raised when a declared UI handler is not in the verified AOT subset."""


def stable_handler_id(name: str) -> int:
    value = 2166136261
    for byte in ("handler:" + name).encode("utf-8"):
        value ^= byte
        value = (value * 16777619) & 0xFFFFFFFF
    return (value & 0x7FFFFFFF) or 1


def compile_web_handlers(
    source: str,
    filename: str,
    handler_names: list[str],
) -> tuple[str, dict[str, Any]]:
    names = sorted(set(handler_names))
    if len(names) != len(handler_names):
        raise WebHandlerCompileError("handler names must be unique")
    if not names:
        return "", {
            "abi": HANDLER_ABI,
            "abi_version": HANDLER_ABI_VERSION,
            "handler_count": 0,
            "handler_ids": {},
            "native_aot": True,
        }
    for name in names:
        if not isinstance(name, str) or not re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", name, flags=re.ASCII):
            raise WebHandlerCompileError(f"invalid Reaper handler symbol {name!r}")

    try:
        tree = parse(source, filename)
    except Exception as error:
        raise WebHandlerCompileError(f"cannot parse Reaper handler source: {error}") from error

    declarations: dict[str, Node] = {}
    for node in tree.children or []:
        if node.kind != "function" or not isinstance(node.value, tuple) or len(node.value) != 2:
            continue
        function_name, parameters = node.value
        if not isinstance(function_name, str) or not isinstance(parameters, list):
            continue
        if function_name in declarations:
            raise WebHandlerCompileError(f"duplicate Reaper function {function_name!r}")
        declarations[function_name] = node

    missing = [name for name in names if name not in declarations]
    if missing:
        raise WebHandlerCompileError(
            "every bind_event symbol must resolve to a Reaper craft function; missing: "
            + ", ".join(missing)
        )

    selected: list[Node] = []
    for name in names:
        declaration = declarations[name]
        parameters = declaration.value[1]
        expected_parameters = [
            "node_id", "event_kind", "payload_kind", "payload_length", "payload_value"
        ]
        if parameters != expected_parameters:
            raise WebHandlerCompileError(
                f"handler {name!r} must use the exact scalar ABI parameters "
                "(node_id, event_kind, payload_kind, payload_length, payload_value)"
            )
        selected.append(declaration)

    module = Node(
        kind="program",
        token=tree.token,
        children=selected,
        source_buffer=tree.source_buffer,
    )
    compiler = NativeCompiler(filename, quiet=True)
    try:
        generated = compiler.compile(module)
    except NativeCompileError as error:
        raise WebHandlerCompileError(str(error)) from error

    ids: dict[str, int] = {}
    occupied: dict[int, str] = {}
    cases: list[str] = []
    for name in names:
        info = compiler.function_table.get(name)
        if info is None or len(info.parameters) != HANDLER_PARAMETER_COUNT:
            raise WebHandlerCompileError(f"native compiler did not emit handler {name!r}")
        handler_id = stable_handler_id(name)
        previous = occupied.get(handler_id)
        if previous is not None and previous != name:
            raise WebHandlerCompileError(
                f"handler ID collision between {previous!r} and {name!r}"
            )
        occupied[handler_id] = name
        ids[name] = handler_id
        cases.append(
            f"        case {handler_id}u: return {info.c_name}("
            "node_id, event_kind, payload_kind, payload_length, payload_value);"
        )

    dispatch = "\n".join([
        "",
        "/* Reaper Web Handler ABI v1 — generated, scalar and bounded. */",
        "uint32_t reaper_web_handler_abi_version(void) { return 1u; }",
        f"uint32_t reaper_web_handler_count(void) {{ return {len(names)}u; }}",
        "int64_t reaper_web_handler_dispatch(",
        "    uint32_t handler_id, int64_t node_id, int64_t event_kind,",
        "    int64_t payload_kind, int64_t payload_length, int64_t payload_value",
        ") {",
        "    int64_t result = 0;",
        "    rpr_failed = 0;",
        "    rpr_steps = 0u;",
        "    rpr_call_depth = 0u;",
        "    switch (handler_id) {",
        *[line.replace("return ", "result = ").replace(");", "); break;") for line in cases],
        "        default: return INT64_MIN;",
        "    }",
        "    return rpr_failed ? INT64_MIN + INT64_C(1) : result;",
        "}",
        "",
    ])
    source_out = generated + dispatch
    metadata = {
        "abi": HANDLER_ABI,
        "abi_version": HANDLER_ABI_VERSION,
        "handler_count": len(names),
        "handler_ids": ids,
        "c_source_sha256": hashlib.sha256(source_out.encode("utf-8")).hexdigest(),
        "native_aot": True,
        "producer": "Reaper parser + checked NativeCompiler scalar subset",
        "parameter_contract": [
            "node_id",
            "event_kind",
            "payload_kind",
            "payload_length",
            "payload_value",
        ],
        "payload_text_policy": "payload_value is a deterministic 31-bit FNV-1a fingerprint of UTF-8 text; raw text is retained by the browser signal store",
    }
    return source_out, metadata
