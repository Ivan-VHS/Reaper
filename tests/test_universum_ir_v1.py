from __future__ import annotations

import copy
import json
import unittest
from pathlib import Path

from reaper.universum_ir_v1 import (
    UniversumIRDiagnostic,
    UniversumIRExecutionError,
    execute_module,
    verify_module,
)

ROOT = Path(__file__).resolve().parents[1]


class UniversumIRV1Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.sample = json.loads(
            (ROOT / "language-fabric/universum/v1/examples/add_i64.universum.json").read_text(encoding="utf-8")
        )

    def test_verify_scalar_profile_fixture(self):
        report = verify_module(self.sample)
        self.assertEqual(report.module_id, "example.checked-add")
        self.assertEqual(report.instruction_count, 3)
        self.assertEqual(
            report.supported_opcodes,
            ("arith.add.checked", "const.bool", "const.int", "value.copy"),
        )

    def test_execute_checked_add(self):
        self.assertEqual(execute_module(self.sample).value, 42)

    def test_reject_unknown_opcode(self):
        module = copy.deepcopy(self.sample)
        module["functions"][0]["blocks"][0]["instructions"][0]["opcode"] = "unknown.execute"
        with self.assertRaises(UniversumIRDiagnostic):
            verify_module(module)

    def test_reject_non_scalar_type(self):
        module = copy.deepcopy(self.sample)
        module["types"][0]["kind"] = "tensor"
        with self.assertRaises(UniversumIRDiagnostic):
            verify_module(module)

    def test_reject_effect_token_until_profile_is_qualified(self):
        module = copy.deepcopy(self.sample)
        module["functions"][0]["blocks"][0]["instructions"][0]["effect_token_out"] = "effect.1"
        with self.assertRaises(UniversumIRDiagnostic):
            verify_module(module)

    def test_reject_non_portable_target_policy(self):
        module = copy.deepcopy(self.sample)
        module["target_policy"]["mode"] = "pinned"
        with self.assertRaises(UniversumIRDiagnostic):
            verify_module(module)

    def test_reject_incomplete_semantic_profile(self):
        module = copy.deepcopy(self.sample)
        module["semantic_profile"].pop("string_model")
        with self.assertRaises(UniversumIRDiagnostic):
            verify_module(module)

    def test_reject_target_feature_constraint(self):
        module = copy.deepcopy(self.sample)
        module["target_policy"]["required_features"] = ["avx2"]
        with self.assertRaises(UniversumIRDiagnostic):
            verify_module(module)

    def test_reject_embedded_target_layout(self):
        module = copy.deepcopy(self.sample)
        module["target_profile"] = {
            "triple": "x86_64-unknown-linux-gnu",
            "abi": "sysv",
            "calling_convention": "c",
            "pointer_width": 64,
            "endianness": "little",
            "features": [],
        }
        with self.assertRaises(UniversumIRDiagnostic):
            verify_module(module)

    def test_checked_overflow(self):
        module = copy.deepcopy(self.sample)
        instructions = module["functions"][0]["blocks"][0]["instructions"]
        instructions[0]["attrs"]["value"] = 2**63 - 1
        instructions[1]["attrs"]["value"] = 1
        with self.assertRaises(UniversumIRExecutionError):
            execute_module(module)

    def test_step_budget(self):
        with self.assertRaises(UniversumIRExecutionError):
            execute_module(self.sample, max_steps=1)

    def test_capabilities_are_not_implicitly_granted(self):
        module = copy.deepcopy(self.sample)
        module["requested_capabilities"] = ["filesystem.read"]
        with self.assertRaises(UniversumIRDiagnostic):
            verify_module(module)

    def test_reject_wrong_schema(self):
        module = copy.deepcopy(self.sample)
        module["schema"] = "vhs.ir.v2"
        with self.assertRaises(UniversumIRDiagnostic):
            verify_module(module)


if __name__ == "__main__":
    unittest.main()
