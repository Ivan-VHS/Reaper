from __future__ import annotations

import json
import unittest
from contextlib import redirect_stdout
from io import StringIO

from reaper.cli import main


class OperatorCliTests(unittest.TestCase):
    def invoke(self, *arguments: str) -> tuple[int, str]:
        output = StringIO()
        with redirect_stdout(output):
            result = main(list(arguments))
        return result, output.getvalue()

    def test_human_readable_operator_catalogue(self) -> None:
        result, output = self.invoke("--operators")
        self.assertEqual(result, 0)
        self.assertIn("ID    GLYPH", output)
        self.assertIn("NAME", output)
        self.assertIn("666", output)

    def test_json_operator_catalogue(self) -> None:
        result, output = self.invoke("--operators-json")
        entries = json.loads(output)
        self.assertEqual(result, 0)
        self.assertEqual(len(entries), 666)
        self.assertEqual(entries[0]["id"], 1)
        self.assertEqual(entries[-1]["id"], 666)


if __name__ == "__main__":
    unittest.main()
