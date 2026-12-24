from __future__ import annotations

import json
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
PROFILE_PATH = ROOT / "language-fabric" / "v2" / "reaper-subordination.v1.json"
SCHEMA_PATH = ROOT / "language-fabric" / "v2" / "reaper-subordination.v1.schema.json"
HEADER_PATH = ROOT / "modules" / "polyglot" / "include" / "reaper" / "polyglot.h"


class PolyglotSubordinationProfileTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.profile = json.loads(PROFILE_PATH.read_text(encoding="utf-8"))
        cls.schema = json.loads(SCHEMA_PATH.read_text(encoding="utf-8"))
        cls.header = HEADER_PATH.read_text(encoding="utf-8")

    def test_profile_maps_all_24_workbook_domains_once(self) -> None:
        domains = self.profile["domains"]
        self.assertEqual(len(domains), 24)
        self.assertEqual([item["section"] for item in domains], list(range(1, 25)))
        self.assertEqual(len({item["id"] for item in domains}), 24)
        self.assertEqual(len({item["sheet"] for item in domains}), 24)

    def test_every_evidence_path_exists(self) -> None:
        for domain in self.profile["domains"]:
            for evidence_path in domain["evidence"]:
                with self.subTest(domain=domain["id"], path=evidence_path):
                    self.assertTrue((ROOT / evidence_path).is_file())

    def test_authority_and_transport_contract_matches_native_api(self) -> None:
        levels = self.profile["authority_levels"]
        self.assertEqual([item["id"] for item in levels], ["L0", "L1", "L2", "L3"])
        self.assertEqual(
            [item["name"] for item in levels],
            ["core", "subordinate", "adapter", "sandbox"],
        )

        modes = {item["id"]: item for item in self.profile["transport_modes"]}
        self.assertEqual(set(modes), {
            "sync-c-abi", "async-ipc", "zero-copy-shm", "parallel-stream"
        })
        self.assertEqual(modes["sync-c-abi"]["availability"], "implemented")
        for mode in ("async-ipc", "zero-copy-shm", "parallel-stream"):
            self.assertEqual(modes[mode]["availability"], "planned")

        self.assertIn("REAPER_POLYGLOT_SUBORDINATION_ABI_VERSION", self.header)
        self.assertIn("reaper_polyglot_dispatch_routed", self.header)
        self.assertIn("REAPER_POLYGLOT_AUTHORITY_SANDBOX", self.header)
        self.assertIn("REAPER_POLYGLOT_TRANSPORT_ZERO_COPY_SHM", self.header)

    def test_schema_and_dashboard_do_not_promote_unmeasured_metrics(self) -> None:
        self.assertEqual(
            self.schema["properties"]["schema"]["const"],
            "reaper.polyglot-subordination.v1",
        )
        self.assertEqual(self.profile["dashboard"]["status"], "planned")
        self.assertEqual(self.profile["policy"]["measurements"], "runtime-evidence-only")
        serialized = json.dumps(self.profile, ensure_ascii=False)
        self.assertNotIn("latency_ms", serialized)
        self.assertNotIn("memory_kb", serialized)
        self.assertNotIn("В проде", serialized)

    def test_manifest_statuses_use_the_versioned_vocabulary(self) -> None:
        allowed = {"implemented", "partial", "catalog_only", "planned"}
        self.assertTrue(all(item["status"] in allowed for item in self.profile["domains"]))
        self.assertEqual(self.profile["owner"], "Reaper")
        self.assertEqual(self.profile["abi"]["module_call"], "vhs.module-call.v1")


if __name__ == "__main__":
    unittest.main()
