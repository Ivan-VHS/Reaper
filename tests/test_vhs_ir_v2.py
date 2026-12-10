from __future__ import annotations
import copy
import json
import unittest
from pathlib import Path

from reaper.vhs_ir_v2 import (
    VHSIRDiagnostic, VHSIRExecutionError, execute_module, verify_module,
)

ROOT = Path(__file__).resolve().parents[1]


class VHSIRV2Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.sample = json.loads(
            (ROOT / "language-fabric/v2/examples/add_i64.vhsir.json").read_text(encoding="utf-8")
        )

    def test_verify_sample(self):
        self.assertEqual(verify_module(self.sample).instruction_count, 3)

    def test_execute_checked_add(self):
        self.assertEqual(execute_module(self.sample).value, 42)

    def test_reject_unknown_opcode(self):
        module = copy.deepcopy(self.sample)
        module["functions"][0]["blocks"][0]["instructions"][0]["opcode"] = "evil.exec"
        with self.assertRaises(VHSIRDiagnostic):
            verify_module(module)

    def test_reject_undeclared_effect(self):
        module = copy.deepcopy(self.sample)
        module["functions"][0]["blocks"][0]["instructions"][2]["effects"] = ["network.connect"]
        with self.assertRaises(VHSIRDiagnostic):
            verify_module(module)

    def test_checked_overflow(self):
        module = copy.deepcopy(self.sample)
        instructions = module["functions"][0]["blocks"][0]["instructions"]
        instructions[0]["attrs"]["value"] = 2**63 - 1
        instructions[1]["attrs"]["value"] = 1
        with self.assertRaises(VHSIRExecutionError):
            execute_module(module)

    def test_step_budget(self):
        with self.assertRaises(VHSIRExecutionError):
            execute_module(self.sample, max_steps=1)

    def test_capability_not_implicitly_granted(self):
        module = copy.deepcopy(self.sample)
        module["requested_capabilities"] = ["filesystem.read"]
        with self.assertRaises(VHSIRExecutionError):
            execute_module(module)

    def test_reject_missing_value(self):
        module = copy.deepcopy(self.sample)
        module["functions"][0]["blocks"][0]["instructions"][2]["operands"][0] = "missing"
        with self.assertRaises(VHSIRDiagnostic):
            verify_module(module)

    def test_reject_bad_span(self):
        module = copy.deepcopy(self.sample)
        module["functions"][0]["blocks"][0]["instructions"][0]["source_span"]["end_byte"] = 999
        with self.assertRaises(VHSIRDiagnostic):
            verify_module(module)

    def test_reject_unreachable_block(self):
        module = copy.deepcopy(self.sample)
        dead = copy.deepcopy(module["functions"][0]["blocks"][0])
        dead["id"] = "dead"
        module["functions"][0]["blocks"].append(dead)
        with self.assertRaises(VHSIRDiagnostic):
            verify_module(module)

    def test_typed_block_arguments(self):
        module = copy.deepcopy(self.sample)
        function = module["functions"][0]
        entry = function["blocks"][0]
        entry["instructions"] = entry["instructions"][:2]
        span = {"source_id": "language-fabric/v2/examples/add_i64.rpr", "start_byte": 13, "end_byte": 32}
        entry["terminator"] = {
            "kind": "branch", "operands": [],
            "successors": [{"block_id": "join", "arguments": ["v.20", "v.22"]}],
            "effects": [], "source_span": span,
        }
        function["blocks"].append({
            "id": "join",
            "parameters": [
                {"id": "x", "type_id": "t.i64", "ownership": "trivial"},
                {"id": "y", "type_id": "t.i64", "ownership": "trivial"},
            ],
            "instructions": [{
                "id": "jadd", "opcode": "arith.add.checked",
                "result": {"id": "z", "type_id": "t.i64", "ownership": "trivial"},
                "operands": ["x", "y"], "effects": ["panic"], "attrs": {},
                "source_span": {"source_id": span["source_id"], "start_byte": 23, "end_byte": 30},
            }],
            "terminator": {
                "kind": "return", "operands": ["z"], "successors": [],
                "effects": [], "source_span": span,
            },
        })
        self.assertEqual(execute_module(module).value, 42)


if __name__ == "__main__":
    unittest.main()
