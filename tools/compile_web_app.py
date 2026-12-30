#!/usr/bin/env python3
"""Export a Reaper-authored render plan using the bounded reference runtime."""

from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import sys
from typing import Any


ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from reaper.runtime import Interpreter

TOOLS_DIR = ROOT / "tools"
if str(TOOLS_DIR) not in sys.path:
    sys.path.insert(0, str(TOOLS_DIR))

from lower_web_plan import LoweringError, lower_plan_artifacts
from reaper.web_typed_ui_ir import typed_ui_ir_json
from compile_web_handlers import WebHandlerCompileError, compile_web_handlers


PLAN_SCHEMAS = {"reaper.web.render-plan.v1": 6, "reaper.web.render-plan.v2": 7}


def require_json_value(value: Any, location: str = "plan") -> None:
    if value is None or type(value) in (str, bool, int):
        return
    if type(value) is float:
        if value != value or value in (float("inf"), float("-inf")):
            raise ValueError(f"{location} contains a non-finite number")
        return
    if isinstance(value, list):
        for index, item in enumerate(value):
            require_json_value(item, f"{location}[{index}]")
        return
    raise TypeError(f"{location} contains unsupported value type {type(value).__name__}")


def compile_plan(source_path: Path, variable: str, output_dir: Path) -> Path:
    source_path = source_path.resolve()
    if not source_path.is_file():
        raise FileNotFoundError(f"Reaper source file does not exist: {source_path}")

    output_log: list[str] = []
    interpreter = Interpreter(
        output=output_log.append,
        max_steps=250_000,
        max_call_depth=96,
        max_collection_items=16_384,
        max_text_length=1_000_000,
        allow_native_ffi=False,
        max_heap_bytes=16 * 1024 * 1024,
        max_open_resources=8,
    )
    source_text = source_path.read_text(encoding="utf-8")
    interpreter.run(
        source_text,
        filename=str(source_path),
        engine="treewalk",
    )

    result = interpreter.globals.get(variable)
    if not isinstance(result, list) or len(result) != 3 or result[0] is not True:
        reason = result[2] if isinstance(result, list) and len(result) > 2 else "no successful result"
        raise ValueError(f"Reaper render-plan compilation failed: {reason}")
    plan = result[1]
    if (
        not isinstance(plan, list)
        or len(plan) not in (6, 7)
        or plan[0] not in PLAN_SCHEMAS
        or len(plan) != PLAN_SCHEMAS.get(plan[0])
        or not isinstance(plan[1], str)
        or not isinstance(plan[2], list)
    ):
        raise ValueError("Reaper returned an invalid or unsupported render-plan descriptor")

    require_json_value(plan)
    encoded = json.dumps(plan, ensure_ascii=False, allow_nan=False, separators=(",", ":")) + "\n"
    payload = encoded.encode("utf-8")
    output_dir.mkdir(parents=True, exist_ok=True)
    schema_version = plan[0].rsplit(".", 1)[-1]
    output_path = output_dir / f"reaper_web_plan.{schema_version}.json"
    output_path.write_bytes(payload)

    source_sha256 = hashlib.sha256(source_text.encode("utf-8")).hexdigest()
    try:
        native_source, typed_ir = lower_plan_artifacts(plan, source_sha256)
    except LoweringError as error:
        raise ValueError(f"Reaper render plan cannot be lowered to the typed UI ABI: {error}") from error

    typed_ir_path = output_dir / "reaper_web_typed_ui_ir.v1.json"
    typed_ir_payload = typed_ui_ir_json(typed_ir)
    typed_ir_path.write_bytes(typed_ir_payload)
    typed_ir_digest = hashlib.sha256(typed_ir_payload).hexdigest()

    native_source_path = output_dir / "reaper_web_document.v1.c"
    native_source_path.write_text(native_source, encoding="utf-8", newline="\n")
    native_source_digest = hashlib.sha256(native_source.encode("utf-8")).hexdigest()

    handler_names = sorted({
        event.handler_name
        for node in typed_ir.nodes
        for event in node.events
    })
    try:
        handler_source, handler_metadata = compile_web_handlers(
            source_text, str(source_path), handler_names
        )
    except WebHandlerCompileError as error:
        raise ValueError(f"Reaper web handler compilation failed: {error}") from error
    handler_source_path = output_dir / "reaper_web_handlers.v1.c"
    if handler_source:
        handler_source_path.write_text(handler_source, encoding="utf-8", newline="\n")

    manifest_path = output_dir / "reaper_web_package.v1.json"
    if manifest_path.is_file():
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    else:
        manifest = {
            "schema": "reaper.web.package.v1",
            "version": "1.0.0",
            "render_plan_schema": plan[0],
            "entry": "index.html",
        }
    manifest["typed_ui_ir"] = {
        "path": typed_ir_path.name,
        "sha256": typed_ir_digest,
        "schema": typed_ir.schema,
        "version": typed_ir.version,
        "source_sha256": typed_ir.source_sha256,
        "node_count": len(typed_ir.nodes),
        "signal_count": len(typed_ir.signals),
        "binding_count": len(typed_ir.bindings),
        "route_count": len(typed_ir.routes),
    }
    manifest["native_application"] = {
        "c_source": native_source_path.name,
        "c_source_sha256": native_source_digest,
        "abi": "reaper.web.native-ui-plan/1",
        "producer": "Reaper render-plan to typed C17 record lowering",
        "native_aot": False,
        "handler_execution": (
            "Reaper scalar craft functions compiled into WASM"
            if handler_source else "no event handlers"
        ),
        "handler_source": (
            {
                "path": handler_source_path.name,
                "sha256": handler_metadata["c_source_sha256"],
                "abi": handler_metadata["abi"],
                "native_aot": handler_metadata["native_aot"],
                "handler_count": handler_metadata["handler_count"],
                "handler_ids": handler_metadata["handler_ids"],
                "parameter_contract": handler_metadata["parameter_contract"],
                "payload_text_policy": handler_metadata["payload_text_policy"],
            }
            if handler_source else None
        ),
    }
    manifest["render_plan"] = {
        "path": output_path.name,
        "sha256": hashlib.sha256(payload).hexdigest(),
        "schema": plan[0],
        "application_id": plan[1],
        "source": str(source_path.relative_to(ROOT)) if source_path.is_relative_to(ROOT) else source_path.name,
        "producer": "Reaper .rpr reference runtime",
        "native_aot": False,
    }
    manifest_path.write_text(
        json.dumps(manifest, ensure_ascii=False, indent=2) + "\n",
        encoding="utf-8",
        newline="\n",
    )
    entry_path = output_dir / "index.html"
    if entry_path.is_file():
        entry = entry_path.read_text(encoding="utf-8")
        entry = entry.replace(
            'name="reaper-web-plan" content="reaper.web.render-plan.v1"',
            'name="reaper-web-plan" content="' + plan[0] + '"',
        )
        entry_path.write_text(entry, encoding="utf-8", newline="\n")
    return output_path


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="Reaper .rpr application source")
    parser.add_argument("--variable", default="compiled_plan", help="Global variable containing render_plan() result")
    parser.add_argument("--output-dir", type=Path, default=ROOT / "build" / "web")
    args = parser.parse_args()
    try:
        output = compile_plan(args.source, args.variable, args.output_dir.resolve())
    except (OSError, RuntimeError, ValueError, TypeError) as error:
        print(f"Reaper web application build failed: {error}", file=sys.stderr)
        return 1
    print(f"Compiled Reaper render plan: {output}")
    print(f"Bytes: {output.stat().st_size}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
