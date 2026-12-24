#!/usr/bin/env python3
"""Unified entry point for every existing Reaper golden/conformance runner.

The backend-specific runners remain focused adapters; this file is the only
supported top-level command and produces one stable aggregate report.
"""
from __future__ import annotations

import argparse
import json
import os
import re
import shutil
import subprocess
import sys
import time
from pathlib import Path
from typing import Any, Callable

SCHEMA = "reaper.golden-runner/v1"
SELFHOST_SENTINEL = "REAPER_NATIVE_TEST_RUNNER_V1:PASS"
MAX_LOG_CHARS = 40_000


def project_root() -> Path:
    return Path(__file__).resolve().parents[1]


def _bounded_log(value: str) -> tuple[str, bool]:
    if len(value) <= MAX_LOG_CHARS:
        return value, False
    return value[:MAX_LOG_CHARS] + "\n...[truncated]", True


def _base_result(name: str, command: list[str]) -> dict[str, Any]:
    return {
        "name": name,
        "status": "failed",
        "command": command,
        "exit_code": None,
        "duration_ms": 0,
        "stdout": "",
        "stderr": "",
        "log_truncated": False,
        "report": None,
        "error": None,
    }


def run_command(
    name: str,
    command: list[str],
    root: Path,
    timeout_seconds: float,
    validate: Callable[[str, str, int], tuple[bool, Any, str | None]] | None = None,
) -> dict[str, Any]:
    result = _base_result(name, command)
    started = time.monotonic()
    env = os.environ.copy()
    env.setdefault("PYTHONUTF8", "1")
    env.setdefault("PYTHONIOENCODING", "utf-8")

    try:
        completed = subprocess.run(
            command,
            cwd=root,
            env=env,
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=timeout_seconds,
            check=False,
        )
        stdout, stdout_cut = _bounded_log(completed.stdout)
        stderr, stderr_cut = _bounded_log(completed.stderr)
        result.update(
            exit_code=completed.returncode,
            stdout=stdout,
            stderr=stderr,
            log_truncated=stdout_cut or stderr_cut,
        )
        passed = completed.returncode == 0
        report: Any = None
        error: str | None = None
        if validate is not None:
            valid, report, error = validate(completed.stdout, completed.stderr, completed.returncode)
            passed = passed and valid
        result.update(
            status="passed" if passed else "failed",
            report=report,
            error=error,
        )
    except FileNotFoundError as exc:
        result["error"] = f"Executable not found: {exc.filename}"
    except subprocess.TimeoutExpired as exc:
        result["exit_code"] = 124
        out = exc.stdout.decode("utf-8", "replace") if isinstance(exc.stdout, bytes) else (exc.stdout or "")
        err = exc.stderr.decode("utf-8", "replace") if isinstance(exc.stderr, bytes) else (exc.stderr or "")
        result["stdout"], out_cut = _bounded_log(out)
        result["stderr"], err_cut = _bounded_log(err)
        result["log_truncated"] = out_cut or err_cut
        result["error"] = f"Timed out after {timeout_seconds:g} seconds"
    except OSError as exc:
        result["error"] = f"Could not run command: {exc}"
    finally:
        result["duration_ms"] = round((time.monotonic() - started) * 1000)
    return result


def validate_c17_report(stdout: str, _stderr: str, exit_code: int) -> tuple[bool, Any, str | None]:
    try:
        report = json.loads(stdout)
    except json.JSONDecodeError as exc:
        return False, None, f"C17 runner did not emit valid JSON: {exc}"

    summary = report.get("summary") if isinstance(report, dict) else None
    results = report.get("results") if isinstance(report, dict) else None
    if not isinstance(summary, dict) or not isinstance(results, list):
        return False, report, "C17 JSON report is missing summary/results"

    try:
        passed = int(summary["passed"])
        failed = int(summary["failed"])
        total = int(summary["total"])
    except (KeyError, TypeError, ValueError):
        return False, report, "C17 JSON report has an invalid summary"

    if passed < 0 or failed < 0 or total < 0 or passed + failed != total:
        return False, report, "C17 JSON report summary is internally inconsistent"
    if len(results) != total:
        return False, report, "C17 JSON report total does not match result count"
    if any(not isinstance(item, dict) or item.get("passed") is not True for item in results):
        return False, report, "At least one C17 golden case failed"
    if exit_code != 0 or failed != 0 or passed != total:
        return False, report, "C17 runner returned failure or reported failed cases"
    return True, report, None


