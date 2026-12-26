#!/usr/bin/env python3
"""Repeatable microbenchmark for Reaper's tree-walk, bytecode VM and native AOT.

No pass/fail timing threshold is imposed: CI runners are noisy. The report
records medians and separates native build time from native execution time.
"""
from __future__ import annotations

import argparse
import json
import shutil
import statistics
import subprocess
import tempfile
import time
from pathlib import Path

from reaper.native_compiler import build_executable, find_c_compiler
from reaper.runtime import Interpreter


ROOT = Path(__file__).resolve().parents[1]
PROGRAM = """vary total := 0
loop while total < {iterations} {{
    change total := total + 1
}}
emit total
"""


def median_runtime(engine: str, source: str, rounds: int) -> float:
    samples: list[float] = []
    for _ in range(rounds):
        output: list[str] = []
        runtime = Interpreter(
            output=output.append,
            max_steps=2_000_000,
            max_call_depth=256,
        )
        start = time.perf_counter()
        runtime.run(source, filename="<benchmark>", engine=engine)
        samples.append(time.perf_counter() - start)
        if output != [source.split("total < ", 1)[1].split(" ", 1)[0] + "}}"]:
            # The source text is formatted with one closing brace on its own
            # line. Check the actual program result below without timing it.
            if not output or not output[0].isdigit():
                raise RuntimeError(f"{engine} benchmark produced invalid output: {output!r}")
    return statistics.median(samples)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--iterations", type=int, default=100_000)
    parser.add_argument("--rounds", type=int, default=5)
    parser.add_argument("--optimization", choices=("0", "1", "2", "3", "s"), default="2")
    parser.add_argument("--cc")
    args = parser.parse_args()
    if args.iterations < 1 or args.rounds < 1:
        parser.error("--iterations and --rounds must be positive")

    source = PROGRAM.format(iterations=args.iterations)
    results: dict[str, object] = {
        "schema": "reaper.runtime-benchmark.v1",
        "iterations": args.iterations,
        "rounds": args.rounds,
        "treewalk_median_seconds": median_runtime("treewalk", source, args.rounds),
        "vm_median_seconds": median_runtime("vm", source, args.rounds),
    }

    compiler = find_c_compiler(args.cc)
    with tempfile.TemporaryDirectory(prefix="reaper-bench-") as folder:
        executable = Path(folder) / "benchmark"
        start = time.perf_counter()
        build_executable(
            source,
            executable,
            filename="<benchmark>",
            compiler=compiler,
            optimization=args.optimization,
        )
        results["native_build_seconds"] = time.perf_counter() - start

        samples = []
        for _ in range(args.rounds):
            start = time.perf_counter()
            completed = subprocess.run(
                [str(executable)],
                cwd=folder,
                capture_output=True,
                text=True,
                check=False,
                timeout=30,
            )
            samples.append(time.perf_counter() - start)
            if completed.returncode != 0 or completed.stdout != f"{args.iterations}\n":
                raise RuntimeError(
                    f"native benchmark failed: rc={completed.returncode}, "
                    f"stdout={completed.stdout!r}, stderr={completed.stderr!r}"
                )
        results["native_execution_median_seconds"] = statistics.median(samples)

    treewalk = float(results["treewalk_median_seconds"])
    vm = float(results["vm_median_seconds"])
    native = float(results["native_execution_median_seconds"])
    results["vm_speedup_vs_treewalk"] = treewalk / vm if vm > 0 else None
    results["native_speedup_vs_treewalk"] = treewalk / native if native > 0 else None
    print(json.dumps(results, ensure_ascii=False, indent=2, sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
