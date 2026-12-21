from __future__ import annotations

from contextlib import redirect_stdout
import json
from io import StringIO
import unittest

from reaper.cli import main


class DiagnosticRegistryCliTests(unittest.TestCase):
    def _run_json(self, *args):
        output = StringIO()
        with redirect_stdout(output):
            result = main(["diagnostics", *args, "--json"])
        self.assertEqual(result, 0)
        return json.loads(output.getvalue())

    def test_machine_readable_registry_contains_stable_codes(self):
        report = self._run_json()
        self.assertEqual(report["schema"], "reaper.diagnostic-registry.v1")
        self.assertGreater(report["count"], 0)
        codes = {item["code"] for item in report["diagnostics"]}
        self.assertIn("RPR-E0013", codes)
        self.assertIn("RPR-W0001", codes)

    def test_ukrainian_registry_uses_localized_help_text(self):
        report = self._run_json("--locale", "uk")
        item = next(x for x in report["diagnostics"] if x["code"] == "RPR-E0013")
        self.assertIn("синтаксис", item["title"].lower())
        self.assertTrue(item["help"])

    def test_severity_filter_is_exact(self):
        report = self._run_json("--severity", "warning")
        self.assertGreater(report["count"], 0)
        self.assertTrue(all(item["severity"] == "warning" for item in report["diagnostics"]))


if __name__ == "__main__":
    unittest.main()
