from __future__ import annotations

import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from reaper.format_cli import main
from reaper.formatter import MAX_SOURCE_CHARS


class FormatCliTests(unittest.TestCase):
    def test_check_mode_reports_changes_without_writing(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "sample.rpr"
            original = "craft greet(name) {\n emit name   \n}\n"
            path.write_text(original, encoding="utf-8")

            with patch("builtins.print") as output:
                self.assertEqual(main(["--check", str(path)]), 1)

            self.assertEqual(path.read_text(encoding="utf-8"), original)
            output.assert_called_once()

    def test_diff_mode_is_read_only(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "sample.rpr"
            original = "craft greet(name) {\n emit name   \n}\n"
            path.write_text(original, encoding="utf-8")

            with patch("sys.stdout") as output:
                self.assertEqual(main(["--diff", str(path)]), 1)

            self.assertEqual(path.read_text(encoding="utf-8"), original)
            self.assertTrue(output.writelines.called)

    def test_write_mode_atomically_formats_and_is_idempotent(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "sample.rpr"
            path.write_text("craft greet(name) {\n emit name   \n}", encoding="utf-8")

            self.assertEqual(main([str(path)]), 0)
            formatted = "craft greet(name) {\n    emit name\n}\n"
            self.assertEqual(path.read_text(encoding="utf-8"), formatted)
            self.assertEqual(main(["--check", str(path)]), 0)
            self.assertEqual(
                [item.name for item in path.parent.iterdir()],
                ["sample.rpr"],
            )

    def test_rejects_oversized_files_before_replacing_them(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "oversized.rpr"
            original = b"x" * (MAX_SOURCE_CHARS * 4 + 1)
            path.write_bytes(original)

            self.assertEqual(main([str(path)]), 2)
            self.assertEqual(path.stat().st_size, len(original))

    def test_rejects_non_rpr_files_without_modifying_them(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "source.js"
            path.write_text("const value = 1;\n", encoding="utf-8")
            self.assertEqual(main([str(path)]), 2)
            self.assertEqual(path.read_text(encoding="utf-8"), "const value = 1;\n")


if __name__ == "__main__":
    unittest.main()
