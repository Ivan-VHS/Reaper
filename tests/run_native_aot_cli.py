#!/usr/bin/env python3
"""Run a static ELF image emitted by reaper-native-aot."""

from __future__ import annotations

import os
import pathlib
import subprocess
import sys


def main() -> int:
    if len(sys.argv) != 2:
        print("usage: run_native_aot_cli.py <image.elf>", file=sys.stderr)
        return 2
    if sys.platform != "linux" or os.uname().machine not in {"x86_64", "amd64"}:
        print("Reaper native AOT CLI execution requires Linux x86-64", file=sys.stderr)
        return 2

    image = pathlib.Path(sys.argv[1])
    if not image.is_file():
        raise FileNotFoundError(f"native AOT image is missing: {image}")
    image.chmod(0o700)
    result = subprocess.run(
        [str(image)],
        stdin=subprocess.DEVNULL,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        check=False,
        timeout=5,
    )
    if result.returncode != 42:
        raise RuntimeError(
            f"expected process exit status 42, got {result.returncode}; "
            f"stderr={result.stderr.decode(errors='replace')!r}"
        )
    print("Reaper native AOT CLI: source compiled and executable ran successfully")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
