from __future__ import annotations

import gc
import json
import tempfile
import unittest
import weakref
from pathlib import Path

from reaper.epoch import EpochCapacityError
from reaper.neko_addons import (
    NekoAddonError,
    NekoAddonExecution,
    NekoAddonRegistry,
)


class NekoAddonRegistryTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.registry = NekoAddonRegistry.load()

    def test_registry_normalizes_all_module_sheets(self) -> None:
        self.assertEqual(len(self.registry.modules), 63)
        self.assertEqual(self.registry.get("neko").id, "neko")
        self.assertEqual(len(self.registry.list_modules("core-runtime")), 10)
        self.assertEqual(len(self.registry.adapter_modules()), 14)
        self.assertEqual(len(self.registry.list_modules("runtime-domain")), 39)
        self.assertEqual(self.registry.source["normalized_record_count"], 7_938)

    def test_registry_is_owned_by_neko_catalog(self) -> None:
        self.assertEqual(self.registry.source["catalog_identity"], "NEKO profile catalog")

    def test_canonical_reaper_flow_contract_is_preserved(self) -> None:
        self.assertEqual(self.registry.language["canonical_flow_operator"], "::")
        self.assertEqual(self.registry.language["spreadsheet_flow_marker"], "~>")
        self.assertEqual(
            self.registry.language["spreadsheet_flow_marker_status"],
            "documentation-only; not a Reaper operator",
        )
        self.assertEqual(self.registry.language["bind_marker_status"],
            "catalog metadata; not a Reaper keyword or executable statement")
        self.assertEqual(len(self.registry.find_token("~>")), 1)
        self.assertEqual(self.registry.find_token("~>")[0].id, "flow")

    def test_foreign_adapters_are_catalog_only(self) -> None:
        adapters = self.registry.adapter_modules()
        self.assertEqual(len(adapters), 14)
        self.assertTrue(all(item.adapter_readiness == "catalog-only" for item in adapters))

    def test_exact_token_search_does_not_guess(self) -> None:
        self.assertEqual(self.registry.find_token("МОСТ")[0].id, "most")
        self.assertEqual(self.registry.find_token("MOST"), ())
        self.assertEqual(self.registry.get("epoch").id, "epoch")

    def test_registry_rejects_wrong_addon_host_contract(self) -> None:
        source_path = Path(__file__).resolve().parents[1] / "reaper" / "neko_addon_registry.v1.json"
        data = json.loads(source_path.read_text(encoding="utf-8"))
        data["addon"]["host"] = "NEKA"
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "registry.json"
            path.write_text(json.dumps(data), encoding="utf-8")
            with self.assertRaisesRegex(NekoAddonError, "NEKO host contract"):
                NekoAddonRegistry.load(path)

    def test_invalid_operator_contract_is_rejected(self) -> None:
        source_path = Path(__file__).resolve().parents[1] / "reaper" / "neko_addon_registry.v1.json"
        data = json.loads(source_path.read_text(encoding="utf-8"))
        data["language"]["canonical_flow_operator"] = "~>"
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "registry.json"
            path.write_text(json.dumps(data), encoding="utf-8")
            with self.assertRaisesRegex(NekoAddonError, "canonical ::"):
                NekoAddonRegistry.load(path)


class NekoAddonCliTests(unittest.TestCase):
    def test_addon_cli_is_hosted_by_neko(self) -> None:
        from contextlib import redirect_stdout
        from io import StringIO
        from reaper.neko import main as neko_main

        output = StringIO()
        with redirect_stdout(output):
            result = neko_main(["addon", "validate"])
        self.assertEqual(result, 0)
        self.assertIn("NEKO", output.getvalue())
        self.assertIn("63 modules", output.getvalue())


class NekoAddonEpochTests(unittest.TestCase):
    def test_success_commits_state_and_releases_epoch_objects(self) -> None:
        class Retained:
            pass

        def operation(epoch):
            epoch.retain(Retained())
            epoch.patch(("count",), 2)
            epoch.bind("ready", True)
            return "committed"

        receipt = NekoAddonExecution.run_epoch({"count": 1}, operation)
        self.assertEqual(receipt.value, "committed")
        self.assertEqual(receipt.snapshot.payload, {"count": 2, "ready": True})
        self.assertEqual(receipt.snapshot.generation, 1)
        self.assertEqual(receipt.retained_objects, 1)
        self.assertEqual(receipt.released_objects, 1)
        self.assertEqual(receipt.epoch_generation, 1)

    def test_failed_operation_rolls_back_and_releases_retained_reference(self) -> None:
        class Retained:
            pass

        references = []

        def operation(epoch):
            item = Retained()
            references.append(weakref.ref(item))
            epoch.retain(item)
            epoch.patch(("count",), 99)
            raise RuntimeError("abort epoch")

        with self.assertRaisesRegex(RuntimeError, "abort epoch"):
            NekoAddonExecution.run_epoch({"count": 1}, operation)
        gc.collect()
        self.assertIsNone(references[0]())

    def test_epoch_capacity_is_enforced_and_failure_does_not_commit(self) -> None:
        def operation(epoch):
            epoch.retain(object())
            epoch.retain(object())

        with self.assertRaises(EpochCapacityError):
            NekoAddonExecution.run_epoch({}, operation, max_objects=1)

    def test_non_callable_operation_is_rejected(self) -> None:
        with self.assertRaisesRegex(NekoAddonError, "must be callable"):
            NekoAddonExecution.run_epoch({}, None)  # type: ignore[arg-type]


if __name__ == "__main__":
    unittest.main()
