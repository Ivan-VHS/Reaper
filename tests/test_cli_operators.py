from __future__ import annotations

import contextlib
import io
import json
import unittest

from reaper.cli import build_parser, main


class OperatorCatalogueCliTests(unittest.TestCase):
    def test_operator_switches_are_registered_once_and_exclusive(self) -> None:
        parser = build_parser()
        parsed = parser.parse_args(["--operators"])
        self.assertTrue(parsed.operators)
        self.assertFalse(parsed.operators_json)

        with self.assertRaises(SystemExit):
            parser.parse_args(["--operators", "--operators-json"])

    def test_text_catalogue_entry_point(self) -> None:
        output = io.StringIO()
        with contextlib.redirect_stdout(output):
            code = main(["--operators"])
        self.assertEqual(code, 0)
        self.assertIn("ID", output.getvalue())
        self.assertIn("NAME", output.getvalue())

    def test_text_and_json_modes_are_mutually_exclusive(self) -> None:
        errors = io.StringIO()
        with contextlib.redirect_stderr(errors):
            with self.assertRaises(SystemExit) as caught:
                main(["--operators", "--operators-json"])
        self.assertEqual(caught.exception.code, 2)
        self.assertIn("not allowed with argument", errors.getvalue())

    def test_json_catalogue_entry_point(self) -> None:
        output = io.StringIO()
        with contextlib.redirect_stdout(output):
            code = main(["--operators-json"])
        self.assertEqual(code, 0)
        payload = json.loads(output.getvalue())
        self.assertIsInstance(payload, list)
        self.assertTrue(payload)
        self.assertTrue(all(isinstance(item, dict) for item in payload))

    def test_operator_switches_are_mutually_exclusive(self) -> None:
        parser = build_parser()
        with self.assertRaises(SystemExit):
            parser.parse_args(["--operators", "--operators-json"])


if __name__ == "__main__":
    unittest.main()
