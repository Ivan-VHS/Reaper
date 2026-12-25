#!/usr/bin/env python3
"""One-command Reaper .rpr -> verified Typed UI IR -> WASM application build.

The delivered WASM contains app-specific C17 render-plan validation plus
Reaper-authored scalar event handlers compiled by Reaper's checked C17 AOT
subset. DOM operations remain behind the generated, minimal browser host.
"""

from __future__ import annotations

import argparse
import json
from pathlib import Path
import sys
from typing import Any


ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))
TOOLS = ROOT / "tools"
if str(TOOLS) not in sys.path:
    sys.path.insert(0, str(TOOLS))

from build_web_wasm import build, find_wasi_compiler
from compile_web_app import compile_plan
from generate_web_host import generate


def compile_application(
    source_path: Path,
    output_dir: Path,
    variable: str = "compiled_plan",
) -> Path:
    source_path = source_path.resolve()
    if not source_path.is_file():
        raise FileNotFoundError(f"Reaper source file does not exist: {source_path}")
    output_dir.mkdir(parents=True, exist_ok=True)

    generate(output_dir)
    compile_plan(source_path, variable, output_dir)
    wasm_path = build(find_wasi_compiler(), output_dir)

    manifest_path = output_dir / "reaper_web_package.v1.json"
    manifest: dict[str, Any] = json.loads(manifest_path.read_text(encoding="utf-8"))
    typed_ir = manifest.get("typed_ui_ir")
    native_application = manifest.get("native_application")
    wasm = manifest.get("wasm")
    if not isinstance(typed_ir, dict) or not isinstance(native_application, dict) or not isinstance(wasm, dict):
        raise RuntimeError("Reaper source compilation did not produce a complete typed UI/WASM package")
    if not (output_dir / str(typed_ir.get("path", ""))).is_file():
        raise RuntimeError("Typed UI IR artifact is missing from the generated package")
    if not (output_dir / str(native_application.get("c_source", ""))).is_file():
        raise RuntimeError("C17 application document is missing from the generated package")

    handler_source = native_application.get("handler_source")
    manifest["source_to_wasm"] = {
        "abi": "reaper.web.source-build/1",
        "source_language": "Reaper",
        "source_file": source_path.name,
        "typed_ir_schema": typed_ir["schema"],
        "typed_ir_sha256": typed_ir["sha256"],
        "target": "wasm32-wasip1",
        "wasm_path": wasm["path"],
        "wasm_sha256": wasm["sha256"],
        "ui_document_backend": "typed C17 ReaperWebDocument validation ABI",
        "handler_backend": (
            "Reaper checked C17 scalar AOT subset"
            if isinstance(handler_source, dict) and handler_source.get("handler_count", 0) > 0
            else "no event handlers"
        ),
        "handler_count": (
            handler_source.get("handler_count", 0)
            if isinstance(handler_source, dict) else 0
        ),
        "browser_host": "generated DOM/CSS/Browser API adapter",
        "frontend_native_aot": False,
        "handler_native_aot": bool(
            isinstance(handler_source, dict) and handler_source.get("native_aot")
        ),
    }
    manifest_path.write_text(
        json.dumps(manifest, ensure_ascii=False, indent=2) + "\n",
        encoding="utf-8",
        newline="\n",
    )
    return wasm_path


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="Reaper .rpr application source")
    parser.add_argument("--output-dir", type=Path, required=True)
    parser.add_argument("--variable", default="compiled_plan")
    args = parser.parse_args(argv)
    output = compile_application(args.source, args.output_dir, args.variable)
    manifest = json.loads(
        (args.output_dir / "reaper_web_package.v1.json").read_text(encoding="utf-8")
    )
    print(f"Compiled Reaper application: {args.source}")
    print(f"Typed UI IR: {manifest['typed_ui_ir']['path']}")
    print(f"WASM: {output.resolve()}")
    print(f"WASM SHA-256: {manifest['wasm']['sha256']}")
    print(f"Reaper handlers compiled to WASM: {manifest['source_to_wasm']['handler_count']}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