def validate_selfhost_report(stdout: str, stderr: str, exit_code: int) -> tuple[bool, Any, str | None]:
    combined = stdout + "\n" + stderr
    if exit_code != 0:
        return False, {"sentinel_seen": SELFHOST_SENTINEL in combined}, "Reaper-native test runner returned a non-zero exit code"
    if SELFHOST_SENTINEL not in combined:
        return False, {"sentinel_seen": False}, "Reaper-native test runner did not emit its success sentinel"
    return True, {"sentinel_seen": True}, None


def validate_python_conformance(stdout: str, stderr: str, exit_code: int) -> tuple[bool, Any, str | None]:
    combined = stdout + "\n" + stderr
    match = re.search(r"Ran\s+(\d+)\s+tests?", combined)
    count = int(match.group(1)) if match else None
    report = {"tests_run": count, "unittest_ok": "\nOK\n" in combined or combined.rstrip().endswith("OK")}
    if exit_code != 0:
        return False, report, "Python semantic conformance tests failed"
    if count is None:
        return False, report, "Could not verify unittest test count from output"
    if not report["unittest_ok"]:
        return False, report, "Python unittest output did not contain the OK summary"
    return True, report, None


def find_c17_runner(root: Path, override: str | None, build_dir: Path) -> Path | None:
    if override:
        candidate = Path(override)
        if not candidate.is_absolute():
            candidate = root / candidate
        return candidate if candidate.is_file() else None

    names = [
        "reaper-frontend-golden-tests",
        "reaper-frontend-golden-tests.exe",
    ]
    folders = [
        build_dir,
        build_dir / "Release",
        build_dir / "Debug",
        build_dir / "RelWithDebInfo",
        build_dir / "MinSizeRel",
    ]
    for folder in folders:
        for name in names:
            candidate = folder / name
            if candidate.is_file():
                return candidate
    return None


