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


class NativeSystemsToolchainTests(unittest.TestCase):
    def setUp(self) -> None:
        self.root = Path(__file__).resolve().parents[1]
        self.sources = self.root / "selfhost"
        self.example = self.root / "examples" / "native_systems" / "recursive_sum.rpr"

    def test_backend_returns_direct_system_v_assembly(self) -> None:
        source = self.example.read_text(encoding="utf-8")
        artifact = emit_native_assembly(source, "test:recursive-sum", compiler_sources=self.sources)
        self.assertEqual(artifact.target, "x86_64-sysv-elf")
        self.assertIn(".globl main", artifact.assembly)
        self.assertIn("call .Lreaper_fn_", artifact.assembly)
        self.assertIn("imulq", artifact.assembly)
        self.assertNotIn("#include", artifact.assembly)
        self.assertGreater(artifact.frame_size, 0)

    @unittest.skipUnless(
        platform.system() == "Linux" and platform.machine().lower() in {"x86_64", "amd64"},
        "native executable backend is qualified for Linux x86-64 System V ELF",
    )
    def test_native_executable_runs_without_c_source_emission(self) -> None:
        assembler = shutil.which("cc") or shutil.which("clang") or shutil.which("gcc")
        if assembler is None:
            self.skipTest("no host assembler/linker driver is installed")
        source = self.example.read_text(encoding="utf-8")
        artifact = emit_native_assembly(source, "test:recursive-sum", compiler_sources=self.sources)
        with tempfile.TemporaryDirectory(prefix="reaper-native-systems-test-") as folder:
            executable = build_native_executable(
                artifact,
                Path(folder) / "recursive_sum",
                assembler=assembler,
            )
            result = subprocess.run(
                [str(executable)], capture_output=True, text=True, check=False, timeout=10
            )
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout, "42\n120\n")

    def test_unsupported_text_output_fails_closed(self) -> None:
        with self.assertRaisesRegex(NativeSystemsError, "RPR-NATIVE-EMIT-TYPE"):
            emit_native_assembly(
                'emit "not a native scalar"\n',
                "test:unsupported-text",
                compiler_sources=self.sources,
            )

    def test_artifact_schema_is_not_silently_relabelled(self) -> None:
        source = self.example.read_text(encoding="utf-8")
        artifact = emit_native_assembly(source, "test:schema", compiler_sources=self.sources)
        self.assertEqual(artifact.target, "x86_64-sysv-elf")
        self.assertTrue(
            artifact.assembly.rstrip().endswith('.section .note.GNU-stack,"",@progbits')
        )


if __name__ == "__main__":
    unittest.main()
