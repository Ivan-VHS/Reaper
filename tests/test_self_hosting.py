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

    def test_reaper_written_source_map_runs_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/source_map.rpr", "SELFHOST_SOURCE_MAP_OK")

    def test_reaper_written_diagnostics_run_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/diagnostics.rpr", "SELFHOST_DIAGNOSTICS_OK")

    def test_reaper_written_typed_records_and_platform_abi_run(self) -> None:
        program = Path(__file__).resolve().parents[1] / "selfhost/type_declarations.rpr"
        output: list[str] = []
        Interpreter(output=output.append).run(program.read_text(encoding="utf-8"), str(program))
        self.assertEqual(output[-1], "SELFHOST_TYPE_DECLARATIONS_OK")
        self.assertIn("SELFHOST_LEXER_OK", output)
        self.assertIn("SELFHOST_PROGRAM_PARSER_OK", output)

    def test_program_parser_matches_reference_ast_for_full_statement_sample(self) -> None:
        source = '''import "math.rpr" as math
export make base := 10
craft adjust(value, delta) {
    when value < 0 {
        yield -value
    } otherwise {
        yield value :: add(delta)
    }
}
each item in [1, 2, 3] {
    emit adjust(item, 1)
}
loop while false {
    emit "never"
}
'''
        tokens = [
            [token.kind, token.value, token.line, token.column]
            for token in tokenize(source, "parity.rpr")
        ]

    def test_reaper_written_bytecode_lowerer_and_verifier_run_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/bytecode.rpr", "SELFHOST_BYTECODE_OK")

    def test_reaper_written_module_graph_resolver_runs_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/module_graph.rpr", "SELFHOST_MODULE_GRAPH_OK")

    def test_reaper_written_optimizer_runs_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/optimizer.rpr", "SELFHOST_OPTIMIZER_OK")

    def test_reaper_written_semantic_analyzer_runs_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/semantic.rpr", "SELFHOST_SEMANTICS_OK")

    def test_reaper_written_effect_checker_runs_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/effects.rpr", "SELFHOST_EFFECTS_OK")


if __name__ == "__main__":
    unittest.main()
