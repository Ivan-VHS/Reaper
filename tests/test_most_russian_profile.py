from __future__ import annotations

import json
import unittest

from reaper.lexer import LexError, tokenize
from tools.validate_most_keywords import ROOT, validate


class MostRussianNativeProfileTests(unittest.TestCase):
    def test_archive_validator(self) -> None:
        self.assertEqual(validate(ROOT), [])

    def test_profile_preserves_twenty_historical_principles(self) -> None:
        profile = json.loads(
            (ROOT / "language" / "most_russian_native_profile.json").read_text(encoding="utf-8")
        )
        principles = profile["principles"]
        self.assertEqual(len(principles), 20)
        self.assertEqual(len({item["id"] for item in principles}), 20)
        self.assertTrue(all(item["status"] == "deprecated" for item in principles))
        self.assertIn("deprecated", profile["status_legend"])

    def test_profile_preserves_rights_and_attribution(self) -> None:
        profile = json.loads(
            (ROOT / "language" / "most_russian_native_profile.json").read_text(encoding="utf-8")
        )
        rights = profile["rights"]
        self.assertEqual(rights["project_license"], "Apache-2.0")
        self.assertIn("third-party", rights["third_party_rights"].lower())
        self.assertIn("attribution", rights["third_party_rights"].lower())

    def test_historical_aliases_are_not_active_source(self) -> None:
        manifest = json.loads(
            (ROOT / "language" / "most_keyword_aliases.json").read_text(encoding="utf-8")
        )
        self.assertEqual(len(manifest["aliases"]), 54)
        self.assertTrue(all(item["support"] == "legacy_reference" for item in manifest["aliases"]))
        with self.assertRaises(LexError):
            tokenize("пусть value0 := 1")
        self.assertEqual(tokenize("make value0 := 1")[0].kind, "MAKE")


if __name__ == "__main__":
    unittest.main()
