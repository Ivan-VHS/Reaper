import json
import tempfile
import unittest
from pathlib import Path

import reaper_loom


class ReaperLoomTests(unittest.TestCase):
    def make_workspace(self, root: Path) -> None:
        (root / "src").mkdir()
        (root / "projects").mkdir()
        (root / "assets").mkdir()
        (root / "reaper-loom.json").write_text(json.dumps({
            "schema_version": 1,
            "workspace_name": "Test Loom",
            "roots": ["src", "projects", "assets"],
            "source_globs": ["**/*.reaper"],
            "project_globs": ["**/*.rpr"],
            "asset_globs": ["**/*.wav"],
            "exclude_dirs": [".git", ".loom"],
            "max_file_bytes": 2000000
        }), encoding="utf-8")

    def test_import_and_project_resource_resolution(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            self.make_workspace(root)
            (root / "src/main.reaper").write_text('import "math.reaper"\n', encoding="utf-8")
            (root / "src/math.reaper").write_text("module math\n", encoding="utf-8")
            (root / "projects/demo.rpr").write_text('FILE "../assets/kick.wav"\n', encoding="utf-8")
            (root / "assets/kick.wav").write_bytes(b"audio")
            data = reaper_loom.scan_workspace(root)
            self.assertIn({"from": "src/main.reaper", "to": "src/math.reaper", "kind": "imports", "label": "math.reaper"}, data["edges"])
            self.assertIn({"from": "projects/demo.rpr", "to": "assets/kick.wav", "kind": "references", "label": "../assets/kick.wav"}, data["edges"])
            self.assertEqual(data["summary"]["diagnostics"]["warning"], 0)

    def test_unresolved_import_is_reported(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            self.make_workspace(root)
            (root / "src/main.reaper").write_text("import missing_module\n", encoding="utf-8")
            data = reaper_loom.scan_workspace(root)
            self.assertTrue(any(d["code"] == "LOOM-W001" for d in data["diagnostics"]))

    def test_comments_do_not_create_import_edges(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            self.make_workspace(root)
            (root / "src/main.reaper").write_text("// import absent_module\n# this is an ordinary comment\n", encoding="utf-8")
            data = reaper_loom.scan_workspace(root)
            self.assertEqual(data["edges"], [])
            self.assertEqual(data["summary"]["diagnostics"]["warning"], 0)

    def test_hash_include_directive_is_resolved(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            self.make_workspace(root)
            (root / "src/main.reaper").write_text('#include "math.reaper"\n', encoding="utf-8")
            (root / "src/math.reaper").write_text("module math\n", encoding="utf-8")
            data = reaper_loom.scan_workspace(root)
            self.assertTrue(any(e["kind"] == "imports" and e["to"] == "src/math.reaper" for e in data["edges"]))

    def test_original_files_are_not_rewritten(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            self.make_workspace(root)
            source = root / "src/main.reaper"
            source.write_bytes(b"import nothing\r\n")
            before = source.read_bytes()
            data = reaper_loom.scan_workspace(root)
            reaper_loom.write_index(root, data)
            reaper_loom.write_dashboard(root, data)
            self.assertEqual(source.read_bytes(), before)


if __name__ == "__main__":
    unittest.main()
