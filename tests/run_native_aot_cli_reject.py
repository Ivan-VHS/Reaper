#!/usr/bin/env python3
"""Assert that the Reaper native AOT CLI rejects unsupported source without output."""

from __future__ import annotations

import pathlib
import subprocess
import sys


def main() -> int:
    if len(sys.argv) != 4:
        print(
            "usage: run_native_aot_cli_reject.py <compiler> <source.rpr> <output.elf>",
            file=sys.stderr,
        )
        return 2

    compiler = pathlib.Path(sys.argv[1])
    source = pathlib.Path(sys.argv[2])
    output = pathlib.Path(sys.argv[3])
    output.unlink(missing_ok=True)

    result = subprocess.run(
        [str(compiler), str(source), "-o", str(output)],
        stdin=subprocess.DEVNULL,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
        check=False,
        timeout=5,
    )
    if result.returncode == 0:
        raise RuntimeError("unsupported Reaper source unexpectedly compiled")
    if "unsupported" not in result.stderr.lower():
        raise RuntimeError(f"expected an unsupported diagnostic, got: {result.stderr!r}")
    if output.exists():
        raise RuntimeError("failed native compilation left a partial executable behind")

    original_source = source.read_bytes()
    same_path = subprocess.run(
        [str(compiler), str(source), "-o", str(source)],
        stdin=subprocess.DEVNULL,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
        check=False,
        timeout=5,
    )
    if same_path.returncode == 0:
        raise RuntimeError("native AOT CLI allowed the output to overwrite its source")
    if source.read_bytes() != original_source:
        raise RuntimeError("native AOT CLI modified the source while rejecting an aliased output path")

    print("Reaper native AOT CLI: unsupported source and source/output aliases rejected")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
