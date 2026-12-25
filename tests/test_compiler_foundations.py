from __future__ import annotations

import unittest
from pathlib import Path

from reaper.runtime import Interpreter


class ReaperCompilerFoundationPrograms(unittest.TestCase):
    def run_program(self, relative_path: str, expected: str) -> list[str]:
        path = Path(__file__).resolve().parents[1] / relative_path
        output: list[str] = []
        Interpreter(output=output.append).run(
            path.read_text(encoding="utf-8"), str(path)
        )
        self.assertEqual(output[-1], expected)
        return output

    def test_generic_result_option_and_effect_contracts(self) -> None:
        self.run_program("selfhost/type_system.rpr", "SELFHOST_TYPE_SYSTEM_OK")

    def test_region_borrow_and_deterministic_drop_contracts(self) -> None:
        self.run_program("selfhost/ownership.rpr", "SELFHOST_OWNERSHIP_OK")

    def test_typed_hir_mir_lir_span_preservation(self) -> None:
        self.run_program("selfhost/typed_pipeline.rpr", "SELFHOST_TYPED_PIPELINE_OK")

    def test_offline_package_manifest_and_lock_contract(self) -> None:
        self.run_program("selfhost/package_contract.rpr", "SELFHOST_PACKAGE_CONTRACT_OK")

    def test_reaper_native_bounded_bytecode_vm(self) -> None:
        self.run_program("selfhost/bytecode_vm_tests.rpr", "SELFHOST_BYTECODE_VM_OK")

    def test_reaper_only_bootstrap_contract(self) -> None:
        self.run_program("selfhost/bootstrap_contract_tests.rpr", "SELFHOST_BOOTSTRAP_CONTRACT_OK")

    def test_reaper_native_elf64_writer(self) -> None:
        self.run_program("selfhost/elf64_writer_tests.rpr", "SELFHOST_ELF64_WRITER_OK")

    def test_reaper_native_object_pipeline_integration(self) -> None:
        self.run_program("selfhost/object_pipeline_tests.rpr", "REAPER_OBJECT_PIPELINE_BOUNDARY_OK")

    def test_reaper_native_x86_64_machine_codegen(self) -> None:
        self.run_program("selfhost/x86_64_codegen_tests.rpr", "SELFHOST_X86_64_CODEGEN_OK")

    def test_reaper_native_source_to_bytecode_pipeline(self) -> None:
        self.run_program("selfhost/native_expression_pipeline_tests.rpr", "SELFHOST_NATIVE_EXPRESSION_PIPELINE_OK")

    def test_reaper_native_test_runner(self) -> None:
        self.run_program("selfhost/reaper_test_runner.rpr", "REAPER_NATIVE_TEST_RUNNER_V1:PASS")

    def test_reaper_native_sha256(self) -> None:
        self.run_program("selfhost/sha256_tests.rpr", "SELFHOST_SHA256_OK")


if __name__ == "__main__":
    unittest.main()
