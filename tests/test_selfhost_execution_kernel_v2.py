from __future__ import annotations

import platform
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

from reaper import Interpreter


class SelfHostedExecutionKernelV2Tests(unittest.TestCase):
    @unittest.skipUnless(platform.system() == "Linux", "backend emits x86-64 System V ELF assembly")
    def test_each_match_defer_and_recursive_functions_on_native_backend(self) -> None:
        compiler = shutil.which("cc")
        if compiler is None:
            self.skipTest("a host C/assembler toolchain is not installed")

        root = Path(__file__).resolve().parents[1]
        fixture = root / "selfhost" / "execution_kernel_native_smoke_v2.rpr"
        output: list[str] = []
        Interpreter(output=output.append).run(
            fixture.read_text(encoding="utf-8"),
            str(fixture),
        )
        self.assertEqual(len(output), 1, "native fixture must emit exactly one assembly artifact")
        assembly = output[0]
        self.assertIn(".globl main", assembly)
        self.assertIn(".Lreaper_fn_", assembly)
        self.assertIn("call .Lreaper_fn_", assembly)
        self.assertIn("imulq", assembly)
        self.assertIn(".Lreaper_bounds", assembly)
        self.assertIn("printf@PLT", assembly)

        with tempfile.TemporaryDirectory(prefix="reaper-native-v2-") as directory:
            assembly_path = Path(directory) / "generated.s"
            binary_path = Path(directory) / "generated"
            assembly_path.write_text(assembly, encoding="utf-8")
            compiled = subprocess.run(
                [compiler, str(assembly_path), "-o", str(binary_path)],
                check=False,
                capture_output=True,
                text=True,
            )
            self.assertEqual(compiled.returncode, 0, compiled.stderr)
            executed = subprocess.run(
                [str(binary_path)],
                check=False,
                capture_output=True,
                text=True,
            )
            self.assertEqual(executed.returncode, 0, executed.stderr)
            self.assertEqual(executed.stdout, "12\n120\n99\n2\n1\n7\n")


if __name__ == "__main__":
    unittest.main()
