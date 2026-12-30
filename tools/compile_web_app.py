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
    interpreter.run(
        source_path.read_text(encoding="utf-8"),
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
    manifest["render_plan_schema"] = plan[0]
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
