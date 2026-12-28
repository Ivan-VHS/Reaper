from __future__ import annotations
import tempfile
import unittest
from pathlib import Path
from reaper.neko import (
    NekoError, compose_file_extension, compose_files, compose_extension_codes,
    extension_pair, extract_rpr_code, normalize_pair,
)

class NekoTests(unittest.TestCase):
    def test_pair_extraction_for_ordinary_and_multi_dot_extensions(self):
        self.assertEqual(extension_pair("image.PNG"), "pn")
        self.assertEqual(extension_pair("archive.tar.GZ"), "gz")
        self.assertEqual(extension_pair(r"C:\media\cover.JPEG"), "jp")
        self.assertEqual(compose_file_extension("cover.jpeg", "archive.tar.gz"), "jpgz")
        self.assertEqual(compose_file_extension("image.png", "notes.txt"), "pntx")
        self.assertEqual(compose_file_extension("same.bin", "other.bin"), "bibi")

    def test_short_empty_numeric_and_unicode_extensions_are_supported(self):
        short = extension_pair("notes.x")
        no_extension = extension_pair(".gitignore")
        numeric = extension_pair("archive.123")
        unicode = extension_pair("archive.абв")
        for code in (short, no_extension, numeric, unicode):
            self.assertRegex(code, r"^[a-z]{2}$")
        self.assertEqual(short[0], "x")
        self.assertEqual(extension_pair("notes.X"), short)
        self.assertNotEqual(no_extension, extension_pair("archive.123"))

    def test_role_code_compatibility_is_open_and_ordered(self):
        self.assertEqual(normalize_pair("QZ"), "qz")
        self.assertEqual(compose_extension_codes("NE", "qz", "tx"), "neqztx")
        self.assertEqual(compose_extension_codes("qz", "qz"), "qzqz")
        with self.assertRaisesRegex(NekoError, "exactly two"):
            normalize_pair("a3")
        with self.assertRaisesRegex(NekoError, "invalid role-code chain"):
            compose_extension_codes("abc", "ne")
        with self.assertRaisesRegex(NekoError, "exceeds 64"):
            compose_extension_codes("ne" * 32, "ka")

    def test_rpr_role_extraction_remains_compatible(self):
        self.assertEqual(extract_rpr_code("module.NEKA.RPR"), "neka")
        self.assertIsNone(extract_rpr_code("module.rpr"))
        self.assertIsNone(extract_rpr_code("module.abc.rpr"))
        self.assertIsNone(extract_rpr_code("module.ne.txt"))

    def test_binary_files_are_joined_in_order_without_modification(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            first, second = root / "first.bin", root / "second.txt"
            first_bytes, second_bytes = b"\x00\xffFIRST\r\n", b"\x80SECOND\x00"
            first.write_bytes(first_bytes)
            second.write_bytes(second_bytes)
            artifact = compose_files(first, second, output_name="merged")
            self.assertEqual(artifact.output_path.name, "merged.bitx")
            self.assertEqual(artifact.extension_code, "bitx")
            self.assertEqual(artifact.output_path.read_bytes(), first_bytes + second_bytes)
            self.assertEqual(artifact.source_bytes, len(first_bytes) + len(second_bytes))
            self.assertEqual(first.read_bytes(), first_bytes)
            self.assertEqual(second.read_bytes(), second_bytes)
            self.assertTrue(all(len(value) == 64 for value in artifact.source_hashes))

    def test_composition_rejects_collisions_same_input_and_invalid_limits(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            first, second = root / "a.ne", root / "b.ka"
            first.write_bytes(b"one")
            second.write_bytes(b"two")
            artifact = compose_files(first, second, output_name="result")
            with self.assertRaisesRegex(NekoError, "already exists"):
                compose_files(first, second, output_name="result")
            with self.assertRaisesRegex(NekoError, "different files"):
                compose_files(first, first)
            with self.assertRaisesRegex(NekoError, "positive integer"):
                compose_files(first, second, chunk_size=0)
            with self.assertRaisesRegex(NekoError, "byte limit"):
                compose_files(first, second, output_name="limited", max_bytes=2)
            self.assertEqual(artifact.output_path.read_bytes(), b"onetwo")

    def test_overwrite_is_explicit_and_does_not_target_inputs(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            first, second = root / "left.png", root / "right.txt"
            first.write_bytes(b"left")
            second.write_bytes(b"right")
            destination = compose_files(first, second, output_name="result").output_path
            first.write_bytes(b"new-left")
            updated = compose_files(first, second, output_name="result", overwrite=True)
            self.assertEqual(updated.output_path, destination)
            self.assertEqual(destination.read_bytes(), b"new-leftright")

if __name__ == "__main__":
    unittest.main()
