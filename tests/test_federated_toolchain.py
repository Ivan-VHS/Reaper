from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path

from tools import federated_toolchain as toolchain


class FederatedToolchainTests(unittest.TestCase):
    def test_inside_rejects_path_escape(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            self.assertTrue(toolchain.inside(root / "build", root))
            self.assertFalse(toolchain.inside(root.parent / "outside", root))

    def test_manifest_requires_argv_array_not_shell_string(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / ".vhs").mkdir()
            manifest = {
                "schema": toolchain.MANIFEST_SCHEMA, "id": "reaper",
                "stages": [{"id": "unsafe", "argv": "cmake && rm -rf build"}],
            }
            (root / ".vhs" / "toolchain.json").write_text(json.dumps(manifest), encoding="utf-8")
            with self.assertRaises(toolchain.ToolchainError):
                toolchain.load_manifest("reaper", root)

    def test_manifest_rejects_unknown_dependency(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / ".vhs").mkdir()
            manifest = {
                "schema": toolchain.MANIFEST_SCHEMA, "id": "reaper",
                "stages": [{
                    "id": "build", "argv": ["cmake", "--build", "build"],
                    "depends_on": ["configure"],
                }],
            }
            (root / ".vhs" / "toolchain.json").write_text(json.dumps(manifest), encoding="utf-8")
            with self.assertRaises(toolchain.ToolchainError):
                toolchain.load_manifest("reaper", root)

    def test_argument_expansion_is_literal(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            result = toolchain.expand_argv(
                ["{python}", "-m", "module", "value;not-a-shell"], root, "python-test"
            )
            self.assertEqual(result[0], "python-test")
            self.assertEqual(result[-1], "value;not-a-shell")

    def test_cwd_cannot_escape_repository(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaises(toolchain.ToolchainError):
                toolchain.resolve_cwd({"cwd": "../outside"}, Path(directory))


if __name__ == "__main__":
    unittest.main()
