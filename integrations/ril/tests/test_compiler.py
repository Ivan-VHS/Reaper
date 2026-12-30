from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
EXAMPLES = ROOT / "examples"
sys.path.insert(0, str(ROOT / "integration" / "reaper"))
from ril_toolchain import RILToolchain


class RILCompilerTests(unittest.TestCase):
    def run_cli(self, *args):
        return subprocess.run(
            [sys.executable, "-m", "rilc", *map(str, args)],
            cwd=ROOT,
            capture_output=True,
            text=True,
        )

    def test_examples_typecheck(self):
        for source in EXAMPLES.glob("*.ril"):
            with self.subTest(source=source.name):
                result = self.run_cli("check", source)
                self.assertEqual(result.returncode, 0, result.stderr)

    def test_native_build_and_execution(self):
        with tempfile.TemporaryDirectory() as tmp:
            output = Path(tmp) / "ril-smoke"
            result = self.run_cli("build", EXAMPLES / "add.ril", "--emit", "exe", "-o", output)
            self.assertEqual(result.returncode, 0, result.stderr)
            execution = subprocess.run([str(output)], check=False)
            self.assertEqual(execution.returncode, 0)

    def test_memory_program(self):
        with tempfile.TemporaryDirectory() as tmp:
            output = Path(tmp) / "ril-memory"
            result = self.run_cli("build", EXAMPLES / "memory.ril", "--emit", "exe", "-o", output)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(subprocess.run([str(output)], check=False).returncode, 0)


    def test_external_c_abi_call(self):
        with tempfile.TemporaryDirectory() as tmp:
            output = Path(tmp) / "ril-abi"
            result = self.run_cli("build", EXAMPLES / "abi.ril", "--emit", "exe", "-o", output)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(subprocess.run([str(output)], check=False).returncode, 0)

    def test_casts(self):
        with tempfile.TemporaryDirectory() as tmp:
            output = Path(tmp) / "ril-casts"
            result = self.run_cli("build", EXAMPLES / "casts.ril", "--emit", "exe", "-o", output)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(subprocess.run([str(output)], check=False).returncode, 0)


    def test_python_host_adapter(self):
        toolchain = RILToolchain()
        checked = toolchain.check(EXAMPLES / "add.ril")
        self.assertTrue(checked.ok, checked.stderr)
        with tempfile.TemporaryDirectory() as tmp:
            output = Path(tmp) / "adapter.o"
            built = toolchain.build(EXAMPLES / "add.ril", output, emit="obj")
            self.assertTrue(built.ok, built.stderr)
            self.assertTrue(output.is_file())


    def test_constant_out_of_range_is_rejected(self):
        bad = """module overflow
fn main() -> i32 {
entry:
    %too_big = const i8 300
    %zero = const i32 0
    ret %zero
}
"""
        with tempfile.TemporaryDirectory() as tmp:
            source = Path(tmp) / "overflow.ril"
            source.write_text(bad, encoding="utf-8")
            result = self.run_cli("check", source)
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("does not fit in i8", result.stderr)

    def test_bad_type_is_rejected(self):
        bad = """module bad
fn main() -> i32 {
entry:
    %a = const i64 1
    %b = const i32 2
    %c = add %a, %b
    ret %b
}
"""
        with tempfile.TemporaryDirectory() as tmp:
            source = Path(tmp) / "bad.ril"
            source.write_text(bad, encoding="utf-8")
            result = self.run_cli("check", source)
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("same integer type", result.stderr)


if __name__ == "__main__":
    unittest.main()
