from __future__ import annotations

import importlib.util
import json
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location(
    "check_github_linguist_readiness", ROOT / "tools" / "check_github_linguist_readiness.py"
)
if SPEC is None or SPEC.loader is None:
    raise RuntimeError("could not load GitHub Linguist readiness checker")
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)

class GitHubLinguistReadinessTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.package = ROOT / "integrations" / "github-linguist"
        cls.manifest = json.loads((cls.package / "sample-manifest.json").read_text(encoding="utf-8"))
        cls.grammar = json.loads((cls.package / "grammar" / "Reaper.tmLanguage.json").read_text(encoding="utf-8"))
        cls.signature = json.loads((cls.package / "source-signature.json").read_text(encoding="utf-8"))

    def test_candidate_entry_omits_generated_language_id(self) -> None:
        entry = (self.package / "reaper-language.yml").read_text(encoding="utf-8")
        self.assertIn("Reaper:", entry)
        self.assertIn('    - ".rpr"', entry)
        self.assertIn("tm_scope: source.reaper", entry)
        self.assertNotRegex(entry, r"(?m)^\s*language_id:")

    def test_linguist_grammar_has_canonical_scope_and_extension_only(self) -> None:
        self.assertEqual(self.grammar["scopeName"], "source.reaper")
        self.assertEqual(self.grammar["fileTypes"], ["rpr"])
        self.assertTrue(self.grammar["patterns"])

    def test_samples_have_source_provenance_and_approved_license(self) -> None:
        self.assertGreaterEqual(len(self.manifest["samples"]), 3)
        for item in self.manifest["samples"]:
            self.assertEqual(item["license"], "Apache-2.0")
            self.assertTrue(item["source_url"].startswith("https://github.com/Ivan-VHS/Reaper/blob/main/"))
            path = self.package / item["local_path"]
            self.assertTrue(path.is_file(), item["local_path"])
            self.assertGreater(path.stat().st_size, 500)
            self.assertLess(path.stat().st_size, 20000)
            source_bytes = path.read_bytes()
            import hashlib
            git_blob = hashlib.sha1(b"blob " + str(len(source_bytes)).encode("ascii") + bytes((0,)) + source_bytes).hexdigest()
            self.assertEqual(git_blob, item["source_blob_sha"], item["local_path"])

    def test_source_signature_accepts_real_samples(self) -> None:
        patterns = [re.compile(value, re.MULTILINE) for value in self.signature["required_all"]]
        for item in self.manifest["samples"]:
            source = (self.package / item["local_path"]).read_text(encoding="utf-8")
            self.assertTrue(all(pattern.search(source) for pattern in patterns), item["upstream_filename"])

    def test_source_signature_rejects_known_non_reaper_shapes(self) -> None:
        patterns = [re.compile(value, re.MULTILINE) for value in self.signature["required_all"]]
        fixtures = [
            "[Ilwis]\nDescription=Representation of land use units\n[Table]\nType=TableStore\n",
            "# rec prototype list file\nwin32supp/mmsystem.o\nwin32supp/shellapi.o\n",
            "# ordinary prose mentions craft and yield\nthis is documentation, not a program\n",
        ]
        for fixture in fixtures:
            self.assertFalse(all(pattern.search(fixture) for pattern in patterns))

    def test_textmate_profiles_have_distinct_scopes_and_extensions(self) -> None:
        cases = (
            ("Reaper.tmLanguage.json", "source.reaper", ["rpr", "rpr2"]),
            ("Most.tmLanguage.json", "source.most", ["most"]),
            ("KA.tmLanguage.json", "source.ka", ["ka"]),
        )
        for filename, scope, extensions in cases:
            grammar = json.loads((ROOT / "editors" / "textmate" / filename).read_text(encoding="utf-8"))
            self.assertEqual(grammar["scopeName"], scope, filename)
            self.assertEqual(grammar["fileTypes"], extensions, filename)
            self.assertTrue(grammar["patterns"], filename)

    def test_readiness_report_does_not_claim_external_adoption(self) -> None:
        report = MODULE.analyze(ROOT)
        self.assertTrue(report["static_package_valid"], report["static_errors"])
        self.assertFalse(report["upstream_ready"])
        self.assertEqual(report["global_non_fork_rpr_count"], 1996)
        self.assertEqual(report["owner_excluded_rpr_count"], 109)
        self.assertEqual(report["owner_excluded_unique_repositories"], 43)
        self.assertEqual(report["external_craft_probe_count"], 0)
        self.assertEqual(report["external_yield_probe_count"], 0)

if __name__ == "__main__":
    unittest.main()
