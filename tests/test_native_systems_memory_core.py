from __future__ import annotations

import platform
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

from reaper.native_systems import (
    NativeSystemsError,
    build_native_executable,
    emit_native_assembly,
)


EXPECTED_OUTPUT = """\
1
0
0
8192
4096
-1
1
0
1
0
0
1
0
32
-1
-1
18
837
2
2
-1
4096
-1
"""


class NativeSystemsMemoryCoreTests(unittest.TestCase):
    def setUp(self) -> None:
        self.root = Path(__file__).resolve().parents[1]
        self.example = self.root / "examples" / "native_systems" / "memory_core.rpr"
        self.sources = self.root / "selfhost"

    def test_reaper_compiles_memory_primitives_to_native_assembly(self) -> None:
        source = self.example.read_text(encoding="utf-8")
        artifact = emit_native_assembly(
            source,
            "test:systems-memory-core",
            compiler_sources=self.sources,
        )
        self.assertEqual(artifact.target, "x86_64-sysv-elf")
        self.assertIn(".globl main", artifact.assembly)
        self.assertIn("idivq", artifact.assembly)
        self.assertNotIn("#include", artifact.assembly)
        self.assertGreater(artifact.frame_size, 0)

    @unittest.skipUnless(
        platform.system() == "Linux"
        and platform.machine().lower() in {"x86_64", "amd64"},
        "native executable backend is qualified for Linux x86-64 System V ELF",
    )
    def test_compiled_memory_primitives_execute_with_boundary_results(self) -> None:
        assembler = shutil.which("cc") or shutil.which("clang") or shutil.which("gcc")
        if assembler is None:
            self.skipTest("no host assembler/linker driver is installed")

        source = self.example.read_text(encoding="utf-8")
        artifact = emit_native_assembly(
            source,
            "test:systems-memory-core",
            compiler_sources=self.sources,
        )
        with tempfile.TemporaryDirectory(prefix="reaper-systems-memory-") as folder:
            executable = build_native_executable(
                artifact,
                Path(folder) / "memory_core",
                assembler=assembler,
            )
            result = subprocess.run(
                [str(executable)],
                capture_output=True,
                text=True,
                check=False,
                timeout=10,
            )

        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout, EXPECTED_OUTPUT)

    def test_invalid_native_source_fails_closed(self) -> None:
        with self.assertRaises(NativeSystemsError):
            emit_native_assembly(
                "emit missing_system_symbol\n",
                "test:systems-memory-invalid",
                compiler_sources=self.sources,
            )


if __name__ == "__main__":
    unittest.main()
