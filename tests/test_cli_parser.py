from __future__ import annotations

import unittest
from contextlib import redirect_stderr
from io import StringIO

from reaper.cli import build_parser


class CliParserTests(unittest.TestCase):
    def test_operator_options_are_registered_once(self) -> None:
        parser = build_parser()

        self.assertTrue(parser.parse_args(["--operators"]).operators)
        self.assertTrue(parser.parse_args(["--operators-json"]).operators_json)

    def test_operator_output_modes_are_mutually_exclusive(self) -> None:
        parser = build_parser()

        with redirect_stderr(StringIO()):
            with self.assertRaises(SystemExit) as raised:
                parser.parse_args(["--operators", "--operators-json"])

        self.assertEqual(raised.exception.code, 2)


if __name__ == "__main__":
    unittest.main()
