from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path

from reaper.ecosystem import load_catalog, verify_modules, run_smoke, default_catalog_path


class EcosystemCatalogTests(unittest.TestCase):
    def test_catalog_covers_all_nine_accessible_repositories(self) -> None:
        catalog = load_catalog()
        self.assertEqual(catalog["repository_count"], 9)
        self.assertEqual(catalog["total_file_count"], 8960)
        self.assertEqual(catalog["total_reaper_source_count"], 1098)
        self.assertEqual(
            {entry["id"] for entry in catalog["repositories"]},
            {"reaper", "pytyliki", "oplague", "ventusample", "dak", "kaskad", "ynifed", "memento", "sam"},
        )

    def test_every_declared_adapter_is_a_parseable_reaper_module(self) -> None:
        result = verify_modules(load_catalog())
        self.assertEqual(result["module_count"], 10)
        self.assertIn("ecosystem/sam/neuro.rpr", result["modules"])

    def test_executable_smoke_program_exercises_all_project_adapters(self) -> None:
        output = run_smoke()
        self.assertEqual(output, ["REAPER_ECOSYSTEM_ADAPTERS_V1:PASS"])

    def test_duplicate_json_keys_are_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "duplicate.json"
            path.write_text('{"schema":"x","schema":"y"}', encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "duplicate JSON key"):
                load_catalog(path)


if __name__ == "__main__":
    unittest.main()