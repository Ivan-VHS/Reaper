"""Cross-frontend parser contract and precedence regression tests."""

from __future__ import annotations

import json
import subprocess
import sys
import unittest
from pathlib import Path

from reaper.parser import parse
from reaper.parser_contract_generated import (
    PRECEDENCE_V1,
    PRECEDENCE_V2,
    RIGHT_ASSOCIATIVE_V1,
    RIGHT_ASSOCIATIVE_V2,
    is_right_associative,
)


ROOT = Path(__file__).resolve().parents[1]
CONTRACT = ROOT / "grammar" / "reaper_frontend_contract.v1.json"


class ParserContractTests(unittest.TestCase):
    def test_generated_frontend_adapters_are_current(self) -> None:
        result = subprocess.run(
            [sys.executable, "tools/generate_parser_contract.py", "--check"],
            cwd=ROOT,
            check=False,
            capture_output=True,
            text=True,
        )
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)

    def test_python_tables_match_the_authoritative_contract(self) -> None:
        contract = json.loads(CONTRACT.read_text(encoding="utf-8"))
        self.assertEqual(PRECEDENCE_V1, contract["python_profiles"]["reaper.syntax/implemented-v1"])
        self.assertEqual(PRECEDENCE_V2, contract["python_profiles"]["reaper.syntax/expressive-v2"])
        self.assertEqual(
            RIGHT_ASSOCIATIVE_V1,
            frozenset(contract["right_associative"]["python"]["reaper.syntax/implemented-v1"]),
        )
        self.assertEqual(
            RIGHT_ASSOCIATIVE_V2,
            frozenset(contract["right_associative"]["python"]["reaper.syntax/expressive-v2"]),
        )

    def test_common_operator_order_is_preserved_across_frontends(self) -> None:
        contract = json.loads(CONTRACT.read_text(encoding="utf-8"))
        checks = (
            (
                contract["python_profiles"]["reaper.syntax/expressive-v2"],
                contract["common_operator_order"]["python"],
            ),
            (
                contract["c17_profiles"]["reaper.native-expression-v2"],
                contract["common_operator_order"]["c17"],
            ),
            (
                contract["bootstrap_profiles"]["reaper.bootstrap-v1"],
                contract["common_operator_order"]["bootstrap"],
            ),
        )
        for table, operators in checks:
            values = [table[operator] for operator in operators]
            self.assertEqual(values, sorted(values))
            self.assertEqual(len(values), len(set(values)))

    def test_python_pratt_associativity_matches_contract(self) -> None:
        self.assertTrue(is_right_associative("**", "reaper-core-v1"))
        self.assertTrue(is_right_associative("??", "reaper-expressive-v2"))
        self.assertFalse(is_right_associative("+", "reaper-core-v1"))

        tree = parse("make powered := 2 ** 3 ** 2", "associativity.rpr")
        expression = tree.children[0].children[0]
        self.assertEqual(expression.kind, "binary")
        self.assertEqual(expression.value, "**")
        self.assertEqual(expression.children[1].kind, "binary")
        self.assertEqual(expression.children[1].value, "**")

    def test_contract_describes_a_common_recovery_envelope(self) -> None:
        contract = json.loads(CONTRACT.read_text(encoding="utf-8"))
        self.assertEqual(
            contract["diagnostics"]["recovery_report_fields"],
            ["roots_or_tree", "diagnostics", "diagnostics_dropped", "diagnostics_truncated"],
        )


if __name__ == "__main__":
    unittest.main()
