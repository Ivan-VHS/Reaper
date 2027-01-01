from __future__ import annotations

import tempfile
import unittest
from pathlib import Path

from reaper.neko import NekoError
from reaper.neko_runtime import NekoRuntime, crc32c, inspect_container, pack_files, unpack_container


class NekoContainerTests(unittest.TestCase):
    def test_crc32c_known_vector_and_incremental_updates(self):
        self.assertEqual(crc32c(b"123456789"), 0xE3069283)
        self.assertEqual(crc32c(b"56789", crc32c(b"1234")), 0xE3069283)

    def test_pack_inspect_unpack_round_trip_is_byte_exact(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            first_dir, second_dir = root / "a", root / "b"
            first_dir.mkdir()
            second_dir.mkdir()
            first = first_dir / "cover.JPEG"
            second = second_dir / "archive.tar.GZ"
            first_bytes = bytes(range(256)) * 7
            second_bytes = b"\x00\xffbinary\x00payload"
            first.write_bytes(first_bytes)
            second.write_bytes(second_bytes)

            packed = pack_files(first, second, output_dir=root, output_name="media")
            self.assertEqual(packed.extension_code, "jpgz")
            self.assertEqual([part.name for part in packed.parts], ["cover.JPEG", "archive.tar.GZ"])
            self.assertEqual(packed.total_bytes, len(first_bytes) + len(second_bytes))

            inspected = inspect_container(packed.path)
            self.assertEqual(inspected.extension_code, "jpgz")
            self.assertEqual(inspected.parts[0].sha256, packed.parts[0].sha256)
            self.assertEqual(inspected.parts[1].size, len(second_bytes))

            unpacked = unpack_container(packed.path, output_dir=root / "out")
            self.assertEqual(unpacked.parts[0].read_bytes(), first_bytes)
            self.assertEqual(unpacked.parts[1].read_bytes(), second_bytes)

    def test_same_basenames_are_disambiguated_without_data_loss(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            left, right = root / "left", root / "right"
            left.mkdir()
            right.mkdir()
            (left / "same.bin").write_bytes(b"left")
            (right / "same.bin").write_bytes(b"right")
            packed = pack_files(left / "same.bin", right / "same.bin", output_dir=root)
            unpacked = unpack_container(packed.path, output_dir=root / "out")
            self.assertNotEqual(unpacked.parts[0].name, unpacked.parts[1].name)
            self.assertEqual(
                {path.read_bytes() for path in unpacked.parts},
                {b"left", b"right"},
            )

    def test_corrupt_header_and_payload_are_rejected(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            first, second = root / "a.txt", root / "b.bin"
            first.write_bytes(b"alpha")
            second.write_bytes(b"bravo")
            packed = pack_files(first, second, output_dir=root, output_name="good")

            bad_header = root / "bad-header.copy"
            data = bytearray(packed.path.read_bytes())
            data[16] ^= 1
            bad_header.write_bytes(data)
            with self.assertRaisesRegex(NekoError, "CRC32C"):
                inspect_container(bad_header)

            bad_payload = root / "bad-payload.copy"
            data = bytearray(packed.path.read_bytes())
            data[-1] ^= 1
            bad_payload.write_bytes(data)
            with self.assertRaisesRegex(NekoError, "integrity"):
                inspect_container(bad_payload)

    def test_limits_collisions_and_same_file_are_rejected(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            first, second = root / "a.txt", root / "b.bin"
            first.write_bytes(b"alpha")
            second.write_bytes(b"bravo")
            with self.assertRaisesRegex(NekoError, "byte limit"):
                pack_files(first, second, output_dir=root, max_bytes=4)
            with self.assertRaisesRegex(NekoError, "different files"):
                pack_files(first, first, output_dir=root)
            pack_files(first, second, output_dir=root, output_name="result")
            with self.assertRaisesRegex(NekoError, "already exists"):
                pack_files(first, second, output_dir=root, output_name="result")

    def test_runtime_routes_only_registered_handlers_and_gates_execution(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            first, second = root / "notes.txt", root / "tool.bin"
            first.write_text("notes", encoding="utf-8")
            second.write_bytes(b"opaque")
            packed = pack_files(first, second, output_dir=root, output_name="runtime")
            calls = []
            runtime = NekoRuntime()
            runtime.register_handler(
                "bin", lambda path, part: calls.append(path.read_bytes()) or "host accepted",
                capability="execute",
            )

            blocked = runtime.open(packed.path, output_dir=root / "blocked")
            self.assertEqual(blocked.plan.mode, "document-and-payload-inspector")
            self.assertEqual(blocked.adapters[1].status, "blocked")
            self.assertEqual(calls, [])

            allowed = runtime.open(
                packed.path, output_dir=root / "allowed", allow_execution=True
            )
            self.assertEqual(allowed.adapters[1].status, "handled")
            self.assertEqual(calls, [b"opaque"])

    def test_unsafe_registered_extension_and_handler_are_rejected(self):
        runtime = NekoRuntime()
        with self.assertRaisesRegex(NekoError, "simple ASCII"):
            runtime.register_handler("../exe", lambda *_: None)
        with self.assertRaisesRegex(NekoError, "callable"):
            runtime.register_handler("txt", None)  # type: ignore[arg-type]


if __name__ == "__main__":
    unittest.main()
