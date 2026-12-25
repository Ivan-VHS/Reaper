from __future__ import annotations

import unittest

from reaper.cli import build_parser
from reaper.runtime import Interpreter


class BootstrapRecoveryTests(unittest.TestCase):
    def test_operator_flags_build_and_remain_mutually_exclusive(self) -> None:
        parser = build_parser()

        self.assertTrue(parser.parse_args(["--operators"]).operators)
        self.assertTrue(parser.parse_args(["--operators-json"]).operators_json)

        with self.assertRaises(SystemExit):
            parser.parse_args(["--operators", "--operators-json"])

    def test_function_loop_and_list_blocks_execute(self) -> None:
        source = """craft count_to(limit) {
    vary total := 0
    loop while total < limit {
        change total := total + 1
    }
    yield total
}
make values := [count_to(3), count_to(5)]
emit values[0]
emit values[1]
"""
        output: list[str] = []
        Interpreter(output=output.append).run(source, engine="treewalk")
        self.assertEqual(output, ["3", "5"])


if __name__ == "__main__":
    unittest.main()
