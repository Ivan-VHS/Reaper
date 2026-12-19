import importlib.util, json, unittest
from pathlib import Path
ROOT = Path(__file__).parents[1]
SPEC = importlib.util.spec_from_file_location("validate_features", ROOT / "tools" / "validate_features.py")
validator = importlib.util.module_from_spec(SPEC); SPEC.loader.exec_module(validator)

class FeatureRegistryTests(unittest.TestCase):
    def test_repository_registry_is_valid(self):
        data = json.loads((ROOT / "language" / "features.json").read_text(encoding="utf-8"))
        self.assertEqual(validator.validate(data), len(data["features"]))
    def test_registry_is_reaper_owned(self):
        data = json.loads((ROOT / "language" / "features.json").read_text(encoding="utf-8"))
        self.assertEqual(data["language"], "REAPER")
        self.assertIn("Russian keyword aliases", data["profile"])
        by_id = {feature["id"]: feature for feature in data["features"]}
        self.assertEqual(by_id["MOST-RU-MOR-001"]["status"], "deprecated")
        self.assertEqual(by_id["MOST-RU-RES-001"]["status"], "deprecated")
        self.assertEqual(by_id["MOST-RU-COMPAT-001"]["status"], "implemented")

    def test_300_item_language_surface_and_evidence_are_valid(self):
        data = json.loads((ROOT / "language" / "features.json").read_text(encoding="utf-8"))
        count = validator.validate(data, ROOT)
        surface = [item for item in data["features"] if item.get("kind") == "language-surface"]
        self.assertEqual(len(surface), 300)
        self.assertEqual(count, len(data["features"]))
        self.assertEqual([item["ordinal"] for item in surface], list(range(1, 301)))
        self.assertEqual(surface[0]["id"], "REAPER-LANG-001")
        self.assertEqual(surface[-1]["id"], "REAPER-LANG-300")
        self.assertTrue(all(item["owner"] == "Reaper" for item in surface))
        self.assertIn("partial", {item["status"] for item in surface})
        self.assertTrue(all((ROOT / path).is_file()
                            for item in surface
                            for path in item.get("evidence", {}).get("source_files", [])
                            + item.get("evidence", {}).get("test_files", [])
                            + item.get("evidence", {}).get("spec_files", [])))

    def test_cycle_is_rejected(self):
        data = {"features":[{"id":"A","status":"planned","depends_on":["B"]},{"id":"B","status":"planned","depends_on":["A"]}]}
        with self.assertRaisesRegex(ValueError, "cycle"): validator.validate(data)
    def test_unknown_dependency_is_rejected(self):
        data = {"features":[{"id":"A","status":"planned","depends_on":["MISSING"]}]}
        with self.assertRaisesRegex(ValueError, "unknown"): validator.validate(data)

if __name__ == "__main__": unittest.main()
