from __future__ import annotations

import tempfile
import unittest
from pathlib import Path

from reaper import Interpreter


ROOT = Path(__file__).resolve().parents[1]
BUA_MODULE = (ROOT / "stdlib" / "bua.rpr").resolve()


class BUAUnifiedSourceTests(unittest.TestCase):
    def run_expression(self, expression: str) -> list[str]:
        with tempfile.TemporaryDirectory() as directory:
            entry = Path(directory) / "bua-check.rpr"
            source = (
                f'import "{BUA_MODULE.as_posix()}" as bua\n'
                f"emit {expression}\n"
            )
            entry.write_text(source, encoding="utf-8")
            output: list[str] = []
            Interpreter(output=output.append).run(source, str(entry))
            return output

    def test_one_import_exposes_all_twelve_domains_and_thirty_routes(self) -> None:
        self.assertEqual(self.run_expression('bua["domain_count"]()'), ["12"])
        self.assertEqual(self.run_expression('size(bua["domain_names"]())'), ["12"])
        self.assertEqual(self.run_expression('bua["legacy_binding_count"]()'), ["30"])
        self.assertEqual(self.run_expression('bua["domain_find"]("memory")[0]'), ["memory"])
        self.assertEqual(
            self.run_expression('bua["legacy_domain_module"]("Centen")["memory_quota_valid"]([1, 1, 1, 1])'),
            ["true"],
        )

    def test_catalogue_access_is_bounded_and_integer_only(self) -> None:
        self.assertEqual(
            self.run_expression('bua["domain_at"](1.5) == nothing'),
            ["true"],
        )
        self.assertEqual(
            self.run_expression('bua["legacy_binding_at"](-1) == nothing'),
            ["true"],
        )
        self.assertEqual(
            self.run_expression('bua["legacy_binding_at"](1.5) == nothing'),
            ["true"],
        )
        self.assertEqual(
            self.run_expression('bua["language"]["language_result_error"]("RPR-TEST-0001", "bad input")[0]'),
            ["err"],
        )

    def test_all_sixty_six_foundation_profiles_are_reachable(self) -> None:
        self.assertEqual(self.run_expression('bua["foundation_count"]()'), ["66"])
        self.assertEqual(self.run_expression('bua["foundation_validate"]()'), ["true"])
        self.assertEqual(
            self.run_expression('bua["language"]["foundations"]["foundation_group_count"]()'),
            ["14"],
        )
        self.assertEqual(
            self.run_expression('size(bua["language"]["foundations"]["foundation_catalog"]())'),
            ["66"],
        )

    def test_result_and_fixed_width_numeric_primitives_are_canonical(self) -> None:
        self.assertEqual(
            self.run_expression('bua["language"]["language_result_valid"](bua["language"]["language_result_ok"](42))'),
            ["true"],
        )
        self.assertEqual(
            self.run_expression('bua["language"]["language_checked_add"](120, 10, 8, false)'),
            ["130"],
        )
        self.assertEqual(
            self.run_expression('size(bua["language"]["language_checked_add"](250, 10, 8, false))'),
            ["0"],
        )
        self.assertEqual(
            self.run_expression('size(bua["language"]["language_checked_subtract"](0, 1, 8, false))'),
            ["0"],
        )

    def test_runtime_memory_and_concurrency_facades_call_existing_contracts(self) -> None:
        self.assertEqual(
            self.run_expression('bua["runtime"]["runtime_transition_allowed"]("declared", "prepared")'),
            ["true"],
        )
        self.assertEqual(
            self.run_expression('bua["memory"]["memory_budget_remaining"](100, 35)'),
            ["65"],
        )
        self.assertEqual(
            self.run_expression('bua["memory"]["memory_quota_valid"]([100, 8, 1024, 4096])'),
            ["true"],
        )
        self.assertEqual(
            self.run_expression('bua["concurrency"]["concurrency_queue_admit"](3, 1, 4)'),
            ["true"],
        )
        self.assertEqual(
            self.run_expression('bua["concurrency"]["concurrency_cancel_transition_valid"]("running", "cancel-requested")'),
            ["true"],
        )

    def test_data_modules_and_security_remain_explicit(self) -> None:
        self.assertEqual(
            self.run_expression('bua["data"]["data_snapshot_read"](bua["data"]["data_snapshot_write"](bua["data"]["data_snapshot_empty"](), "key", 9), "key")[1]'),
            ["9"],
        )
        self.assertEqual(
            self.run_expression('bua["security"]["security_effect_authorize"](["io.read"], ["io.read"])[0]'),
            ["ok"],
        )
        self.assertEqual(
            self.run_expression('bua["security"]["security_effect_authorize"](["network"], ["io.read"])[0]'),
            ["err"],
        )

    def test_module_graph_interop_and_text_domains_are_connected(self) -> None:
        self.assertEqual(
            self.run_expression('bua["modules"]["modules_graph_validate"](["a", "b"], [["a", "b"]])[0]'),
            ["true"],
        )
        self.assertEqual(
            self.run_expression('bua["interop"]["interop_target_validate"](bua["interop"]["targets"]["target_record"]("host", "x86_64", 64, "little", "sysv64", []))'),
            ["true"],
        )
        self.assertEqual(
            self.run_expression('bua["text"]["text_alias_canonical"]("make")'),
            ["make"],
        )

    def test_delivery_domain_uses_a_single_workflow_contract(self) -> None:
        self.assertEqual(
            self.run_expression('bua["delivery"]["delivery_workflow_validate"]([["compile", [], "passed", true]])[0]'),
            ["true"],
        )


if __name__ == "__main__":
    unittest.main()
