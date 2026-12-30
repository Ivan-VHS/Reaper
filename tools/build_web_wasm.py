#!/usr/bin/env python3
"""Build the bounded Reaper web-plan C17 core as a browser-loadable WASM module."""

from __future__ import annotations

import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[1]
WASM_SOURCES = (
    "src/web_frontend.c",
    "src/web_render_plan.c",
    "src/web_wasm_exports.c",
)
REQUIRED_EXPORTS = (
    "reaper_web_wasm_abi_version",
    "reaper_web_wasm_layout_ptr",
    "reaper_web_wasm_layout_count",
    "reaper_web_wasm_plan_build",
    "reaper_web_wasm_plan_smoke",
)


def find_compiler(explicit: str | None) -> Path:
    if explicit:
        compiler = Path(explicit).expanduser()
    else:
        sdk_path = os.environ.get("WASI_SDK_PATH")
        candidates = []
        if sdk_path:
            candidates.append(Path(sdk_path) / "bin" / "clang")
        located = shutil.which("clang")
        if located:
            candidates.append(Path(located))
        compiler = next((candidate for candidate in candidates if candidate.is_file()), Path())
    if not compiler.is_file():
        raise FileNotFoundError(
            "WASI compiler not found. Set WASI_SDK_PATH or pass --compiler."
        )
    return compiler.resolve()


def build(compiler: Path, output_dir: Path) -> Path:
    output_dir.mkdir(parents=True, exist_ok=True)
    output = output_dir / "reaper_web_plan.wasm"
    manifest_path = output_dir / "reaper_web_package.v1.json"
    manifest = (
        json.loads(manifest_path.read_text(encoding="utf-8"))
        if manifest_path.is_file()
        else {
            "schema": "reaper.web.package.v1",
            "version": "1.0.0",
            "render_plan_schema": "reaper.web.render-plan.v1",
            "entry": "index.html",
        }
    )
    app_source = output_dir / "reaper_web_document.v1.c"
    app_metadata = manifest.get("native_application")
    handler_metadata = app_metadata.get("handler_source") if isinstance(app_metadata, dict) else None
    handler_source = output_dir / "reaper_web_handlers.v1.c"
    compile_sources = [str(ROOT / source) for source in WASM_SOURCES]
    required_exports = list(REQUIRED_EXPORTS)
    if app_metadata is not None:
        if not isinstance(app_metadata, dict) or app_metadata.get("abi") != "reaper.web.native-ui-plan/1":
            raise RuntimeError("native application metadata has an unsupported ABI")
        if app_metadata.get("c_source") != app_source.name or not app_source.is_file():
            raise FileNotFoundError("generated Reaper C17 application document is missing")
        actual_source_sha = hashlib.sha256(app_source.read_bytes()).hexdigest()
        if actual_source_sha != app_metadata.get("c_source_sha256"):
            raise RuntimeError("generated Reaper C17 application document failed SHA-256 verification")
        compile_sources.append(str(app_source))
        required_exports.extend((
            "reaper_web_app_abi_version",
            "reaper_web_app_application_id_ptr",
            "reaper_web_app_application_id_length",
            "reaper_web_app_signal_count",
            "reaper_web_app_binding_count",
            "reaper_web_app_route_count",
            "reaper_web_app_node_count",
            "reaper_web_app_handler_count",
            "reaper_web_app_instruction_capacity",
            "reaper_web_app_instruction_count",
            "reaper_web_app_plan_build",
            "reaper_web_app_node_name_ptr",
            "reaper_web_app_node_name_length",
            "reaper_web_app_handler_name_ptr",
            "reaper_web_app_handler_name_length",
        ))
    elif app_source.exists():
        raise RuntimeError("generated Reaper C17 application document has no verified package manifest entry")

    if handler_metadata is not None:
        if (
            not isinstance(handler_metadata, dict)
            or handler_metadata.get("abi") != "reaper.web.handler.scalar/1"
            or handler_metadata.get("handler_count", 0) < 1
            or handler_metadata.get("path") != handler_source.name
            or not handler_source.is_file()
        ):
            raise RuntimeError("generated Reaper handler module metadata is invalid")
        actual_handler_sha = hashlib.sha256(handler_source.read_bytes()).hexdigest()
        if actual_handler_sha != handler_metadata.get("sha256"):
            raise RuntimeError("generated Reaper handler module failed SHA-256 verification")
        compile_sources.append(str(handler_source))
        required_exports.extend((
            "reaper_web_handler_abi_version",
            "reaper_web_handler_count",
            "reaper_web_handler_dispatch",
        ))
    elif handler_source.exists():
        raise RuntimeError("generated Reaper handler module has no verified manifest entry")

    command = [
        str(compiler),
        "--target=wasm32-wasip1",
        "-std=c17",
        "-O2",
        "-Wall",
        "-Wextra",
        "-Wpedantic",
        "-Wconversion",
        "-Wshadow",
        "-Werror",
        "-I",
        str(ROOT / "include"),
        *compile_sources,
        "-Wl,--no-entry",
        "-Wl,--export-memory",
        "-Wl,--initial-memory=33554432",
        "-Wl,--max-memory=134217728",
        "-Wl,--strip-all",
        *(f"-Wl,--export={name}" for name in required_exports),
        "-lm",
        "-o",
        str(output),
    ]
    subprocess.run(command, cwd=ROOT, check=True)
    module = output.read_bytes()
    if len(module) < 8 or module[:4] != b"\x00asm" or module[4:8] != b"\x01\x00\x00\x00":
        raise RuntimeError("compiler output is not a valid WebAssembly 1.0 module")

    manifest["wasm"] = {
        "path": output.name,
        "sha256": hashlib.sha256(module).hexdigest(),
        "target": "wasm32-wasip1",
        "abi": "reaper.web.wasm/1",
    }
    if app_metadata is not None:
        manifest["native_application"]["wasm"] = {
            "path": output.name,
            "sha256": hashlib.sha256(module).hexdigest(),
            "target": "wasm32-wasip1",
            "abi": "reaper.web.native-ui-plan/1",
        }
    if handler_metadata is not None:
        manifest["native_application"]["handler_source"]["wasm"] = {
            "path": output.name,
            "sha256": hashlib.sha256(module).hexdigest(),
            "target": "wasm32-wasip1",
            "abi": "reaper.web.handler.scalar/1",
        }
    manifest_path.write_text(
        json.dumps(manifest, ensure_ascii=False, indent=2) + "\n",
        encoding="utf-8",
        newline="\n",
    )
    return output


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", help="WASI SDK clang path (defaults to WASI_SDK_PATH/bin/clang)")
    parser.add_argument("--output-dir", type=Path, default=ROOT / "build" / "web")
    args = parser.parse_args()

    try:
        compiler = find_compiler(args.compiler)
        output = build(compiler, args.output_dir.resolve())
    except (FileNotFoundError, subprocess.CalledProcessError, RuntimeError) as error:
        print(f"Reaper WebAssembly build failed: {error}", file=sys.stderr)
        return 1

    print(f"Built {output}")
    print(f"Bytes: {output.stat().st_size}")
    print(f"Compiler: {compiler}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
