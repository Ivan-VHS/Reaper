from __future__ import annotations

import json
import unittest
from pathlib import Path

from reaper import Interpreter
from reaper.lexer import tokenize
from reaper.parser import parse


class SelfHostingBootstrapTests(unittest.TestCase):
    def _run_selfhost_program(self, relative_path: str, expected: str) -> None:
        program = Path(__file__).resolve().parents[1] / relative_path
        output: list[str] = []
        Interpreter(output=output.append).run(program.read_text(encoding="utf-8"), str(program))
        self.assertEqual(output, [expected])

    def test_reaper_written_lexer_runs_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/lexer.rpr", "SELFHOST_LEXER_OK")

    def test_reaper_written_parser_runs_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/parser.rpr", "SELFHOST_PARSER_OK")

    def test_reaper_frameworks_run_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/frameworks.rpr", "SELFHOST_FRAMEWORKS_OK")

    def test_reaper_compiler_core_runs_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/compiler_core.rpr", "SELFHOST_COMPILER_CORE_OK")


    def test_reaper_written_robotics_core_runs_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("stdlib/robotics_core.rpr", "ROBOTICS_CORE_OK")

if __name__ == "__main__":
    unittest.main()
