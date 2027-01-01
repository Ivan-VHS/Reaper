from __future__ import annotations

import contextlib
import io
import json
import unittest

from reaper.cli import build_parser, main


class OperatorCatalogueCliTests(unittest.TestCase):
    def test_operator_switches_are_registered_once_and_are_exclusive(self) -> None:
        parser = build_parser()
        text_args = parser.parse_args(["--operators"])
        json_args = parser.parse_args(["--operators-json"])
        self.assertTrue(text_args.operators)
        self.assertFalse(text_args.operators_json)
        self.assertTrue(json_args.operators_json)
        self.assertFalse(json_args.operators)
        with self.assertRaises(SystemExit):
            parser.parse_args(["--operators", "--operators-json"])

    def test_text_catalogue_entry_point(self) -> None:
        output = io.StringIO()
        with contextlib.redirect_stdout(output):
            code = main(["--operators"])
        self.assertEqual(code, 0)
        self.assertIn("ID", output.getvalue())
        self.assertIn("NAME", output.getvalue())

    def test_operator_modes_are_mutually_exclusive(self) -> None:
        parser = build_parser()
        with self.assertRaises(SystemExit) as raised:
            parser.parse_args(["--operators", "--operators-json"])
        self.assertEqual(raised.exception.code, 2)

    def test_json_catalogue_entry_point(self) -> None:
        output = io.StringIO()
        with contextlib.redirect_stdout(output):
            code = main(["--operators-json"])
        self.assertEqual(code, 0)
        payload = json.loads(output.getvalue())
        self.assertIsInstance(payload, list)
        self.assertTrue(payload)
        self.assertTrue(all(isinstance(item, dict) for item in payload))


if __name__ == "__main__":
    unittest.main()
