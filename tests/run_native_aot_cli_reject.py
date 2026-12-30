#!/usr/bin/env python3
"""Assert that the Reaper native AOT CLI rejects unsupported source without output."""

from __future__ import annotations

import pathlib
import subprocess
import sys
import tempfile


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

    with tempfile.TemporaryDirectory(prefix="reaper-aot-input-") as temporary:
        temporary_path = pathlib.Path(temporary)
        nul_source = temporary_path / "embedded-nul.rpr"
        nul_output = temporary_path / "embedded-nul.elf"
        nul_source.write_bytes(b"20 + 22\\x00 + 100")
        embedded_nul = subprocess.run(
            [str(compiler), str(nul_source), "-o", str(nul_output)],
            stdin=subprocess.DEVNULL,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
            check=False,
            timeout=5,
        )
        if embedded_nul.returncode == 0:
            raise RuntimeError("native AOT CLI silently truncated source at an embedded NUL byte")
        if nul_output.exists():
            raise RuntimeError("embedded-NUL source unexpectedly produced an executable")

        alias_path = temporary_path / "source-alias.rpr"
        alias_path.symlink_to(source.resolve())
        aliased_output = subprocess.run(
            [str(compiler), str(source), "-o", str(alias_path)],
            stdin=subprocess.DEVNULL,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
            check=False,
            timeout=5,
        )
        if aliased_output.returncode == 0:
            raise RuntimeError("native AOT CLI allowed a symlink output to overwrite its source")
        if source.read_bytes() != original_source:
            raise RuntimeError("native AOT CLI changed the source through a symlink output")

    print("Reaper native AOT CLI: unsupported, malformed and aliased inputs rejected")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
