from __future__ import annotations

import json
import unittest
from pathlib import Path

from jsonschema import Draft202012Validator, validate

ROOT = Path(__file__).resolve().parents[1]
SCHEMAS = ROOT / "schemas"
CATALOG = ROOT / "contracts" / "resource-runtime.v1.json"
IR_SCHEMA = SCHEMAS / "reaper.resource-ir.v2.schema.json"


class ResourceRuntimeContractTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.runtime_schema = json.loads(
            (SCHEMAS / "reaper.resource-runtime.v1.schema.json").read_text(encoding="utf-8")
        )
        cls.ir_schema = json.loads(IR_SCHEMA.read_text(encoding="utf-8"))
        cls.runtime = json.loads(CATALOG.read_text(encoding="utf-8"))

    def test_schemas_are_valid_draft_2020_12(self) -> None:
        Draft202012Validator.check_schema(self.runtime_schema)
        Draft202012Validator.check_schema(self.ir_schema)

    def test_canonical_runtime_catalog_matches_schema(self) -> None:
        validate(self.runtime, self.runtime_schema)

    def test_resource_tags_are_unique_and_linear(self) -> None:
        resources = self.runtime["resource_types"]
        tags = [resource["type_tag"] for resource in resources]
        self.assertEqual(len(tags), len(set(tags)))
        self.assertTrue(all(resource["linear"] for resource in resources))

    def test_ir_opcode_catalog_covers_resource_file_and_database_paths(self) -> None:
        opcodes = set(self.runtime["ir_opcodes"])
        self.assertTrue({"HANDLE_ACQUIRE", "HANDLE_RELEASE", "HANDLE_CHECK"} <= opcodes)
        self.assertTrue({"PATH_VALIDATE", "STREAM_READ_BLOCKING", "STREAM_WRITE_BLOCKING", "MAP_REGION"} <= opcodes)
        self.assertTrue({"DB_PREPARE", "DB_BIND", "DB_STEP", "DB_FINALIZE", "TX_BEGIN", "TX_COMMIT", "TX_ROLLBACK"} <= opcodes)

    def test_vertical_slices_are_ordered_and_complete(self) -> None:
        phases = [item["phase"] for item in self.runtime["vertical_slices"]]
        self.assertEqual(phases, ["Alpha", "Beta", "Gamma"])
        self.assertTrue(all(item["deliverables"] and item["acceptance"] for item in self.runtime["vertical_slices"]))

    def test_old_ir_v1_schema_is_kept_separate(self) -> None:
        old_schema = json.loads((ROOT / "language" / "reaper_ir.v1.schema.json").read_text(encoding="utf-8"))
        self.assertEqual(old_schema.get("title"), "Reaper basic-block IR v1")
        self.assertEqual(self.ir_schema["properties"]["schema"]["const"], "reaper.resource-ir.v2")

    def test_resources_extend_the_existing_memory_lifetime_foundation(self) -> None:
        foundations = (ROOT / "backend" / "foundations.rpr").read_text(encoding="utf-8")
        self.assertIn('"RPR-BE-002"', foundations)
        self.assertIn('"memory.lifetime"', foundations)
        self.assertIn('"resource.acquire"', foundations)
        self.assertIn('"resource.release"', foundations)

    def test_existing_generic_type_and_coarse_effect_contracts_remain_available(self) -> None:
        type_system = (ROOT / "selfhost" / "type_system.rpr").read_text(encoding="utf-8")
        self.assertIn('export craft type_generic(name, arguments)', type_system)
        self.assertIn('name == "Stream"', type_system)
        self.assertIn('name == "Region"', type_system)
        self.assertIn('effect_name == "filesystem"', type_system)


if __name__ == "__main__":
    unittest.main()
