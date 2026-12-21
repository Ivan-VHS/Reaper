from __future__ import annotations

import contextlib
import io
import json
import unittest

from reaper.cli import main


class OperatorCatalogCliTests(unittest.TestCase):
    def run_cli(self, *arguments: str) -> tuple[int, str, str]:
        stdout = io.StringIO()
        stderr = io.StringIO()
        with contextlib.redirect_stdout(stdout), contextlib.redirect_stderr(stderr):
            code = main(list(arguments))
        return code, stdout.getvalue(), stderr.getvalue()

    def test_human_readable_operator_catalogue(self) -> None:
        code, stdout, stderr = self.run_cli("--operators")
        self.assertEqual(code, 0, stderr)
        self.assertIn("ID    GLYPH", stdout)

    def test_json_operator_catalogue(self) -> None:
        code, stdout, stderr = self.run_cli("--operators-json")
        self.assertEqual(code, 0, stderr)
        result = json.loads(stdout)
        self.assertIsInstance(result, list)
        self.assertTrue(result)
        self.assertTrue(all("glyph" in item and "id" in item for item in result))

    def test_systems_ecosystem_command_uses_declared_arguments(self) -> None:
        code, stdout, stderr = self.run_cli("--systems-ecosystems")
        self.assertEqual(code, 0, stderr)
        self.assertIn("Systems ecosystem matrix:", stdout)


if __name__ == "__main__":
    unittest.main()
