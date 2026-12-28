from __future__ import annotations

import tempfile
import unittest
from pathlib import Path

from reaper.neko_container import (
    NekoContainerError,
    extension_from_path,
    inspect_file,
    pack_files,
    resolve_extension,
    unpack_file,
    verify_file,
)


class NekoContainerTests(unittest.TestCase):
    def test_extension_contract_is_total_and_ordered(self):
        self.assertEqual(resolve_extension("JPEG", "mp3"), "jpmp")
        self.assertEqual(resolve_extension("x", "wav"), "x_wa")
        self.assertEqual(resolve_extension(None, ""), "____")
        self.assertEqual(extension_from_path("archive.tar.gz"), "gz")
        self.assertEqual(extension_from_path(".gitignore"), "gi")
        self.assertEqual(extension_from_path("README"), "__")
        self.assertEqual(extension_from_path("trailing."), "__")

    def test_pack_verify_inspect_and_unpack_preserve_both_payloads(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            image = root / "cover.JPEG"
            audio = root / "voice.mp3"
            original_a = b"\x00\xffNEKO\x00image\r\n"
            original_b = bytes(range(256)) * 4097
            image.write_bytes(original_a)
            audio.write_bytes(original_b)

            info = pack_files(image, audio, root / "hybrid.jpmp", chunk_size=65537)
            self.assertEqual(info.extension, "jpmp")
            self.assertEqual(info.payload_size, len(original_a) + len(original_b))
            self.assertEqual(info.compatibility_mode, "IMAGE_WITH_AUDIO")
            self.assertTrue(verify_file(info.path).container_sha256)
            report = inspect_file(info.path)
            self.assertEqual(report["format"], "NEKO")
            self.assertEqual(report["version"], "2.0")
            self.assertEqual([item["name"] for item in report["streams"]],
                             ["cover.JPEG", "voice.mp3"])

            extracted = unpack_file(info.path, root / "unpacked")
            self.assertEqual(Path(extracted["files"][0]).read_bytes(), original_a)
            self.assertEqual(Path(extracted["files"][1]).read_bytes(), original_b)
            self.assertTrue(Path(extracted["manifest"]).is_file())
            self.assertEqual(image.read_bytes(), original_a)
            self.assertEqual(audio.read_bytes(), original_b)

    def test_container_bytes_are_reproducible(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            first, second = root / "photo.jpg", root / "track.mp3"
            first.write_bytes(b"same image input")
            second.write_bytes(b"same audio input")
            left = pack_files(first, second, root / "left.jpmp")
            right = pack_files(first, second, root / "right.jpmp")
            self.assertEqual(Path(left.path).read_bytes(), Path(right.path).read_bytes())

    def test_unknown_and_identical_inputs_are_still_packable(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            raw = root / "blob.custom"
            raw.write_bytes(b"\x00\x01\xfe\xff")
            info = pack_files(raw, raw, root / "duplicate.cucu")
            self.assertEqual(info.extension, "cucu")
            self.assertEqual(info.streams[0].sha256, info.streams[1].sha256)
            self.assertEqual(info.payload_size, 8)

    def test_zero_length_stream_is_supported(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            empty = root / "empty"
            text = root / "note.txt"
            empty.write_bytes(b"")
            text.write_bytes(b"hello")
            info = pack_files(empty, text, root / "result.__tx")
            self.assertEqual(info.streams[0].size, 0)
            extracted = unpack_file(info.path, root / "out")
            self.assertEqual(Path(extracted["files"][0]).read_bytes(), b"")
            self.assertEqual(Path(extracted["files"][1]).read_bytes(), b"hello")

    def test_integrity_checks_reject_footer_corruption(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            first, second = root / "a.bin", root / "b.bin"
            first.write_bytes(b"one")
            second.write_bytes(b"two")
            packed = pack_files(first, second, root / "result.bibi")
            contents = bytearray(Path(packed.path).read_bytes())
            contents[-1] ^= 0x01
            damaged = root / "damaged.bibi"
            damaged.write_bytes(contents)
            with self.assertRaisesRegex(NekoContainerError, "footer"):
                verify_file(damaged)

    def test_overwrite_is_explicit_and_output_extension_is_enforced(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            first, second = root / "a.jpg", root / "b.wav"
            first.write_bytes(b"a")
            second.write_bytes(b"b")
            with self.assertRaisesRegex(NekoContainerError, "derived extension"):
                pack_files(first, second, root / "wrong.ext")
            packed = pack_files(first, second, root / "result")
            self.assertEqual(Path(packed.path).name, "result.jpwa")
            with self.assertRaisesRegex(NekoContainerError, "already exists"):
                pack_files(first, second, packed.path)
            updated = pack_files(first, second, packed.path, overwrite=True)
            self.assertEqual(updated.extension, "jpwa")


if __name__ == "__main__":
    unittest.main()
