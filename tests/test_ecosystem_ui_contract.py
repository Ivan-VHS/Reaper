from __future__ import annotations

import json
import unittest
from pathlib import Path

from reaper import Interpreter


class EcosystemUiContractTests(unittest.TestCase):
    def setUp(self) -> None:
        self.repository = Path(__file__).resolve().parents[1]

    def test_reaper_surface_contract_conformance(self) -> None:
        module = self.repository / "stdlib" / "ecosystem_ui_contract.rpr"
        fixture = self.repository / "tests" / "ecosystem_ui_contract_conformance.rpr"
        output: list[str] = []

        program = module.read_text(encoding="utf-8") + "\n\n" + fixture.read_text(encoding="utf-8")
        Interpreter(output=output.append, max_steps=350_000).run(program, str(fixture))

        self.assertEqual(output, ["IVHS_ECOSYSTEM_UI_CONTRACT_V1_OK"])

    def test_ecosystem_inventory_is_explicit_and_conservative(self) -> None:
        inventory_path = self.repository / ".vhs" / "ecosystem-ui-migration.v1.json"
        inventory = json.loads(inventory_path.read_text(encoding="utf-8"))

        self.assertEqual(inventory["schema"], "vhs.ecosystem-ui-migration.v1")
        self.assertEqual(inventory["canonical_language"], "reaper")
        self.assertEqual(inventory["native_host_owner"], "pytyliki")
        repositories = inventory["repositories"]
        names = {item["repository"] for item in repositories}
        self.assertEqual(
            names,
            {
                "Ivan-VHS/Reaper",
                "Ivan-VHS/DAK",
                "Ivan-VHS/Kaskad",
                "Ivan-VHS/Pytyliki",
                "Ivan-VHS/OPlague",
                "Ivan-VHS/VentuSample",
                "Ivan-VHS/Potreby",
                "Ivan-VHS/SAM",
                "Ivan-VHS/Kungen",
            },
        )
        for item in repositories:
            self.assertIn(item["migration_status"], {"inventory", "legacy_compatibility", "not_applicable_pending_audit"})
        self.assertFalse(inventory["retirement_policy"]["legacy_sources_may_be_removed"])
        self.assertIn("rollback_validation", inventory["retirement_policy"]["required_evidence"])


if __name__ == "__main__":
    unittest.main()
