from __future__ import annotations

import contextlib
import io
import tempfile
import unittest
from unittest.mock import patch
from pathlib import Path

from reaper.cli import main


class CliSubcommandTests(unittest.TestCase):
    def test_fmt_subcommand_formats_source_in_place(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "sample.rpr"
            path.write_text(
                "craft greet(name) {\n emit name   \n}\n",
                encoding="utf-8",
            )

            self.assertEqual(main(["fmt", "--write", str(path)]), 0)
            self.assertEqual(
                path.read_text(encoding="utf-8"),
                "craft greet(name) {\n    emit name\n}\n",
            )

    def test_lint_subcommand_runs_static_checks(self):
        output = io.StringIO()
        with contextlib.redirect_stdout(output):
            self.assertEqual(main(["lint", "examples/flow.rpr"]), 0)
        self.assertIn("syntax and supported types are valid", output.getvalue())

    def test_check_subcommand_is_an_explicit_alias_for_lint(self):
        output = io.StringIO()
        with contextlib.redirect_stdout(output):
            self.assertEqual(main(["check", "examples/flow.rpr"]), 0)
        self.assertIn("syntax and supported types are valid", output.getvalue())

    def test_run_subcommand_executes_source(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "sample.rpr"
            path.write_text("emit 42\n", encoding="utf-8")
            output = io.StringIO()
            with contextlib.redirect_stdout(output):
                self.assertEqual(main(["run", str(path)]), 0)
            self.assertIn("42", output.getvalue())

    def test_repl_subcommand_starts_and_exits_interactive_prompt(self):
        output = io.StringIO()
        with contextlib.redirect_stdout(output):
            with patch("builtins.input", return_value=":quit"):
                self.assertEqual(main(["repl"]), 0)
        self.assertIn("Reaper REPL", output.getvalue())

    def test_version_subcommand_reports_package_version(self):
        output = io.StringIO()
        with contextlib.redirect_stdout(output):
            self.assertEqual(main(["version"]), 0)
        self.assertIn("Reaper ", output.getvalue())


if __name__ == "__main__":
    unittest.main()
