"""Regression tests for the native Reaper Studio workbench services."""
from __future__ import annotations

import json
from pathlib import Path
import tempfile
import unittest
import zipfile

from reaper.parser import parse
from reaper.studio_native import (
    inspect_source,
    serialize_ast,
    source_flow_rows,
    source_html_document,
    write_source_archive,
)


STARTER = """craft double(value) {
    yield value * 2
}

make values := [1, 2, 3, 4]
emit values :: map(double)
"""


class NativeAstWorkbenchTests(unittest.TestCase):
    def test_source_inspection_uses_canonical_parser_and_typechecker(self) -> None:
        snapshot = inspect_source(STARTER, "main.rpr")
        self.assertIsNone(snapshot["error"])
        self.assertIsNotNone(snapshot["tree"])
        self.assertGreater(snapshot["node_count"], 0)
        self.assertGreater(snapshot["source_bytes"], 0)

    def test_ast_serialization_preserves_kinds_values_and_locations(self) -> None:
        tree = parse(STARTER, "main.rpr")
        record = serialize_ast(tree)
        self.assertEqual(record["kind"], "program")
        self.assertTrue(record["children"])
        self.assertIn("location", record)
        self.assertIn("kind", record["children"][0])

    def test_ast_serialization_enforces_node_budget(self) -> None:
        tree = parse(STARTER, "main.rpr")
        record = serialize_ast(tree, max_nodes=1)
        self.assertTrue(record["children"])
        self.assertEqual(record["children"][0]["kind"], "truncated")

    def test_flow_rows_reflect_source_order_and_pipeline_operator(self) -> None:
        tree = parse(STARTER, "main.rpr")
        rows = source_flow_rows(tree)
        self.assertEqual(len(rows), 3)
        self.assertEqual([row["index"] for row in rows], [1, 2, 3])
        self.assertEqual(rows[-1]["pipelines"], 1)
        self.assertEqual(rows[-1]["pipeline_lines"], (6,))

    def test_oversized_source_is_rejected_before_parsing(self) -> None:
        snapshot = inspect_source(" " * (262_145), "large.rpr")
        self.assertIsNone(snapshot["tree"])
        self.assertIn("limited", snapshot["error"])

    def test_html_export_is_a_escaped_source_viewer(self) -> None:
        document = source_html_document('emit "</code><script>alert(1)</script>"', "demo.rpr")
        self.assertIn("<!doctype html>", document.lower())
        self.assertIn("&lt;script&gt;", document)
        self.assertNotIn("<script>", document)
        self.assertIn("demo.rpr", document)


class NativeSourceArchiveTests(unittest.TestCase):
    def test_archive_contains_active_unsaved_buffer_and_hash_manifest(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            active = root / "main.rpr"
            active.write_text('emit "disk version"\n', encoding="utf-8")
            (root / "notes.txt").write_text("not a source file", encoding="utf-8")
            destination = root / "source.zip"
            result = write_source_archive(root, active, 'emit "unsaved buffer"\n', destination)
            self.assertEqual(result["file_count"], 1)
            with zipfile.ZipFile(destination) as archive:
                self.assertEqual(archive.read("main.rpr").decode("utf-8"), 'emit "unsaved buffer"\n')
                manifest = json.loads(archive.read("reaper-studio-manifest.json"))
            self.assertEqual(manifest["kind"], "source-only")
            self.assertEqual(manifest["files"][0]["path"], "main.rpr")
            self.assertEqual(len(manifest["files"][0]["sha256"]), 64)

    def test_archive_rejects_missing_project_and_source(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaises(ValueError):
                write_source_archive(None, None, "", Path(directory) / "empty.zip")


if __name__ == "__main__":
    unittest.main()
