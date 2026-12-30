from __future__ import annotations

import json
import os
import subprocess
import tempfile
import unittest
from pathlib import Path
from typing import Any

from reaper.ir import IRFunction, lower
from reaper.compiler import compile_source
from reaper.diagnostics import diagnostic_to_dict
from reaper.language_service import LanguageService
from reaper.native_compiler import (
    NativeToolchainError,
    build_executable,
    find_c_compiler,
)
from reaper.parser import Node, parse
from reaper.lexer import tokenize
from reaper.errors import LexError
from reaper.runtime import Interpreter


ROOT = Path(__file__).resolve().parents[1]
MANIFEST_PATH = ROOT / "conformance" / "manifest.v1.json"


def _json_value(value: Any) -> Any:
    if value is None or type(value) in (str, int, float, bool):
        return value
    if isinstance(value, tuple):
        return [_json_value(item) for item in value]
    raise TypeError(f"unsupported golden value: {type(value).__name__}")


def _ast_projection(node: Node) -> dict[str, Any]:
    return {
        "kind": node.kind,
        "value": _json_value(node.value),
        "children": [_ast_projection(child) for child in (node.children or [])],
    }


def _ir_argument(value: Any) -> Any:
    if isinstance(value, IRFunction):
        return {
            "name": value.name,
            "parameters": list(value.parameters),
            "code": [_ir_instruction(item) for item in value.code],
        }
    return _json_value(value)


def _ir_instruction(instruction: Any) -> dict[str, Any]:
    return {"op": instruction.op, "argument": _ir_argument(instruction.argument)}


class SemanticConformanceTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.manifest = json.loads(MANIFEST_PATH.read_text(encoding="utf-8"))
        try:
            cls.c_compiler: str | None = find_c_compiler()
        except NativeToolchainError:
            cls.c_compiler = None

    def test_manifest_contract_and_unique_ids(self) -> None:
        self.assertEqual(self.manifest["schema"], "reaper.conformance/v1")
        self.assertEqual(self.manifest["semantic_core"], "reaper.semantic-core/v1")
        cases = self.manifest["cases"]
        ids = [case["id"] for case in cases]
        self.assertEqual(len(ids), len(set(ids)))
        self.assertGreaterEqual(len(cases), 1)
        for case in cases:
            self.assertTrue(case["features"], case["id"])
            native = case["native"]
            self.assertIsInstance(native["supported"], bool)
            if not native["supported"]:
                self.assertTrue(native["reason"], case["id"])

    def test_treewalk_and_vm_match_every_fixture(self) -> None:
        for case in self.manifest["cases"]:
            with self.subTest(case=case["id"]):
                observed: dict[str, Any] = {}
                for engine in ("treewalk", "vm"):
                    output: list[str] = []
                    if "expected_error" in case:
                        with self.assertRaises(Exception) as raised:
                            Interpreter(output=output.append).run(
                                case["source"],
                                f"conformance/{case['id']}.rpr",
                                engine=engine,
                            )
                        error_type = type(raised.exception).__name__
                        error_text = str(raised.exception)
                        self.assertEqual(error_type, case["expected_error"]["class"])
                        self.assertIn(case["expected_error"]["message_contains"], error_text)
                        observed[engine] = (error_type, error_text)
                    else:
                        result = Interpreter(output=output.append).run(
                            case["source"],
                            f"conformance/{case['id']}.rpr",
                            engine=engine,
                        )
                        self.assertEqual(output, case["expected_stdout"])
                        self.assertIsNone(result)
                        observed[engine] = tuple(output)
                self.assertEqual(observed["treewalk"], observed["vm"])

    def test_ast_and_ir_golden_projections(self) -> None:
        for case in self.manifest["cases"]:
            if "expected_ast" not in case and "expected_ir" not in case:
                continue
            with self.subTest(case=case["id"]):
                tree = parse(case["source"], f"conformance/{case['id']}.rpr")
                module = lower(tree, f"conformance/{case['id']}.rpr")
                if "expected_ast" in case:
                    self.assertEqual(_ast_projection(tree), case["expected_ast"])
                if "expected_ir" in case:
                    self.assertEqual(
                        [_ir_instruction(item) for item in module.code],
                        case["expected_ir"],
                    )

    def test_core_flow_operator_has_no_pipe_alias(self) -> None:
        tokens = tokenize("emit [1, 2, 3] :: sum()\\n")
        self.assertTrue(any(token.value == "::" for token in tokens))
        with self.assertRaises(LexError):
            tokenize("emit [1, 2, 3] |> sum()\\n")

    def test_diagnostics_match_compiler_interpreter_and_editor(self) -> None:
        for case in self.manifest["cases"]:
            expected = case.get("expected_diagnostic")
            if expected is None:
                continue
            filename = "conformance/" + case["id"] + ".rpr"
            actions = (
                ("interpreter", lambda: Interpreter().run(
                    case["source"], filename, engine="treewalk"
                )),
                ("compiler", lambda: compile_source(
                    case["source"], filename, strict=True
                )),
            )
            for producer, action in actions:
                with self.subTest(case=case["id"], producer=producer):
                    try:
                        action()
                    except Exception as error:
                        actual = diagnostic_to_dict(error)
                    else:
                        self.fail(producer + " accepted an invalid conformance fixture")
                    for field in ("stage", "code", "severity"):
                        self.assertEqual(actual[field], expected[field])
                    if expected.get("requires_source_span"):
                        self.assertIsInstance(actual.get("span"), dict)
                        self.assertGreaterEqual(actual["span"]["line"], 1)
                        self.assertGreaterEqual(actual["span"]["column"], 1)

            service = LanguageService(workers=1)
            uri = "file:///workspace/" + filename
            try:
                service.open(uri, case["source"])
                analysis = service.analyze(uri)
                editor_errors = [
                    item for item in analysis.diagnostics
                    if item.severity == "error"
                ]
                self.assertEqual(len(editor_errors), 1, analysis.diagnostics)
                editor = editor_errors[0]
                self.assertEqual(editor.stage, expected["stage"])
                self.assertEqual(editor.code, expected["code"])
                self.assertEqual(editor.severity, expected["severity"])
                if expected.get("requires_source_span"):
                    self.assertIsNotNone(editor.source_span)
                    self.assertGreaterEqual(editor.source_span.line, 1)
                    self.assertGreaterEqual(editor.source_span.column, 1)
            finally:
                service.shutdown()

    def test_native_supported_fixtures_match_expected_observables(self) -> None:
        if self.c_compiler is None:
            self.skipTest("no GCC/Clang-compatible C compiler is available")
        supported = [case for case in self.manifest["cases"] if case["native"]["supported"]]
        self.assertTrue(supported, "manifest must define at least one native-supported case")
        for case in supported:
            with self.subTest(case=case["id"]), tempfile.TemporaryDirectory(prefix="reaper-conformance-") as folder:
                executable = Path(folder) / ("fixture.exe" if os.name == "nt" else "fixture")
                build_executable(
                    case["source"],
                    executable,
                    filename=f"conformance/{case['id']}.rpr",
                    compiler=self.c_compiler,
                )
                result = subprocess.run(
                    [str(executable)],
                    capture_output=True,
                    text=True,
                    encoding="utf-8",
                    check=False,
                )
                self.assertEqual(result.returncode, case["expected_exit_code"], result.stderr)
                expected_stdout = "".join(f"{line}\n" for line in case["expected_stdout"])
                self.assertEqual(result.stdout, expected_stdout)
                self.assertEqual(result.stderr, "")


if __name__ == "__main__":
    unittest.main()
