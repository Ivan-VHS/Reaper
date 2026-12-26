from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path

from reaper import Interpreter


ROOT = Path(__file__).resolve().parents[1]


class NextGenerationSemanticFabricTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.module = (ROOT / "stdlib" / "nextgen_fabric.rpr").resolve()
        cls.example = ROOT / "examples" / "nextgen_fabric.rpr"
        cls.registry = json.loads((ROOT / "language" / "nextgen_fabric.v1.json").read_text(encoding="utf-8"))

    def run_expressions(self, *expressions: str) -> list[str]:
        with tempfile.TemporaryDirectory() as directory:
            entry = Path(directory) / "check.rpr"
            source = (
                f'import "{self.module.as_posix()}" as ngf\n'
                + "\n".join(f"emit {expression}" for expression in expressions)
                + "\n"
            )
            output: list[str] = []
            Interpreter(output=output.append).run(source, str(entry))
            return output

    def test_catalog_matches_versioned_registry(self) -> None:
        output = self.run_expressions(
            'size(ngf["ngf_catalog"]())',
            'ngf["ngf_catalog_valid"]()',
            'ngf["ngf_catalog"]()[0][0]',
            'ngf["ngf_catalog"]()[13][0]',
        )
        capabilities = self.registry["capabilities"]
        self.assertEqual(output, [str(len(capabilities)), "true", capabilities[0]["id"], capabilities[-1]["id"]])
        self.assertEqual(len(capabilities), 14)
        self.assertEqual(self.registry["schema"], "reaper.nextgen-fabric.v1")

    def test_typed_profile_checks_effect_and_target_subsets(self) -> None:
        output = self.run_expressions(
            'ngf["ngf_profile_valid"](["reaper.ngf.tensor.v1", "Tensor", "tensor", 2, ["model.infer"], ["model.infer"], ["simd"], ["simd", "matrix"], "pytyliki.sve2.v1", "", "", "", "", "", false, false])',
            'ngf["ngf_profile_valid"](["reaper.ngf.crypto.v1", "PQC", "crypto", 2, ["crypto", "network"], ["crypto"], [], [], "", "", "", "", "", "", false, false])',
            'ngf["ngf_profile_valid"](["reaper.ngf.tensor.v1", "Tensor", "tensor", 2, [], [], ["simd"], ["matrix"], "pytyliki.sve2.v1", "", "", "", "", "", false, false])',
        )
        self.assertEqual(output, ["true", "false", "false"])

    def test_evidence_is_required_before_verified_lowered_and_executed_stages(self) -> None:
        output = self.run_expressions(
            'ngf["ngf_profile_valid"](["reaper.ngf.semantic.v1", "Semantic", "semantics", 3, [], [], [], [], "", "", "", "", "", "", false, false])',
            'ngf["ngf_profile_valid"](["reaper.ngf.semantic.v1", "Semantic", "semantics", 3, [], [], [], [], "", "reaper.verifier.v1", "0000000000000000000000000000000000000000000000000000000000000000", "", "", "", false, false])',
            'ngf["ngf_profile_valid"](["reaper.ngf.machine.v1", "Machine", "machine-code", 4, [], [], [], [], "", "reaper.verifier.v1", "0000000000000000000000000000000000000000000000000000000000000000", "", "", "", false, false])',
            'ngf["ngf_profile_valid"](["reaper.ngf.machine.v1", "Machine", "machine-code", 5, [], [], [], [], "x86_64.sysv.v1", "reaper.verifier.v1", "0000000000000000000000000000000000000000000000000000000000000000", "", "", "", false, false])',
        )
        self.assertEqual(output, ["false", "true", "false", "false"])

    def test_claims_need_receipts_and_named_comparisons(self) -> None:
        output = self.run_expressions(
            'ngf["ngf_profile_valid"](["reaper.ngf.bench.v1", "Benchmark", "tensor", 5, [], [], [], [], "pytyliki.sve2.v1", "reaper.verifier.v1", "abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789", "receipt.001", "", "", true, false])',
            'ngf["ngf_profile_valid"](["reaper.ngf.bench.v1", "Benchmark", "tensor", 5, [], [], [], [], "pytyliki.sve2.v1", "reaper.verifier.v1", "abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789", "receipt.001", "", "", false, true])',
            'ngf["ngf_profile_valid"](["reaper.ngf.bench.v1", "Benchmark", "tensor", 5, [], [], [], [], "pytyliki.sve2.v1", "reaper.verifier.v1", "abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789", "receipt.001", "bench.001", "baseline.001", false, true])',
        )
        self.assertEqual(output, ["true", "false", "true"])

    def test_end_to_end_example_is_executable_in_reference_runtime(self) -> None:
        output: list[str] = []
        Interpreter(output=output.append).run(
            self.example.read_text(encoding="utf-8"),
            str(self.example.resolve()),
        )
        self.assertEqual(output, ["REAPER_NEXTGEN_SEMANTIC_FABRIC:PASS"])


if __name__ == "__main__":
    unittest.main()
