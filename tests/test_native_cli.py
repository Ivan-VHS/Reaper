from __future__ import annotations

import contextlib
import io
import os
import subprocess
import tempfile
import unittest
from unittest.mock import patch
from pathlib import Path

from reaper.cli import main
from reaper.native_compiler import NativeToolchainError, find_c_compiler


class NativeCompilerCliTests(unittest.TestCase):
    def test_cache_directory_requires_native_build(self) -> None:
        with tempfile.TemporaryDirectory(prefix="reaper-native-cli-cache-") as folder:
            with self.assertRaises(SystemExit) as error:
                main(["--cache-dir", str(Path(folder) / "cache")])
        self.assertEqual(error.exception.code, 2)

    def test_emit_c_writes_source_file(self) -> None:
        with tempfile.TemporaryDirectory(prefix="reaper-native-cli-") as folder:
            source = Path(folder) / "program.rpr"
            c_file = Path(folder) / "program.c"
            source.write_text("emit 2 + 3\n", encoding="utf-8")
            output = io.StringIO()
            with contextlib.redirect_stdout(output):
                result = main([str(source), "--emit-c", str(c_file)])
            self.assertEqual(result, 0, output.getvalue())
            self.assertIn("int main(void)", c_file.read_text(encoding="utf-8"))

    def test_explicit_python_backend_runs_treewalk(self) -> None:
        with tempfile.TemporaryDirectory(prefix="reaper-backend-py-") as folder:
            source = Path(folder) / "program.rpr"
            source.write_text("emit 2 + 3\n", encoding="utf-8")
            output = io.StringIO()
            with contextlib.redirect_stdout(output):
                result = main(["--backend=py", str(source)])
            self.assertEqual(result, 0, output.getvalue())
            self.assertEqual(output.getvalue(), "5\n")

    def test_auto_backend_requires_explicit_fallback_permission(self) -> None:
        with tempfile.TemporaryDirectory(prefix="reaper-backend-auto-") as folder:
            source = Path(folder) / "program.rpr"
            source.write_text("emit [1, 2, 3]\n", encoding="utf-8")
            output = io.StringIO()
            errors = io.StringIO()
            with contextlib.redirect_stdout(output), contextlib.redirect_stderr(errors):
                result = main(["--backend=auto", str(source)])
            self.assertEqual(result, 1)
            self.assertEqual(output.getvalue(), "")
            self.assertIn("--allow-fallback", errors.getvalue())
            self.assertNotIn("[1, 2, 3]", output.getvalue())

    def test_auto_backend_reports_opted_in_python_fallback_as_json(self) -> None:
        with tempfile.TemporaryDirectory(prefix="reaper-backend-auto-") as folder:
            source = Path(folder) / "program.rpr"
            source.write_text("emit [1, 2, 3]\n", encoding="utf-8")
            output = io.StringIO()
            errors = io.StringIO()
            with contextlib.redirect_stdout(output), contextlib.redirect_stderr(errors):
                result = main(["--backend=auto", "--allow-fallback", "--json", str(source)])
            self.assertEqual(result, 0)
            report = __import__("json").loads(output.getvalue())
            self.assertTrue(report["ok"])
            self.assertEqual(report["requested_backend"], "auto")
            self.assertEqual(report["backend"], "py")
            self.assertEqual(report["output"], ["[1, 2, 3]"])
            self.assertEqual(report["fallback"]["from"], "native")
            self.assertEqual(report["fallback"]["to"], "py")
            self.assertTrue(report["fallback"]["reason"])
            self.assertEqual(errors.getvalue(), "")

    def test_auto_backend_does_not_fallback_after_native_runtime_error(self) -> None:
        try:
            find_c_compiler()
        except NativeToolchainError:
            self.skipTest("GCC-compatible C compiler is not installed")
        with tempfile.TemporaryDirectory(prefix="reaper-backend-auto-") as folder:
            source = Path(folder) / "program.rpr"
            source.write_text("emit 1 // 0\n", encoding="utf-8")
            output = io.StringIO()
            errors = io.StringIO()
            with contextlib.redirect_stdout(output), contextlib.redirect_stderr(errors):
                result = main(["--backend=auto", "--allow-fallback", str(source)])
            self.assertNotEqual(result, 0)
            self.assertNotIn("falling back to Python", errors.getvalue())

    def test_auto_backend_does_not_mask_native_c_compiler_failure(self) -> None:
        with tempfile.TemporaryDirectory(prefix="reaper-backend-auto-") as folder:
            source = Path(folder) / "program.rpr"
            source.write_text("emit 2 + 3\n", encoding="utf-8")
            output = io.StringIO()
            errors = io.StringIO()
            failed = subprocess.CompletedProcess(["fakecc"], 1, "", "synthetic C compiler failure")
            with patch("reaper.native_compiler.find_c_compiler", return_value="fakecc"), \
                 patch("reaper.native_compiler.subprocess.run", return_value=failed), \
                 contextlib.redirect_stdout(output), contextlib.redirect_stderr(errors):
                result = main(["--backend=auto", "--allow-fallback", str(source)])
            self.assertEqual(result, 1)
            self.assertEqual(output.getvalue(), "")
            self.assertIn("C compiler failed", errors.getvalue())
            self.assertNotIn("falling back to Python", errors.getvalue())

    def test_native_linker_options_are_forwarded(self) -> None:
        with tempfile.TemporaryDirectory(prefix="reaper-native-cli-link-") as folder:
            root = Path(folder)
            source = root / "program.rpr"
            output_path = root / ("program.exe" if os.name == "nt" else "program")
            source.write_text("emit 2 + 3\n", encoding="utf-8")
            with patch("reaper.native_compiler.build_executable", return_value=output_path) as build:
                output = io.StringIO()
                with contextlib.redirect_stdout(output):
                    result = main([
                        str(source), "--native", str(output_path),
                        "--include-dir", str(root), "--library-dir", str(root),
                        "--link-library", "sqlite3",
                    ])
            self.assertEqual(result, 0, output.getvalue())
            self.assertEqual(build.call_args.kwargs["include_dirs"], (str(root),))
            self.assertEqual(build.call_args.kwargs["library_dirs"], (str(root),))
            self.assertEqual(build.call_args.kwargs["link_libraries"], ("sqlite3",))

    def test_linker_options_require_native_build(self) -> None:
        with self.assertRaises(SystemExit) as error:
            main(["--link-library", "sqlite3"])
        self.assertEqual(error.exception.code, 2)

    def test_native_flag_builds_executable(self) -> None:
        try:
            find_c_compiler()
        except NativeToolchainError:
            self.skipTest("GCC-compatible C compiler is not installed")
        with tempfile.TemporaryDirectory(prefix="reaper-native-cli-") as folder:
            source = Path(folder) / "program.rpr"
            executable = Path(folder) / ("program.exe" if os.name == "nt" else "program")
            source.write_text("emit 2 + 3\n", encoding="utf-8")
            output = io.StringIO()
            with contextlib.redirect_stdout(output):
                result = main([str(source), "--native", str(executable)])
            self.assertEqual(result, 0, output.getvalue())
            run = subprocess.run([str(executable)], capture_output=True, text=True, check=False)
            self.assertEqual(run.returncode, 0, run.stderr)
            self.assertEqual(run.stdout, "5\n")


    def test_windows_target_requires_native_output(self) -> None:
        with self.assertRaises(SystemExit) as error:
            main(["--target", "windows-x64"])
        self.assertEqual(error.exception.code, 2)

    def test_build_subcommand_uses_windows_x64_target(self) -> None:
        with tempfile.TemporaryDirectory(prefix="reaper-build-command-") as folder:
            source = Path(folder) / "program.rpr"
            output = Path(folder) / "program.exe"
            source.write_text("emit 42\n", encoding="utf-8")
            with patch("reaper.native_compiler.build_executable", return_value=output) as build:
                result = main([
                    "build", str(source), "--target", "windows-x64",
                    "--output", str(output), "--cc", "x86_64-w64-mingw32-gcc",
                ])
            self.assertEqual(result, 0)
            self.assertEqual(Path(build.call_args.args[1]), output)
            self.assertEqual(build.call_args.kwargs["target"], "windows-x64")
            self.assertEqual(build.call_args.kwargs["compiler"], "x86_64-w64-mingw32-gcc")

    def test_build_subcommand_defaults_windows_output_to_exe(self) -> None:
        with tempfile.TemporaryDirectory(prefix="reaper-build-default-") as folder:
            source = Path(folder) / "program.rpr"
            expected = source.with_suffix(".exe")
            source.write_text("emit 42\n", encoding="utf-8")
            with patch("reaper.native_compiler.build_executable", return_value=expected) as build:
                result = main(["build", str(source), "--target", "windows-x64"])
            self.assertEqual(result, 0)
            self.assertEqual(Path(build.call_args.args[1]), expected)

if __name__ == "__main__":
    unittest.main()
