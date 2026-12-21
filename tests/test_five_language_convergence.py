from __future__ import annotations

import json
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
REGISTRY_PATH = ROOT / "language" / "five-language-convergence.v1.json"
SCHEMA_PATH = ROOT / "schemas" / "reaper.five-language-convergence.v1.schema.json"
EXPECTED_PROFILES = {"csharp", "sql", "javascript", "rust", "swift"}
ALLOWED_STATUSES = {
    "implemented", "partial", "specified", "planned", "missing", "not_applicable",
}


def load_json(path: Path) -> dict:
    with path.open("r", encoding="utf-8") as source:
        return json.load(source)


class FiveLanguageConvergenceTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.registry = load_json(REGISTRY_PATH)
        cls.schema = load_json(SCHEMA_PATH)

    def test_registry_identity_and_policy_are_canonical(self) -> None:
        data = self.registry
        self.assertEqual(data["schema"], "reaper.five-language-convergence.v1")
        self.assertEqual(data["canonical_language"], "Reaper")
        self.assertEqual(data["source_extension"], ".rpr")
        self.assertEqual(data["policy"]["pipeline_operator"], "::")
        self.assertTrue(data["policy"]["grammar_v1_unchanged"])
        self.assertTrue(data["policy"]["semantic_core_v1_unchanged"])
        self.assertFalse(data["policy"]["automatic_toolchain_install"])
        self.assertFalse(data["policy"]["automatic_toolchain_execution"])

    def test_all_five_profiles_are_present_and_have_capabilities(self) -> None:
        profiles = self.registry["profiles"]
        self.assertEqual({profile["id"] for profile in profiles}, EXPECTED_PROFILES)
        self.assertEqual(len(profiles), 5)
        self.assertTrue(all(profile["features"] for profile in profiles))

    def test_capability_ids_are_unique_and_count_is_exact(self) -> None:
        capabilities = [
            feature
            for profile in self.registry["profiles"]
            for feature in profile["features"]
        ]
        identifiers = [feature["id"] for feature in capabilities]
        self.assertEqual(len(identifiers), len(set(identifiers)))
        self.assertEqual(self.registry["capability_count"], len(capabilities))

    def test_every_capability_has_status_and_acceptance_gate(self) -> None:
        for profile in self.registry["profiles"]:
            for feature in profile["features"]:
                with self.subTest(feature=feature["id"]):
                    self.assertIn(feature["status"], ALLOWED_STATUSES)
                    self.assertGreaterEqual(len(feature["acceptance"]), 8)

    def test_no_new_feature_is_misrepresented_as_implemented(self) -> None:
        # This registry records the requested expansion; it is not proof that
        # the language grammar, runtime or native backend already implements it.
        for profile in self.registry["profiles"]:
            for feature in profile["features"]:
                with self.subTest(feature=feature["id"]):
                    self.assertNotEqual(feature["status"], "implemented")

    def test_sql_profile_covers_query_and_transaction_families(self) -> None:
        sql = next(item for item in self.registry["profiles"] if item["id"] == "sql")
        identifiers = {item["id"] for item in sql["features"]}
        self.assertTrue({
            "sql.schema-ddl", "sql.dml", "sql.select", "sql.joins",
            "sql.aggregates", "sql.cte", "sql.windows", "sql.transactions",
            "sql.constraints", "sql.prepared", "sql.migrations",
        } <= identifiers)

    def test_rust_and_swift_keep_distinct_memory_and_concurrency_contracts(self) -> None:
        rust = next(item for item in self.registry["profiles"] if item["id"] == "rust")
        swift = next(item for item in self.registry["profiles"] if item["id"] == "swift")
        rust_ids = {item["id"] for item in rust["features"]}
        swift_ids = {item["id"] for item in swift["features"]}
        self.assertTrue({
            "rust.ownership", "rust.borrowing", "rust.lifetimes",
            "rust.drop", "rust.unsafe", "rust.no-std",
        } <= rust_ids)
        self.assertTrue({
            "swift.value-semantics", "swift.protocols", "swift.optionals",
            "swift.concurrency", "swift.arc-interop", "swift.c-abi",
        } <= swift_ids)

    def test_csharp_and_javascript_host_features_remain_explicit(self) -> None:
        csharp = next(item for item in self.registry["profiles"] if item["id"] == "csharp")
        javascript = next(item for item in self.registry["profiles"] if item["id"] == "javascript")
        self.assertIn("versioned C ABI or IPC", csharp["integration_boundary"])
        self.assertIn("explicit browser, Node or WASM", javascript["integration_boundary"])

    def test_schema_documents_the_versioned_registry(self) -> None:
        self.assertEqual(
            self.schema["$id"],
            "https://github.com/Ivan-VHS/Reaper/blob/main/schemas/reaper.five-language-convergence.v1.schema.json",
        )
        self.assertEqual(self.schema["properties"]["canonical_language"]["const"], "Reaper")
        self.assertEqual(self.schema["properties"]["profiles"]["maxItems"], 5)


if __name__ == "__main__":
    unittest.main()
