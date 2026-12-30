from __future__ import annotations

import io
import subprocess
import sys
import unittest
from contextlib import redirect_stderr
from pathlib import Path

from reaper.cli import build_parser
from reaper.parser import parse


ROOT = Path(__file__).resolve().parents[1]


class BootstrapStage0RegressionTests(unittest.TestCase):
    def test_operator_flags_are_registered_once_and_are_mutually_exclusive(self) -> None:
        parser = build_parser()

        self.assertTrue(parser.parse_args(["--operators"]).operators)
        self.assertTrue(parser.parse_args(["--operators-json"]).operators_json)

        with redirect_stderr(io.StringIO()):
            with self.assertRaises(SystemExit) as raised:
                parser.parse_args(["--operators", "--operators-json"])
        self.assertEqual(raised.exception.code, 2)

    def test_function_and_control_flow_blocks_use_the_shared_block_parser(self) -> None:
        source = """
craft count_to(limit) {
    vary total := 0
    loop while total < limit {
        change total := total + 1
    }
    yield total
}
"""
        tree = parse(source)
        function = tree.children[0]
        self.assertEqual(function.kind, "function")
        self.assertEqual(function.children[0].kind, "block")
        self.assertEqual(function.children[0].children[1].kind, "while")

    def test_selfhost_compiler_pipeline_runs_and_emits_golden_markers(self) -> None:
        result = subprocess.run(
            [sys.executable, "-m", "reaper", "selfhost/compiler_pipeline.rpr"],
            cwd=ROOT,
            text=True,
            capture_output=True,
            check=False,
        )
        self.assertEqual(
            result.returncode,
            0,
            msg=f"self-hosted compiler pipeline failed:\n{result.stdout}\n{result.stderr}",
        )
        self.assertIn("SELFHOST_COMPILER_PIPELINE_OK", result.stdout)
        self.assertIn("SELFHOST_COMPILER_CFG_C17_OK", result.stdout)


if __name__ == "__main__":
    unittest.main()
