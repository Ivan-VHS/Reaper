from __future__ import annotations

import contextlib
import io
import json
import unittest

from reaper.cli import main


class OperatorCatalogueCliTests(unittest.TestCase):
    def run_cli(self, *arguments: str) -> tuple[int, str, str]:
        stdout = io.StringIO()
        stderr = io.StringIO()
        with contextlib.redirect_stdout(stdout), contextlib.redirect_stderr(stderr):
            code = main(list(arguments))
        return code, stdout.getvalue(), stderr.getvalue()

    def test_plain_operator_catalogue_is_reachable(self) -> None:
        code, stdout, stderr = self.run_cli("--operators")
        self.assertEqual(code, 0, stderr)
        self.assertIn("ID    GLYPH", stdout)
        self.assertIn("STATUS", stdout)

    def test_json_operator_catalogue_is_valid(self) -> None:
        code, stdout, stderr = self.run_cli("--operators-json")
        self.assertEqual(code, 0, stderr)
        result = json.loads(stdout)
        self.assertIsInstance(result, list)
        self.assertGreater(len(result), 0)
        self.assertIn("id", result[0])


if __name__ == "__main__":
    unittest.main()
