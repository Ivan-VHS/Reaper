from __future__ import annotations

import tempfile
import unittest
from pathlib import Path

from reaper.loom import analyze_module_graph, scan_workspace


class ReaperLoomTests(unittest.TestCase):
    def test_inventory_uses_canonical_source_registry(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            (root / "hello.rpr").write_text('make greeting := "hello"\nemit greeting\n', encoding="utf-8")
            (root / "hello.ka").write_text('зроби greeting := "привіт"\n', encoding="utf-8")
            report = scan_workspace(root, include_toolchain=False)
            self.assertEqual(report["schema"], "reaper.loom.workspace.v1")
            self.assertEqual(report["summary"]["reaper_source_count"], 1)
            self.assertEqual(report["summary"]["ukrainian_source_count"], 1)
            by_path = {item["path"]: item for item in report["inventory"]}
            self.assertEqual(by_path["hello.rpr"]["format_id"], "reaper.source")
            self.assertEqual(by_path["hello.ka"]["format_id"], "reaper.source-ukrainian")
            self.assertEqual(len(report["workspace_sha256"]), 64)

    def test_inventory_does_not_follow_symlinks(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary) / "workspace"
            outside = Path(temporary) / "outside"
            root.mkdir()
            outside.mkdir()
            (outside / "hidden.rpr").write_text("emit 1\n", encoding="utf-8")
            (root / "visible.rpr").write_text("emit 2\n", encoding="utf-8")
            (root / "linked-dir").symlink_to(outside, target_is_directory=True)
            (root / "linked.rpr").symlink_to(outside / "hidden.rpr")
            report = scan_workspace(root, include_toolchain=False)
            self.assertEqual({item["path"] for item in report["inventory"]}, {"visible.rpr"})

    def test_graph_reuses_module_loader_and_reports_exports(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            (root / "helper.rpr").write_text(
                "export craft increment(value: Number) -> Number effects() {\n"
                "    yield value + 1\n}\n", encoding="utf-8")
            entry = root / "main.rpr"
            entry.write_text('import "helper.rpr" as helper\nmake value := 41\n', encoding="utf-8")
            graph = analyze_module_graph(entry, root=root)
            self.assertTrue(graph["ok"])
            self.assertEqual(graph["module_count"], 2)
            helper = next(item for item in graph["modules"] if item["path"] == "helper.rpr")
            self.assertEqual(helper["exports"][0]["name"], "increment")
            self.assertEqual(graph["edges"], [
                {"from": "main.rpr", "to": "helper.rpr", "label": "imports"}
            ])

    def test_graph_rejects_import_cycles(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            (root / "first.rpr").write_text('import "second.rpr" as second\n', encoding="utf-8")
            (root / "second.rpr").write_text('import "first.rpr" as first\n', encoding="utf-8")
            with self.assertRaises(Exception):
                analyze_module_graph(root / "first.rpr", root=root)

    def test_graph_rejects_entry_outside_workspace(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary) / "workspace"
            root.mkdir()
            outside = Path(temporary) / "outside.rpr"
            outside.write_text("emit 1\n", encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "inside"):
                analyze_module_graph(outside, root=root)


if __name__ == "__main__":
    unittest.main()
