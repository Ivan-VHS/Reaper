from __future__ import annotations

import json
import unittest
from pathlib import Path

from reaper import Interpreter
from reaper.lexer import tokenize
from reaper.parser import parse


class SelfHostingBootstrapTests(unittest.TestCase):
    def _run_selfhost_program(self, relative_path: str, expected: str) -> None:
        program = Path(__file__).resolve().parents[1] / relative_path
        output: list[str] = []
        Interpreter(output=output.append).run(program.read_text(encoding="utf-8"), str(program))
        self.assertEqual(output, [expected])

    def test_reaper_written_lexer_runs_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/lexer.rpr", "SELFHOST_LEXER_OK")

    def test_reaper_written_parser_runs_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/parser.rpr", "SELFHOST_PARSER_OK")

    def test_reaper_frameworks_run_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/frameworks.rpr", "SELFHOST_FRAMEWORKS_OK")

    def test_reaper_compiler_core_runs_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/compiler_core.rpr", "SELFHOST_COMPILER_CORE_OK")

    def test_reaper_intent_framework_runs_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/intent_framework.rpr", "SELFHOST_INTENT_FRAMEWORK_OK")


    def test_reaper_written_token_stream_runs_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/token_stream.rpr", "SELFHOST_TOKEN_STREAM_OK")

    def test_reaper_written_diagnostics_run_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/diagnostics.rpr", "SELFHOST_DIAGNOSTICS_OK")

    def test_reaper_written_line_index_runs_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/line_index.rpr", "SELFHOST_LINE_INDEX_OK")

    def test_reaper_written_ast_contract_runs_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/ast.rpr", "SELFHOST_AST_OK")

    def test_reaper_written_operator_table_runs_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/operator_table.rpr", "SELFHOST_OPERATOR_TABLE_OK")

    def test_reaper_written_unicode_lexer_runs_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/lexer.rpr", "SELFHOST_LEXER_OK")

    def test_reaper_written_type_system_runs_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/type_system.rpr", "SELFHOST_TYPE_SYSTEM_OK")

    def test_reaper_written_ir_verifier_runs_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/ir.rpr", "SELFHOST_IR_OK")

    def test_reaper_written_optimizer_runs_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/optimizer.rpr", "SELFHOST_OPTIMIZER_OK")

    def test_reaper_written_bytecode_engine_runs_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/bytecode.rpr", "SELFHOST_BYTECODE_OK")

    def test_reaper_written_memory_model_runs_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/memory_model.rpr", "SELFHOST_MEMORY_MODEL_OK")

    def test_reaper_written_runtime_core_validates_exact_integer_widths(self) -> None:
        self._run_selfhost_program("selfhost/runtime_core_tests.rpr", "SELFHOST_RUNTIME_CORE_OK")

    def test_reaper_written_bytecode_vm_uses_the_shared_runtime_core(self) -> None:
        self._run_selfhost_program("selfhost/bytecode_vm_tests.rpr", "SELFHOST_BYTECODE_VM_OK")

    def test_reaper_written_ownership_model_runs_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/ownership.rpr", "SELFHOST_OWNERSHIP_OK")

    def test_reaper_written_collections_run_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/collections.rpr", "SELFHOST_COLLECTIONS_OK")

    def test_reaper_written_module_graph_runs_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/module_graph.rpr", "SELFHOST_MODULE_GRAPH_OK")

    def test_reaper_written_scope_model_runs_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/scopes.rpr", "SELFHOST_SCOPE_OK")

    def test_reaper_written_generic_unifier_runs_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/generics.rpr", "SELFHOST_GENERICS_OK")

    def test_reaper_written_dabi64_contract_runs_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/dabi64.rpr", "SELFHOST_DABI64_OK")

    def test_reaper_written_hardware_contract_runs_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/hardware_contract.rpr", "SELFHOST_HARDWARE_CONTRACT_OK")

    def test_reaper_processor_kernel_v1_runs_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("examples/processor_kernel.rpr", "REAPER_PROCESSOR_KERNEL_V1_OK")

    def test_reaper_written_engine_foundry_runs_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/engine_foundry.rpr", "SELFHOST_ENGINE_FOUNDRY_OK")

    def test_reaper_written_lsp_positions_run_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/lsp_positions.rpr", "SELFHOST_LSP_POSITIONS_OK")

    def test_reaper_written_repository_os_contract_runs_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program("selfhost/repository_os.rpr", "SELFHOST_REPOSITORY_OS_OK")

    def test_reaper_execution_kernel_runs_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program(
            "selfhost/execution_kernel_tests.rpr",
            "SELFHOST_EXECUTION_KERNEL_TESTS_OK",
        )

    def test_reaper_execution_kernel_v2_runs_on_the_reference_runtime(self) -> None:
        self._run_selfhost_program(
            "selfhost/execution_kernel_v2_tests.rpr",
            "SELFHOST_EXECUTION_KERNEL_V2_OK",
        )

    def test_stage_zero_smoke_covers_functions_loops_lists_imports_and_output(self) -> None:
        self._run_selfhost_program(
            "selfhost/bootstrap_stage0_smoke.rpr",
            "BOOTSTRAP_STAGE0_SMOKE_OK",
        )

    def test_five_domains_share_the_verified_native_codegen_path(self) -> None:
        self._run_selfhost_program(
            "selfhost/five_domain_native_codegen.rpr",
            "REAPER_FIVE_DOMAIN_NATIVE_CODEGEN_OK",
        )


if __name__ == "__main__":
    unittest.main()
