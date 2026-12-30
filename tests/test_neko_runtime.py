from __future__ import annotations

import hashlib
import json
import tempfile
import unittest
import sys
from pathlib import Path

from reaper.neko_runtime import (
    MAGIC, NekoRuntimeError, _HEADER, _launch_command,
    create_package, load_package, run_package, verify_package,
)
from reaper.parser import parse


class NekoRuntimePackageTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temporary = tempfile.TemporaryDirectory()
        self.root = Path(self.temporary.name)
        self.entry = self.root / "main.py"
        self.companion = self.root / "payload.dat"
        self.entry.write_bytes(b"print('neko-runtime-ok')\n")
        self.companion.write_bytes(b"\x00\xffdata")

    def tearDown(self) -> None:
        self.temporary.cleanup()

    def test_package_manifest_and_payload_are_verified(self) -> None:
        artifact = create_package(self.entry, self.companion, output_dir=self.root, output_name="demo")
        loaded, report = verify_package(artifact.output_path)
        self.assertEqual(artifact.extension_code, "pyda")
        self.assertEqual(loaded.manifest["entrypoint"], "first")
        self.assertEqual([part["id"] for part in loaded.components], ["first", "second"])
        self.assertTrue(all(part["verified"] for part in report["components"]))
        raw = artifact.output_path.read_bytes()
        magic, length = _HEADER.unpack(raw[:_HEADER.size])
        self.assertEqual(magic, MAGIC)
        manifest = json.loads(raw[_HEADER.size:_HEADER.size + length])
        self.assertEqual(hashlib.sha256(raw[_HEADER.size:_HEADER.size + length]).hexdigest(), artifact.manifest_sha256)
        self.assertEqual(raw[_HEADER.size + length:], self.entry.read_bytes() + self.companion.read_bytes())

    def test_entrypoint_can_select_second_component(self) -> None:
        artifact = create_package(self.entry, self.companion, output_dir=self.root, entrypoint="second")
        loaded = load_package(artifact.output_path)
        self.assertEqual(loaded.manifest["entrypoint"], "second")

    def test_payload_tampering_is_rejected(self) -> None:
        artifact = create_package(self.entry, self.companion, output_dir=self.root)
        raw = bytearray(artifact.output_path.read_bytes())
        raw[-1] ^= 0x01
        artifact.output_path.write_bytes(raw)
        with self.assertRaisesRegex(NekoRuntimeError, "SHA-256 mismatch"):
            verify_package(artifact.output_path)

    def test_malformed_envelope_and_legacy_join_are_rejected(self) -> None:
        legacy = self.root / "legacy.pyda"
        legacy.write_bytes(self.entry.read_bytes() + self.companion.read_bytes())
        with self.assertRaisesRegex(NekoRuntimeError, "legacy reaper-neko compose"):
            load_package(legacy)
        truncated = self.root / "truncated.pyda"
        truncated.write_bytes(MAGIC + b"\x00\x00")
        with self.assertRaisesRegex(NekoRuntimeError, "truncated NEKO runtime header"):
            load_package(truncated)

    def test_manifest_rejects_path_traversal(self) -> None:
        artifact = create_package(self.entry, self.companion, output_dir=self.root)
        raw = artifact.output_path.read_bytes()
        _magic, length = _HEADER.unpack(raw[:_HEADER.size])
        manifest = json.loads(raw[_HEADER.size:_HEADER.size + length])
        manifest["components"][0]["name"] = "../main.py"
        data = json.dumps(manifest, separators=(",", ":")).encode()
        rebuilt = _HEADER.pack(MAGIC, len(data)) + data + raw[_HEADER.size + length:]
        artifact.output_path.write_bytes(rebuilt)
        with self.assertRaisesRegex(NekoRuntimeError, "unsafe component filename"):
            load_package(artifact.output_path)

    def test_package_rejects_colliding_component_names_and_same_input(self) -> None:
        duplicate = self.root / "other"
        duplicate.mkdir()
        other = duplicate / self.entry.name
        other.write_bytes(b"second")
        with self.assertRaisesRegex(NekoRuntimeError, "filenames collide"):
            create_package(self.entry, other, output_dir=self.root)
        with self.assertRaisesRegex(NekoRuntimeError, "different files"):
            create_package(self.entry, self.entry, output_dir=self.root)

    def test_output_collision_requires_explicit_overwrite(self) -> None:
        first = create_package(self.entry, self.companion, output_dir=self.root, output_name="same")
        with self.assertRaisesRegex(NekoRuntimeError, "already exists"):
            create_package(self.entry, self.companion, output_dir=self.root, output_name="same")
        second = create_package(self.entry, self.companion, output_dir=self.root, output_name="same", overwrite=True)
        self.assertEqual(first.output_path, second.output_path)

    def test_runtime_selection_requires_an_explicit_unknown_runtime(self) -> None:
        entry = self.root / "unknown.zz"
        with self.assertRaisesRegex(NekoRuntimeError, "explicitly"):
            _launch_command(entry, runtime=None, runtime_args=(), program_args=(), max_steps=100)

    def test_python_component_runs_from_verified_package(self) -> None:
        artifact = create_package(self.entry, self.companion, output_dir=self.root)
        status = run_package(artifact.output_path, timeout_seconds=10, memory_mib=256)
        self.assertEqual(status, 0)

    def test_reaper_component_is_routed_to_the_verified_vm(self) -> None:
        entry = self.root / "main.rpr"
        command = _launch_command(
            entry, runtime=None, runtime_args=(), program_args=("alpha",),
            max_steps=321,
        )
        self.assertEqual(command[:4], [sys.executable, "-m", "reaper", str(entry)])
        self.assertIn("--engine", command)
        self.assertEqual(command[command.index("--engine") + 1], "vm")
        self.assertEqual(command[command.index("--steps") + 1], "321")
        self.assertEqual(
            json.loads(command[command.index("--program-args-json") + 1]),
            ["alpha"],
        )

    def test_reaper_language_facade_parses_as_native_source(self) -> None:
        facade = Path(__file__).resolve().parents[1] / "reaper" / "stdlib" / "neko_runtime.rpr"
        tree = parse(facade.read_text(encoding="utf-8"), str(facade))
        exports = [node for node in tree.children or [] if node.kind == "export"]
        self.assertEqual(len(exports), 3)
        self.assertTrue(all(node.children and node.children[0].kind == "function" for node in exports))


if __name__ == "__main__":
    unittest.main()
