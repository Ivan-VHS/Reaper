from __future__ import annotations

import json
import unittest
from pathlib import Path

from reaper.parser import parse


ROOT = Path(__file__).resolve().parents[1]
SCHEMA_PATH = ROOT / "schemas" / "reaper.scientific-continuity.v1.schema.json"
LANGUAGE_PATH = ROOT / "stdlib" / "scientific_continuity.v1.rpr"
DOMAIN_DOC_PATH = ROOT / "docs" / "SCIENTIFIC_CONTINUITY_DOMAIN_V1.md"


class ScientificContinuityLanguageTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.schema = json.loads(SCHEMA_PATH.read_text(encoding="utf-8"))
        cls.language_source = LANGUAGE_PATH.read_text(encoding="utf-8")
        cls.domain_doc = DOMAIN_DOC_PATH.read_text(encoding="utf-8")

    def test_language_module_parses_without_new_parser_keywords(self) -> None:
        tree = parse(self.language_source, str(LANGUAGE_PATH.relative_to(ROOT)))
        self.assertIsNotNone(tree)

    def test_schema_has_all_scientific_record_forms(self) -> None:
        forms = self.schema["$defs"]
        self.assertTrue({
            "observation",
            "evidence",
            "claim",
            "protocol",
            "preservationCase",
            "digitalRepresentation",
        }.issubset(forms))
        self.assertEqual(self.schema["$schema"], "https://json-schema.org/draft/2020-12/schema")

    def test_digital_representation_does_not_assert_subjective_continuity(self) -> None:
        continuity = self.schema["$defs"]["digitalRepresentation"]["properties"]["subjective_continuity_status"]["enum"]
        self.assertEqual(set(continuity), {"not_claimed", "not_assessed", "unresolved"})

    def test_research_records_reference_existing_governance(self) -> None:
        digital = self.schema["$defs"]["digitalRepresentation"]
        self.assertIn("governance_ref", digital["required"])
        self.assertNotIn("consent_status", digital["properties"])
        self.assertIn("HC-CRG", self.domain_doc)

    def test_preservation_cases_are_research_only(self) -> None:
        preservation = self.schema["$defs"]["preservationCase"]
        self.assertEqual(preservation["properties"]["research_intent"]["const"], "research_only")


if __name__ == "__main__":
    unittest.main()
