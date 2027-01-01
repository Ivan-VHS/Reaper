"""Execute a static ELF64 image emitted by Reaper source-level AOT."""
from __future__ import annotations

import platform
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIXTURE = ROOT / "selfhost" / "native_expression_aot_fixture.rpr"


@unittest.skipUnless(
    sys.platform.startswith("linux") and platform.machine().lower() in {"x86_64", "amd64"},
    "the generated image targets Linux x86-64",
)
class NativeExpressionAotExecutionTests(unittest.TestCase):
    def test_reaper_emitted_static_elf_executes_without_a_linker(self) -> None:
        completed = subprocess.run(
            [sys.executable, "-m", "reaper", str(FIXTURE)],
            cwd=ROOT,
            check=False,
            capture_output=True,
            text=True,
            timeout=60,
        )
        self.assertEqual(
            completed.returncode,
            0,
            msg=f"Reaper fixture failed:\n{completed.stdout}\n{completed.stderr}",
        )
        self.assertIn("REAPER_NATIVE_ELF64_FIXTURE_OK", completed.stdout)

        encoded_lines = [
            line.split("=", 1)[1]
            for line in completed.stdout.splitlines()
            if line.startswith("REAPER_NATIVE_ELF64_BYTES=")
        ]
        self.assertEqual(len(encoded_lines), 1, completed.stdout)
        try:
            image = bytes(int(part) for part in encoded_lines[0].split(","))
        except (TypeError, ValueError) as error:
            self.fail(f"Reaper emitted malformed ELF bytes: {error}")

        self.assertGreater(len(image), 4096)
        self.assertEqual(image[:4], bytes((127, 69, 76, 70)))
        self.assertEqual(image[4:7], bytes((2, 1, 1)))
        self.assertEqual(int.from_bytes(image[16:18], "little"), 2)  # ET_EXEC
        self.assertEqual(int.from_bytes(image[18:20], "little"), 62)  # EM_X86_64
        self.assertEqual(int.from_bytes(image[56:58], "little"), 1)  # one PT_LOAD

        with tempfile.TemporaryDirectory(prefix="reaper-native-aot-") as directory:
            executable = Path(directory) / "reaper-answer"
            executable.write_bytes(image)
            executable.chmod(0o755)
            run = subprocess.run(
                [str(executable)],
                cwd=directory,
                check=False,
                capture_output=True,
                timeout=10,
            )
        self.assertEqual(run.returncode, 42, msg=run.stderr.decode("utf-8", "replace"))
        self.assertEqual(run.stdout, b"")


if __name__ == "__main__":
    unittest.main()
