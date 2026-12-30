from __future__ import annotations

import io
import json
import tempfile
import unittest
from pathlib import Path
import tarfile

from reaper.ui_builder import load_design_from_source, serialize_ui_declaration
from reaper.ui_workbench_catalog import (
    UIWorkbenchCatalogError,
    load_workbench_catalog,
    read_workbench_source,
)

ARCHIVE = (
    Path(__file__).resolve().parents[1]
    / "examples" / "ui-workbenches" / "ui-workbenches-pack.tar.gz"
)


class UIWorkbenchCatalogTests(unittest.TestCase):
    def test_catalog_contains_all_fifteen_unique_workbenches(self) -> None:
        templates = load_workbench_catalog(ARCHIVE)
        self.assertEqual(len(templates), 15)
        self.assertEqual(len({item.id for item in templates}), 15)
        self.assertEqual(len({item.file for item in templates}), 15)

    def test_each_template_round_trips_through_the_canonical_ui_model(self) -> None:
        for template in load_workbench_catalog(ARCHIVE):
            with self.subTest(template=template.id):
                design = load_design_from_source(template.source, template.file)
                self.assertEqual(design.name, template.name)
                self.assertEqual(
                    load_design_from_source(serialize_ui_declaration(design)), design
                )

    def test_template_source_is_a_single_canonical_ui_declaration(self) -> None:
        for template in load_workbench_catalog(ARCHIVE):
            with self.subTest(template=template.id):
                self.assertTrue(template.source.startswith("make ui := "))
                self.assertEqual(template.source.count("make ui :="), 1)
                self.assertNotIn("flow ", template.source)
                self.assertNotIn("import ", template.source)

    def test_unknown_template_is_rejected(self) -> None:
        with self.assertRaisesRegex(UIWorkbenchCatalogError, "unknown workbench"):
            read_workbench_source("../../outside", ARCHIVE)

    def test_archive_path_traversal_is_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "bad.tar.gz"
            manifest = {
                "schema": "reaper.ui-workbench-catalog.v1",
                "version": 1,
                "templates": [{
                    "id": "escape", "name": "Escape", "category": "test",
                    "description": "Invalid path", "file": "../outside.rpr",
                    "source_archive": "outside.zip",
                }],
            }
            with tarfile.open(path, "w:gz") as archive:
                payloads = (
                    ("manifest.json", json.dumps(manifest).encode("utf-8")),
                    ("../outside.rpr", b"make ui := {}"),
                )
                for name, payload in payloads:
                    member = tarfile.TarInfo(name)
                    member.size = len(payload)
                    archive.addfile(member, io.BytesIO(payload))
            with self.assertRaisesRegex(UIWorkbenchCatalogError, "unsafe member"):
                load_workbench_catalog(path)

    def test_unreferenced_archive_members_are_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "extra.tar.gz"
            with tarfile.open(ARCHIVE, "r:gz") as original:
                members = original.getmembers()
                with tarfile.open(path, "w:gz") as target:
                    for source in members:
                        stream = original.extractfile(source)
                        payload = stream.read() if stream is not None else b""
                        copied = tarfile.TarInfo(source.name)
                        copied.size = len(payload)
                        target.addfile(copied, io.BytesIO(payload))
                    extra = tarfile.TarInfo("unlisted.txt")
                    extra.size = 1
                    target.addfile(extra, io.BytesIO(b"x"))
            with self.assertRaisesRegex(UIWorkbenchCatalogError, "unreferenced"):
                load_workbench_catalog(path)


if __name__ == "__main__":
    unittest.main()
