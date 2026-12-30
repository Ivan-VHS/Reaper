#!/usr/bin/env python3
"""Link and execute objects emitted by Reaper's direct x86-64 backend."""

from __future__ import annotations

import pathlib
import subprocess
import sys
import tempfile


HARNESS_TEMPLATE = r"""
#include <stdint.h>

extern int32_t reaper_native_entry(uint64_t *result);

int main(void) {
    const uint64_t sentinel = UINT64_C(0x1122334455667788);
    uint64_t result = sentinel;

    if (reaper_native_entry(0) == 0) {
        return 10;
    }

    int32_t status = reaper_native_entry(&result);
    if (status != EXPECTED_STATUS) {
        return 11;
    }
    if (result != EXPECTED_RESULT) {
        return 12;
    }
    return 0;
}
"""


def check_case(
    compiler: str,
    fixture_dir: pathlib.Path,
    object_name: str,
    expected_status: int,
    expected_result: str,
) -> None:
    object_path = fixture_dir / object_name
    if not object_path.is_file():
        raise FileNotFoundError(f"native object fixture is missing: {object_path}")

    with tempfile.TemporaryDirectory(prefix="reaper-native-x64-") as temporary:
        work = pathlib.Path(temporary)
        source_path = work / "harness.c"
        executable_path = work / "native-check"

        harness = HARNESS_TEMPLATE.replace(
            "EXPECTED_STATUS", str(expected_status)
        ).replace("EXPECTED_RESULT", expected_result)

        source_path.write_text(harness, encoding="utf-8")

        command = [
            compiler,
            "-std=c17",
            "-Wall",
            "-Wextra",
            "-Werror",
            str(source_path),
            str(object_path),
            "-Wl,-z,noexecstack",
            "-o",
            str(executable_path),
        ]
        subprocess.run(command, check=True, text=True, capture_output=True)
        subprocess.run([str(executable_path)], check=True, text=True, capture_output=True)


def main() -> int:
    if len(sys.argv) != 3:
        print(
            "usage: run_native_x86_64_backend.py <C-compiler> <fixture-directory>",
            file=sys.stderr,
        )
        return 2

    compiler = sys.argv[1]
    fixture_dir = pathlib.Path(sys.argv[2])

    cases = [
        ("add-i64.o", 0, "UINT64_C(42)"),
        ("u32-mul-div.o", 0, "UINT64_C(60)"),
        ("i64-overflow.o", 1, "UINT64_C(0x1122334455667788)"),
        ("u32-div-zero.o", 1, "UINT64_C(0x1122334455667788)"),
        ("product-ai-data.o", 0, "UINT64_C(42)"),
        ("cloud-backend.o", 0, "UINT64_C(256)"),
        ("fullstack-devtools.o", 0, "UINT64_C(73)"),
        ("systems-security.o", 0, "UINT64_C(4096)"),
        ("enterprise-fintech.o", 0, "UINT64_C(100000)"),
    ]

    for object_name, expected_status, expected_result in cases:
        check_case(
            compiler,
            fixture_dir,
            object_name,
            expected_status,
            expected_result,
        )

    print(f"native x86-64 execution: {len(cases)} linked objects passed (including five domain canaries)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
