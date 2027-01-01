from __future__ import annotations

import importlib.util
import tempfile
import unittest
from pathlib import Path

MODULE = Path(__file__).with_name("font_manager.py")
spec = importlib.util.spec_from_file_location("font_manager", MODULE)
font_manager = importlib.util.module_from_spec(spec)
assert spec and spec.loader
spec.loader.exec_module(font_manager)


class FontManagerTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        root = Path(self.temp.name)
        self.source = root / "source"
        self.destination = root / "installed"
        self.source.mkdir()
        (self.source / "MoraSans.ttf").write_bytes(b"font-v1")
        (self.source / "MoraMono.otf").write_bytes(b"font-mono")

    def tearDown(self):
        self.temp.cleanup()

    def test_install_creates_sha256_manifest(self):
        result = font_manager.install(self.source, self.destination, refresh=False, vendor="Test")
        self.assertEqual(set(result["installed"]), {"MoraSans.ttf", "MoraMono.otf"})
        report = font_manager.status(self.destination, "Test")
        self.assertTrue(all(item["verified"] for item in report["files"]))

    def test_replace_changes_only_a_manager_owned_font(self):
        font_manager.install(self.source, self.destination, refresh=False, vendor="Test")
        (self.source / "MoraSans.ttf").write_bytes(b"font-v2")
        with self.assertRaises(font_manager.FontManagerError):
            font_manager.install(self.source, self.destination, refresh=False, vendor="Test")
        result = font_manager.install(self.source, self.destination, replace=True,
                                      refresh=False, vendor="Test")
        self.assertEqual(result["replaced"], ["MoraSans.ttf"])
        self.assertEqual((self.destination / "MoraSans.ttf").read_bytes(), b"font-v2")

    def test_unmanaged_files_are_never_overwritten(self):
        self.destination.mkdir()
        (self.destination / "MoraSans.ttf").write_bytes(b"personal-font")
        with self.assertRaises(font_manager.FontManagerError):
            font_manager.install(self.source, self.destination, replace=True,
                                 refresh=False, vendor="Test")
        self.assertEqual((self.destination / "MoraSans.ttf").read_bytes(), b"personal-font")

    def test_uninstall_preserves_modified_and_unknown_files(self):
        font_manager.install(self.source, self.destination, refresh=False, vendor="Test")
        (self.destination / "MoraSans.ttf").write_bytes(b"changed-by-user")
        (self.destination / "notes.txt").write_text("keep", encoding="utf-8")
        result = font_manager.uninstall(self.destination, refresh=False, vendor="Test")
        self.assertEqual([r["filename"] for r in result["removed"]], ["MoraMono.otf"])
        self.assertEqual(result["protected"], ["MoraSans.ttf"])
        self.assertTrue((self.destination / "notes.txt").exists())

    def test_dry_run_does_not_create_destination(self):
        result = font_manager.install(self.source, self.destination, dry_run=True,
                                      refresh=False, vendor="Test")
        self.assertTrue(result["dry_run"])
        self.assertFalse(self.destination.exists())

    def test_non_font_files_are_ignored(self):
        (self.source / "notes.txt").write_text("not a font", encoding="utf-8")
        result = font_manager.install(self.source, self.destination, refresh=False, vendor="Test")
        self.assertEqual(len(result["installed"]), 2)
        self.assertFalse((self.destination / "notes.txt").exists())


if __name__ == "__main__":
    unittest.main()
