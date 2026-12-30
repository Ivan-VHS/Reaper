#!/usr/bin/env python3
"""Execute static ELF64 images produced directly from Reaper expression source."""

from __future__ import annotations

import os
import pathlib
import subprocess
import sys


CASES = (
    ("answer.elf", 42),
    ("negative.elf", 172),
    ("composed.elf", 77),
    ("overflow.elf", 1),
)


def main() -> int:
    if len(sys.argv) != 2:
        print("usage: run_native_expression_elf64.py <fixture-directory>", file=sys.stderr)
        return 2
    if sys.platform != "linux" or os.uname().machine not in {"x86_64", "amd64"}:
        print("native Reaper ELF execution requires Linux x86-64", file=sys.stderr)
        return 2

    fixture_dir = pathlib.Path(sys.argv[1])
    for filename, expected_status in CASES:
        image = fixture_dir / filename
        if not image.is_file():
            raise FileNotFoundError(f"Reaper executable image is missing: {image}")
        image.chmod(0o700)
        result = subprocess.run(
            [str(image)],
            stdin=subprocess.DEVNULL,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            check=False,
            timeout=5,
        )
        if result.returncode != expected_status:
            raise RuntimeError(
                f"{filename}: expected exit status {expected_status}, "
                f"got {result.returncode}; stderr={result.stderr.decode(errors='replace')!r}"
            )
    print(f"Reaper native AOT: {len(CASES)} static ELF64 programs executed successfully")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
