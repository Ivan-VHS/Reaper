from __future__ import annotations

import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace

from reaper.modules import ModuleCycleError, ModuleLoader, ModuleError


class ModuleContractAnalysisTests(unittest.TestCase):
    def test_imported_effects_are_propagated_without_execution(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "main.rpr"
            helper = Path(temp) / "helper.rpr"
            helper.write_text("""
            export craft notify(message: Text) -> Nothing effects(console) {
                say(message)
            }
            """, encoding="utf-8")
            root.write_text("""
            import "helper.rpr" as helper
            make count := 1
            """, encoding="utf-8")

            loader = ModuleLoader(SimpleNamespace())
            contract = loader.scan_contracts(str(root))
            self.assertEqual(contract["effect_closure"], ["console"])
            self.assertEqual(len(contract["graph_sha256"]), 64)
            helper_record = contract["modules"][str(helper.resolve())]
            exported = helper_record["exports"][0]
            self.assertEqual(exported["name"], "notify")
            self.assertEqual(exported["inferred_effects"], ["console"])

    def test_transitive_import_effects_are_part_of_entry_closure(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "root.rpr"
            middle = Path(temp) / "middle.rpr"
            leaf = Path(temp) / "leaf.rpr"
            leaf.write_text("""
            export craft write_log() -> Nothing effects(filesystem) {
                write_json("log.json", [])
            }
            """, encoding="utf-8")
            middle.write_text('import "leaf.rpr" as leaf\n', encoding="utf-8")
            root.write_text('import "middle.rpr" as middle\n', encoding="utf-8")

            contract = ModuleLoader(SimpleNamespace()).scan_contracts(str(root))
            self.assertEqual(contract["effect_closure"], ["filesystem"])
            self.assertEqual(len(contract["modules"]), 3)

    def test_import_cycle_fails_closed(self):
        with tempfile.TemporaryDirectory() as temp:
            first = Path(temp) / "first.rpr"
            second = Path(temp) / "second.rpr"
            first.write_text('import "second.rpr" as second\n', encoding="utf-8")
            second.write_text('import "first.rpr" as first\n', encoding="utf-8")
            with self.assertRaises(ModuleCycleError):
                ModuleLoader(SimpleNamespace()).scan_contracts(str(first))

    def test_missing_import_fails_closed(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "root.rpr"
            root.write_text('import "missing.rpr" as missing\n', encoding="utf-8")
            with self.assertRaises(ModuleError):
                ModuleLoader(SimpleNamespace()).scan_contracts(str(root))


if __name__ == "__main__":
    unittest.main()
