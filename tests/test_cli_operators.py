from __future__ import annotations

import contextlib
import io
import json
import unittest

from reaper.cli import main


class OperatorCatalogueCliTests(unittest.TestCase):
    def test_text_catalogue_entry_point(self) -> None:
        output = io.StringIO()
        with contextlib.redirect_stdout(output):
            code = main(["--operators"])
        self.assertEqual(code, 0)
        self.assertIn("ID", output.getvalue())
        self.assertIn("NAME", output.getvalue())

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
