from __future__ import annotations

import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


class SelfHostedControlFlowC17Tests(unittest.TestCase):
    def test_reaper_compiler_emits_compiles_and_executes_cfg_program(self) -> None:
        smoke = ROOT / "selfhost" / "compiler_c17_smoke.rpr"
        interpreted = subprocess.run(
            [sys.executable, "-m", "reaper", str(smoke.relative_to(ROOT))],
            cwd=ROOT,
            text=True,
            capture_output=True,
            check=False,
        )
        self.assertEqual(
            interpreted.returncode,
            0,
            msg=f"Reaper-authored compiler failed:\n{interpreted.stdout}\n{interpreted.stderr}",
        )
        generated_c = interpreted.stdout
        self.assertIn("#include <stdint.h>", generated_c)
        self.assertIn('#include "reaper/compiler_runtime.h"', generated_c)
        self.assertIn("goto L", generated_c)
        self.assertIn("rpr_add_i64", generated_c)

        c_compiler = shutil.which("cc") or shutil.which("gcc") or shutil.which("clang")
        self.assertIsNotNone(c_compiler, "a host C17 compiler is required for this conformance test")

        with tempfile.TemporaryDirectory(prefix="reaper-c17-") as directory:
            executable = Path(directory) / ("reaper-cfg-smoke.exe" if os.name == "nt" else "reaper-cfg-smoke")
            compiled = subprocess.run(
                [
                    c_compiler,
                    "-std=c17",
                    "-Wall",
                    "-Wextra",
                    "-Werror",
                    "-pedantic",
                    "-I",
                    str(ROOT / "include"),
                    "-x",
                    "c",
                    "-",
                    str(ROOT / "src" / "compiler_runtime.c"),
                    "-o",
                    str(executable),
                ],
                input=generated_c,
                text=True,
                capture_output=True,
                check=False,
            )
            self.assertEqual(
                compiled.returncode,
                0,
                msg=f"Generated C17 failed to compile:\n{compiled.stdout}\n{compiled.stderr}\n{generated_c}",
            )
            executed = subprocess.run(
                [str(executable)],
                text=True,
                capture_output=True,
                check=False,
            )
            self.assertEqual(executed.returncode, 0, msg=executed.stderr)
            self.assertEqual(executed.stdout, "5\n")


    def test_reaper_compiler_emits_and_executes_functions_and_arrays(self) -> None:
        smoke = ROOT / "selfhost" / "compiler_functions_c17_smoke.rpr"
        interpreted = subprocess.run(
            [sys.executable, "-m", "reaper", str(smoke.relative_to(ROOT))],
            cwd=ROOT,
            text=True,
            capture_output=True,
            check=False,
        )
        self.assertEqual(
            interpreted.returncode,
            0,
            msg=f"Reaper-authored function compiler failed:\n{interpreted.stdout}\n{interpreted.stderr}",
        )
        generated_c = interpreted.stdout
        self.assertIn("rpr_fn_0", generated_c)
        self.assertIn("rpr_array_i64", generated_c)
        self.assertIn("rpr_fn_0(v", generated_c)

        c_compiler = shutil.which("cc") or shutil.which("gcc") or shutil.which("clang")
        self.assertIsNotNone(c_compiler, "a host C17 compiler is required for this conformance test")

        with tempfile.TemporaryDirectory(prefix="reaper-c17-functions-") as directory:
            executable = Path(directory) / ("reaper-cfg-functions.exe" if os.name == "nt" else "reaper-cfg-functions")
            compiled = subprocess.run(
                [
                    c_compiler,
                    "-std=c17",
                    "-Wall",
                    "-Wextra",
                    "-Werror",
                    "-pedantic",
                    "-I",
                    str(ROOT / "include"),
                    "-x",
                    "c",
                    "-",
                    str(ROOT / "src" / "compiler_runtime.c"),
                    "-o",
                    str(executable),
                ],
                input=generated_c,
                text=True,
                capture_output=True,
                check=False,
            )
            self.assertEqual(
                compiled.returncode,
                0,
                msg=f"Generated function C17 failed to compile:\n{compiled.stdout}\n{compiled.stderr}\n{generated_c}",
            )
            executed = subprocess.run(
                [str(executable)],
                text=True,
                capture_output=True,
                check=False,
            )
            self.assertEqual(executed.returncode, 0, msg=executed.stderr)
            self.assertEqual(executed.stdout, "42\n42\n")

    def test_reaper_compiler_emits_and_executes_native_text(self) -> None:
        smoke = ROOT / "selfhost" / "compiler_c17_text_smoke.rpr"
        interpreted = subprocess.run(
            [sys.executable, "-m", "reaper", str(smoke.relative_to(ROOT))],
            cwd=ROOT,
            text=True,
            capture_output=True,
            check=False,
        )
        self.assertEqual(
            interpreted.returncode,
            0,
            msg=f"Reaper-authored text compiler failed:\n{interpreted.stdout}\n{interpreted.stderr}",
        )
        generated_c = interpreted.stdout
        self.assertIn("const char *", generated_c)
        self.assertIn("fputs(", generated_c)
        self.assertIn("putchar('\\n')", generated_c)

        c_compiler = shutil.which("cc") or shutil.which("gcc") or shutil.which("clang")
        self.assertIsNotNone(c_compiler, "a host C17 compiler is required for this conformance test")

        with tempfile.TemporaryDirectory(prefix="reaper-c17-text-") as directory:
            executable = Path(directory) / ("reaper-cfg-text-smoke.exe" if os.name == "nt" else "reaper-cfg-text-smoke")
            compiled = subprocess.run(
                [
                    c_compiler,
                    "-std=c17",
                    "-Wall",
                    "-Wextra",
                    "-Werror",
                    "-x",
                    "c",
                    "-",
                    "-o",
                    str(executable),
                ],
                input=generated_c,
                text=True,
                capture_output=True,
                check=False,
            )
            self.assertEqual(
                compiled.returncode,
                0,
                msg=f"Generated C17 text program failed to compile:\n{compiled.stdout}\n{compiled.stderr}\n{generated_c}",
            )
            executed = subprocess.run(
                [str(executable)],
                text=True,
                capture_output=True,
                check=False,
            )
            self.assertEqual(executed.returncode, 0, msg=executed.stderr)
            self.assertEqual(
                executed.stdout,
                'Hi, Reaper!\nquote: "safe"\npath: C:\\tools\ntwo\nlines\n',
            )


if __name__ == "__main__":
    unittest.main()
