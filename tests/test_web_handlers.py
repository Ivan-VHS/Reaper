from __future__ import annotations

import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

from tools.compile_web_handlers import (
    WebHandlerCompileError,
    compile_web_handlers,
    stable_handler_id,
)


SOURCE = """
craft press(node_id, event_kind, payload_kind, payload_length, payload_value) {
    yield node_id + event_kind + payload_value + payload_length
}
craft search(node_id, event_kind, payload_kind, payload_length, payload_value) {
    when payload_kind == 4 {
        yield payload_value + payload_length
    } otherwise {
        yield 0
    }
}
"""


class WebHandlerCompileTests(unittest.TestCase):
    def test_compiles_reaper_craft_functions_to_a_stable_dispatch_abi(self) -> None:
        source, metadata = compile_web_handlers(SOURCE, "handlers.rpr", ["press", "search"])
        self.assertIn("reaper_web_handler_abi_version", source)
        self.assertIn("reaper_web_handler_dispatch", source)
        self.assertIn("case " + str(stable_handler_id("press")) + "u:", source)
        self.assertIn("case " + str(stable_handler_id("search")) + "u:", source)
        self.assertEqual(metadata["abi"], "reaper.web.handler.scalar/1")
        self.assertEqual(metadata["handler_count"], 2)
        self.assertTrue(metadata["native_aot"])
        self.assertNotIn("fprintf(stderr", source)

    def test_generated_handler_module_is_valid_c17(self) -> None:
        source, _ = compile_web_handlers(SOURCE, "handlers.rpr", ["press", "search"])
        compiler = shutil.which("cc") or shutil.which("clang")
        if compiler is None:
            self.skipTest("C17 compiler is not installed")
        with tempfile.TemporaryDirectory(prefix="reaper-web-handlers-") as folder:
            source_path = Path(folder) / "handlers.c"
            object_path = Path(folder) / "handlers.o"
            source_path.write_text(source, encoding="utf-8")
            result = subprocess.run(
                [
                    compiler, "-std=c17", "-Wall", "-Wextra", "-Wpedantic",
                    "-Wconversion", "-Wshadow", "-I", str(Path(__file__).resolve().parents[1] / "include"),
                    "-c", str(source_path), "-o", str(object_path),
                ],
                capture_output=True,
                text=True,
                check=False,
            )
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertTrue(object_path.is_file())

    def test_rejects_unresolved_handler_symbols(self) -> None:
        with self.assertRaisesRegex(WebHandlerCompileError, "missing"):
            compile_web_handlers(SOURCE, "handlers.rpr", ["absent"])

    def test_rejects_wrong_handler_signature(self) -> None:
        source = "craft short(node_id, value) { yield node_id + value }"
        with self.assertRaisesRegex(WebHandlerCompileError, "exact scalar ABI"):
            compile_web_handlers(source, "wrong-signature.rpr", ["short"])

    def test_rejects_misnamed_scalar_abi_parameters(self) -> None:
        source = """
craft renamed(a, b, c, d, e) {
    yield a + b + c + d + e
}
"""
        with self.assertRaisesRegex(WebHandlerCompileError, "exact scalar ABI"):
            compile_web_handlers(source, "renamed.rpr", ["renamed"])

    def test_rejects_effectful_handler_body(self) -> None:
        source = """
craft unsafe(node_id, event_kind, payload_kind, payload_length, payload_value) {
    emit payload_value
    yield 0
}
"""
        with self.assertRaises(WebHandlerCompileError):
            compile_web_handlers(source, "effect.rpr", ["unsafe"])


if __name__ == "__main__":
    unittest.main()
