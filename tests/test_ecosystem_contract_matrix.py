from __future__ import annotations

import importlib.util
import tempfile
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
MODULE_PATH = ROOT / "tools" / "validate_ecosystem_contract_matrix.py"
SPEC = importlib.util.spec_from_file_location("ecosystem_contract_matrix", MODULE_PATH)
assert SPEC is not None and SPEC.loader is not None
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


class EcosystemContractMatrixTests(unittest.TestCase):
    def setUp(self) -> None:
        self.data = MODULE.load_matrix()

    def test_pinned_repository_inventory_is_complete(self) -> None:
        self.assertEqual(
            {item["id"] for item in self.data["repositories"]},
            {"reaper", "pytyliki", "oplague", "ventusample", "dak", "kaskad",
             "ynifed", "memento", "sam", "kungen", "ponble"},
        )
        self.assertEqual(MODULE.validate_matrix(self.data), [])

    def test_git_object_format_matches_pin_width(self) -> None:
        broken = dict(self.data)
        broken["repositories"] = [dict(item) for item in self.data["repositories"]]
        broken["repositories"][0]["source_revision"] = "a" * 64
        self.assertTrue(MODULE.validate_matrix(broken))

    def test_similar_abi_names_do_not_imply_binary_compatibility(self) -> None:
        rule = self.data["compatibility_rules"][0]
        self.assertFalse(rule["direct_binary_compatibility"])
        self.assertTrue(rule["adapter_required"])
        self.assertIn("24 and 16 bytes", rule["reason"])

    def test_implementation_caps_are_not_isa_limits(self) -> None:
        for item in self.data["capacity_audit"]["implementation_limits_on_pinned_main"]:
            self.assertFalse(item["is_isa_limit"])
            self.assertTrue(item["expansion_gate"])

    def test_gap_in_security_coverage_is_explicit(self) -> None:
        gaps = [item for item in self.data["repositories"] if item["security_coverage"] == "gap"]
        self.assertGreaterEqual(len(gaps), 4)
        self.assertTrue(all(item.get("security_gap") for item in gaps))

    def test_interfaces_are_explicit_and_versioned(self) -> None:
        self.assertGreaterEqual(len(self.data["interfaces"]), 5)
        for interface in self.data["interfaces"]:
            self.assertTrue(interface["contract"])
            self.assertTrue(interface["version"])
            self.assertTrue(interface["artifacts"])

    def test_workspace_checks_required_artifacts(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            self_root = root / "self"
            self_root.mkdir()
            peers = {}
            for project in self.data["repositories"]:
                project_root = self_root if project["id"] == "reaper" else root / project["id"]
                project_root.mkdir(exist_ok=True)
                for rel in project["contract_artifacts"] + project["independent_gates"]:
                    target = project_root / rel
                    target.parent.mkdir(parents=True, exist_ok=True)
                    target.write_text("fixture\n", encoding="utf-8")
                if project["id"] != "reaper":
                    peers[project["id"]] = project_root
            self.assertEqual(MODULE.validate_workspace(self.data, self_root, peers), [])
            dak = next(item for item in self.data["repositories"] if item["id"] == "dak")
            (peers["dak"] / dak["contract_artifacts"][0]).unlink(missing_ok=True)
            errors = MODULE.validate_workspace(self.data, self_root, peers)
            self.assertTrue(any("required contract artifact is missing" in error for error in errors))


if __name__ == "__main__":
    unittest.main()
