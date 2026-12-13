import json
import re
import unittest
from collections import Counter
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


class BUAManifestTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.manifest = json.loads((ROOT / "language" / "bua.v1.json").read_text(encoding="utf-8"))
        cls.native = (ROOT / "src" / "bua.c").read_text(encoding="utf-8")
        cls.header = (ROOT / "include" / "reaper" / "bua.h").read_text(encoding="utf-8")
        cls.source_module = (ROOT / "stdlib" / "bua.rpr").read_text(encoding="utf-8")

    def test_twelve_domain_contract_is_unique(self):
        domains = self.manifest["domains"]
        identifiers = [item["id"] for item in domains]
        contracts = [item["contract"] for item in domains]

        self.assertEqual(len(domains), 12)
        self.assertEqual(len(identifiers), len(set(identifiers)))
        self.assertEqual(len(contracts), len(set(contracts)))
        self.assertIn('REAPER_BUA_DOMAIN_COUNT UINT32_C(12)', self.header)

        for identifier in identifiers:
            self.assertIn(f'"{identifier}"', self.native)
            self.assertIn(f'["{identifier}"', self.source_module)

    def test_all_thirty_legacy_names_have_one_domain_route(self):
        bindings = self.manifest["legacy_bindings"]
        identifiers = [item["id"] for item in bindings]
        domain_ids = {item["id"] for item in self.manifest["domains"]}

        self.assertEqual(len(bindings), 30)
        self.assertEqual(len(identifiers), len(set(identifiers)))
        self.assertEqual(Counter(item["source_registry"] for item in bindings), {
            "framework-federation": 20,
            "framework-family": 10,
        })

        for item in bindings:
            self.assertIn(item["domain"], domain_ids)
            self.assertEqual(item["state"], "inventory-only")
            self.assertIn(f'LEGACY("{item["id"]}"', self.native)
            self.assertIn(f'["{item["id"]}"', self.source_module)

    def test_public_entrypoints_and_build_registration_exist(self):
        cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
        self.assertIn("add_library(reaper_bua STATIC src/bua.c)", cmake)
        self.assertIn("add_executable(reaper-bua-tests tests/test_bua.c)", cmake)
        self.assertIn("native-bua-unified-core", cmake)
        self.assertIn("python-bua-contract", cmake)
        self.assertEqual(
            self.manifest["public_entrypoints"]["c_header"],
            "include/reaper/bua.h",
        )


if __name__ == "__main__":
    unittest.main()