def skipped_result(name: str, reason: str) -> dict[str, Any]:
    result = _base_result(name, [])
    result.update(status="skipped", error=reason)
    return result


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Run all Reaper golden suites through one command and one aggregate report."
    )
    parser.add_argument("--c17-runner", help="Path to an already-built reaper-frontend-golden-tests executable")
    parser.add_argument("--build", action="store_true", help="Build the C17 golden target when it is not present")
    parser.add_argument("--build-dir", default="build", help="CMake build directory (default: build)")
    parser.add_argument("--timeout", type=float, default=300.0, help="Timeout per suite in seconds (default: 300)")
    parser.add_argument("--skip-c17", action="store_true", help="Skip the native C17 expression/AST suite")
    parser.add_argument("--skip-selfhost", action="store_true", help="Skip the Reaper-authored selfhost suite")
    parser.add_argument("--skip-conformance", action="store_true", help="Skip Python tree-walk/VM/AST/IR conformance")
    parser.add_argument("--json", action="store_true", help="Print the aggregate JSON report")
    parser.add_argument("--output", help="Write the aggregate JSON report to this path")
    parser.add_argument("--verbose", action="store_true", help="Print suite output, including successful logs")
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    if args.timeout <= 0:
        print("error: --timeout must be greater than zero", file=sys.stderr)
        return 2

    root = project_root()
    build_dir = Path(args.build_dir)
    if not build_dir.is_absolute():
        build_dir = root / build_dir

    suites: list[dict[str, Any]] = []

    c17_path = find_c17_runner(root, args.c17_runner, build_dir)
    if args.skip_c17:
        suites.append(skipped_result("native-c17-frontend", "Skipped by --skip-c17"))
    else:
        if c17_path is None and args.build:
            cmake = shutil.which("cmake")
            if cmake is None:
                build_result = _base_result(
                    "native-c17-build",
                    ["cmake", "--build", str(build_dir), "--target", "reaper-frontend-golden-tests"],
                )
                build_result["error"] = "cmake was not found on PATH"
                suites.append(build_result)
            else:
                cache_file = build_dir / "CMakeCache.txt"
                if not cache_file.is_file():
                    configure_result = run_command(
                        "native-c17-configure",
                        [cmake, "-S", str(root), "-B", str(build_dir), "-DREAPER_BUILD_TESTS=ON"],
                        root,
                        args.timeout,
                    )
                    suites.append(configure_result)
                    if configure_result["status"] != "passed":
                        build_result = _base_result(
                            "native-c17-build",
                            [cmake, "--build", str(build_dir), "--target", "reaper-frontend-golden-tests"],
                        )
                        build_result["error"] = "CMake configuration failed; native build was not attempted"
                        suites.append(build_result)
                        c17_path = None
                    else:
                        build_result = run_command(
                            "native-c17-build",
                            [cmake, "--build", str(build_dir), "--target", "reaper-frontend-golden-tests", "--parallel"],
                            root,
                            args.timeout,
                        )
                        suites.append(build_result)
                        c17_path = find_c17_runner(root, args.c17_runner, build_dir)
                else:
                    build_result = run_command(
                        "native-c17-build",
                        [cmake, "--build", str(build_dir), "--target", "reaper-frontend-golden-tests", "--parallel"],
                        root,
                        args.timeout,
                    )
                    suites.append(build_result)
                    c17_path = find_c17_runner(root, args.c17_runner, build_dir)

        if c17_path is None:
            missing = _base_result("native-c17-frontend", [])
            missing["error"] = (
                "C17 golden executable was not found. Configure/build with "
                "cmake -S . -B build -DREAPER_BUILD_TESTS=ON and "
                "cmake --build build --target reaper-frontend-golden-tests, "
                "or pass --c17-runner."
            )
            suites.append(missing)
        else:
            suites.append(run_command(
                "native-c17-frontend",
                [str(c17_path), "--json"],
                root,
                args.timeout,
                validate_c17_report,
            ))

    if args.skip_selfhost:
        suites.append(skipped_result("reaper-selfhost", "Skipped by --skip-selfhost"))
    else:
        suites.append(run_command(
            "reaper-selfhost",
            [sys.executable, "-m", "reaper", "selfhost/reaper_test_runner.rpr"],
            root,
            args.timeout,
            validate_selfhost_report,
        ))

    if args.skip_conformance:
        suites.append(skipped_result("semantic-conformance", "Skipped by --skip-conformance"))
    else:
        suites.append(run_command(
            "semantic-conformance",
            [sys.executable, "-m", "unittest", "tests.test_conformance", "-v"],
            root,
            args.timeout,
            validate_python_conformance,
        ))

    passed = sum(item["status"] == "passed" for item in suites)
    failed = sum(item["status"] == "failed" for item in suites)
    skipped = sum(item["status"] == "skipped" for item in suites)
    report = {
        "schema": SCHEMA,
        "repository": "Ivan-VHS/Reaper",
        "summary": {"passed": passed, "failed": failed, "skipped": skipped, "total": len(suites)},
        "suites": suites,
    }

    if args.output:
        output_path = Path(args.output)
        if not output_path.is_absolute():
            output_path = root / output_path
        output_path.parent.mkdir(parents=True, exist_ok=True)
        temporary = output_path.with_name(output_path.name + ".tmp")
        temporary.write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        temporary.replace(output_path)

    if args.json:
        print(json.dumps(report, ensure_ascii=False, indent=2))
    else:
        print("REAPER UNIFIED GOLDEN RUNNER v1")
        print(f"Suites: {passed} passed, {failed} failed, {skipped} skipped, {len(suites)} total")
        for item in suites:
            mark = {"passed": "PASS", "failed": "FAIL", "skipped": "SKIP"}[item["status"]]
            duration = item.get("duration_ms", 0)
            print(f"[{mark}] {item['name']} ({duration} ms)")
            if item.get("error"):
                print(f"  {item['error']}")
            if args.verbose:
                if item.get("stdout"):
                    print(item["stdout"].rstrip())
                if item.get("stderr"):
                    print(item["stderr"].rstrip(), file=sys.stderr)
        if args.output:
            print(f"JSON report: {Path(args.output)}")

    return 0 if failed == 0 and passed > 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
