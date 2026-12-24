from __future__ import annotations

import json
import os
import shutil
import tempfile
import unittest
from pathlib import Path
from typing import Any

from reaper import Interpreter
from reaper.native_compiler import (\n    NativeCompileError,\n    NativeToolchainError,\n    build_executable,\n    compile_source,\n    find_c_compiler,\n)


ROOT = Path(__file__).resolve().parents[1]

PARITY_MANIFEST = json.loads(
    (ROOT / "tests/fixtures/backend-parity-seven.v1.json").read_text(encoding="utf-8")
)
SCENARIOS: tuple[tuple[str, str], ...] = tuple(
    (item["id"], item["source"]) for item in PARITY_MANIFEST["scenarios"]
)


def _copy(source: Path, destination: Path) -> Path:
    destination.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(source, destination)
    return destination


def _scenario_path(name: str, relative_path: str, temporary_root: Path) -> Path:
    source = ROOT / relative_path

    if name == "resource_reader":
        _copy(source, temporary_root / "read_fixture.rpr")
        _copy(
            ROOT / "examples/04-resources/data/settings.txt",
            temporary_root / "data/settings.txt",
        )
        return temporary_root / "read_fixture.rpr"

    if name == "device_audit":
        destination = temporary_root / "examples/device_audit.rpr"
        _copy(source, destination)
        _copy(
            ROOT / "examples/data/oplage-baseline.json",
            temporary_root / "examples/data/oplage-baseline.json",
        )
        _copy(
            ROOT / "examples/data/oplage-current.json",
            temporary_root / "examples/data/oplage-current.json",
        )
        return destination

    return source


def _run_scenario(name: str, relative_path: str, engine: str) -> dict[str, Any]:
    with tempfile.TemporaryDirectory(prefix=f"reaper-parity-{name}-") as folder:
        temporary_root = Path(folder)
        source_path = _scenario_path(name, relative_path, temporary_root)
        source = source_path.read_text(encoding="utf-8")
        previous_directory = Path.cwd()
        output: list[str] = []
        interpreter = Interpreter(output=output.append)

        try:
            os.chdir(temporary_root)
            value = interpreter.run(source, filename=str(source_path), engine=engine)
            report_path = temporary_root / "device-audit-report.json"
            effects: dict[str, Any] = {}
            if report_path.is_file():
                effects["device-audit-report.json"] = json.loads(
                    report_path.read_text(encoding="utf-8")
                )
            return {
                "status": "ok",
                "value_type": type(value).__name__,
                "value": repr(value),
                "output": tuple(output),
                "effects": effects,
            }
        except Exception as error:  # The normalized error is part of parity evidence.
            return {
                "status": "error",
                "value_type": None,
                "value": None,
                "output": tuple(output),
                "effects": {},
                "error": (type(error).__name__, str(error)),
            }
        finally:
            os.chdir(previous_directory)


def _run_native_scenario(
    name: str,
    relative_path: str,
    compiler: str,
) -> dict[str, Any]:
    with tempfile.TemporaryDirectory(prefix=f"reaper-native-parity-{name}-") as folder:
        temporary_root = Path(folder)
        source_path = _scenario_path(name, relative_path, temporary_root)
        source = source_path.read_text(encoding="utf-8")
        executable = temporary_root / ("program.exe" if os.name == "nt" else "program")
        try:
            build_executable(
                source, executable, filename=str(source_path), compiler=compiler
            )
            result = __import__("subprocess").run(
                [str(executable)], capture_output=True, text=True, check=False
            )
        except Exception as error:
            return {"status": "error", "output": (), "error": str(error)}
        return {
            "status": "ok" if result.returncode == 0 else "error",
            "output": tuple(result.stdout.splitlines()),
            "error": result.stderr.strip(),
        }


class SevenScenarioBackendParityTests(unittest.TestCase):
    """Differential tests for Reference Runtime, Bytecode VM and native AOT."""

    def test_reference_runtime_and_bytecode_vm_match_all_seven_scenarios(self) -> None:
        for name, relative_path in SCENARIOS:
            with self.subTest(scenario=name):
                reference = _run_scenario(name, relative_path, "treewalk")
                bytecode = _run_scenario(name, relative_path, "vm")
                self.assertEqual(reference["status"], "ok", reference.get("error"))
                self.assertEqual(bytecode["status"], "ok", bytecode.get("error"))
                self.assertEqual(reference, bytecode)

    def test_native_c17_executes_qualified_scenarios_and_fails_closed_on_rest(self) -> None:
        try:
            compiler = find_c_compiler()
        except NativeToolchainError:
            self.skipTest("GCC-compatible C compiler is not installed")

        for item in PARITY_MANIFEST["scenarios"]:
            name = item["id"]
            relative_path = item["source"]
            with self.subTest(scenario=name):
                self.assertEqual(item["reference"], "execute")
                self.assertEqual(item["bytecode"], "execute")
                source_path = ROOT / relative_path
                source = source_path.read_text(encoding="utf-8")

                if item["native"] == "execute":
                    reference = _run_scenario(name, relative_path, "treewalk")
                    native = _run_native_scenario(name, relative_path, compiler)
                    self.assertEqual(reference["status"], "ok", reference.get("error"))
                    self.assertEqual(native["status"], "ok", native.get("error"))
                    self.assertEqual(native["output"], reference["output"])
                    continue

                self.assertEqual(item["native"], "explicit_diagnostic")
                with self.assertRaises(NativeCompileError) as captured:
                    compile_source(source, filename=str(source_path))
                diagnostic = str(captured.exception)
                self.assertIn(str(source_path), diagnostic)
                self.assertIn("native compile error:", diagnostic)
                self.assertTrue(diagnostic.strip())


if __name__ == "__main__":
    unittest.main()
