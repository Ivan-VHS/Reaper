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
        "-fvisibility=hidden",
        "-I",
        str(ROOT / "include"),
        *(str(ROOT / source) for source in WASM_SOURCES),
        "-Wl,--no-entry",
        "-Wl,--export-memory",
        "-Wl,--initial-memory=16777216",
        "-Wl,--max-memory=134217728",
        "-Wl,--strip-all",
        *(f"-Wl,--export={name}" for name in REQUIRED_EXPORTS),
        "-lm",
        "-o",
        str(output),
    ]
    subprocess.run(command, cwd=ROOT, check=True)
    module = output.read_bytes()
    if len(module) < 8 or module[:4] != b"\x00asm" or module[4:8] != b"\x01\x00\x00\x00":
        raise RuntimeError("compiler output is not a valid WebAssembly 1.0 module")

    manifest_path = output_dir / "reaper_web_package.v1.json"
    if manifest_path.is_file():
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    else:
        manifest = {
            "schema": "reaper.web.package.v1",
            "version": "1.0.0",
            "render_plan_schema": "reaper.web.render-plan.v1",
            "entry": "index.html",
        }
    manifest["wasm"] = {
        "path": output.name,
        "sha256": hashlib.sha256(module).hexdigest(),
        "target": "wasm32-wasip1",
        "abi": "reaper.web.wasm/1",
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
