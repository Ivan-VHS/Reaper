from __future__ import annotations

import importlib.util
import json
import tempfile
import unittest
import zipfile
from pathlib import Path

MODULE = Path(__file__).resolve().parents[1] / "tools" / "package_compiler.py"
SPEC = importlib.util.spec_from_file_location("package_compiler", MODULE)
assert SPEC is not None and SPEC.loader is not None
PACKAGER = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(PACKAGER)


class CompilerDistributionTests(unittest.TestCase):
    def make_source(self, root: Path) -> None:
        (root / "reaper").mkdir()
        (root / "tests").mkdir()
        (root / ".git").mkdir()
        (root / "build").mkdir()
        (root / "dist").mkdir()
        (root / "pyproject.toml").write_text(
            '[project]\nname = "reaper-lang"\nversion = "0.2.0"\n', encoding="utf-8"
        )
        (root / "reaper" / "__init__.py").write_text("__version__ = '0.2.0'\n", encoding="utf-8")
        (root / "tests" / "test_core.py").write_text("assert True\n", encoding="utf-8")
        (root / ".git" / "config").write_text("private\n", encoding="utf-8")
        (root / "build" / "old.o").write_bytes(b"build")
        (root / "dist" / "old.zip").write_bytes(b"dist")

    def test_contains_sources_manifest_and_sha256(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory) / "source"
            root.mkdir()
            self.make_source(root)
            output = Path(directory) / "out" / "Reaper.zip"
            archive_path, checksum = PACKAGER.build(root, output)
            self.assertTrue(archive_path.is_file())
            self.assertTrue(checksum.is_file())
            with zipfile.ZipFile(archive_path) as archive:
                names = set(archive.namelist())
                self.assertIn("Reaper/reaper/__init__.py", names)
                self.assertIn("Reaper/compiler-distribution.json", names)
                self.assertFalse(any("/.git/" in name for name in names))
                self.assertFalse(any("/build/" in name for name in names))
                self.assertFalse(any("/dist/" in name for name in names))
                manifest = json.loads(archive.read("Reaper/compiler-distribution.json"))
            self.assertEqual(manifest["schema"], "reaper.compiler-distribution.v1")
            self.assertEqual(manifest["file_count"], 3)
            self.assertFalse(manifest["prebuilt_executable_included"])

    def test_build_is_reproducible(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory) / "source"
            root.mkdir()
            self.make_source(root)
            first, second = Path(directory) / "one.zip", Path(directory) / "two.zip"
            PACKAGER.build(root, first)
            PACKAGER.build(root, second)
            self.assertEqual(first.read_bytes(), second.read_bytes())

    def test_rejects_output_inside_source_tree(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory) / "source"
            root.mkdir()
            self.make_source(root)
            with self.assertRaises(PACKAGER.PackageError):
                PACKAGER.build(root, root / "dist" / "bundle.zip")


if __name__ == "__main__":
    unittest.main()
