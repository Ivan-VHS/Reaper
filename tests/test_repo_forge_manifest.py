from __future__ import annotations

import json
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SUITE = ROOT / "applications" / "repo_forge"


class RepoForgeManifestTests(unittest.TestCase):
    def test_manifest_has_five_apps_and_exact_registry_totals(self) -> None:
        manifest = json.loads((SUITE / "manifest.v1.json").read_text(encoding="utf-8"))
        self.assertEqual(manifest["schema"], "repo-forge.manifest.v1")
        self.assertEqual(len(manifest["apps"]), 5)
        self.assertEqual(manifest["totals"], {"apps": 5, "actions": 120, "forms": 120})
        for app in manifest["apps"]:
            with self.subTest(app=app["id"]):
                self.assertEqual(app["action_count"], 24)
                self.assertEqual(app["form_count"], 24)

    def test_each_policy_module_exports_twenty_four_functions(self) -> None:
        for name in ("atlas", "docs_doctor", "proofbench", "pathway", "release_bench"):
            source = (SUITE / "rpr" / f"{name}.rpr").read_text(encoding="utf-8")
            with self.subTest(module=name):
                self.assertEqual(len(re.findall(r"^export craft ", source, re.MULTILINE)), 24)

    def test_policy_suite_has_twenty_four_scenarios(self) -> None:
        source = (SUITE / "rpr" / "checks.rpr").read_text(encoding="utf-8")
        self.assertEqual(len(re.findall(r'^when .*\{ emit "PASS ', source, re.MULTILINE)), 24)


if __name__ == "__main__":
    unittest.main()
