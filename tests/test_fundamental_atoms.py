from __future__ import annotations

import unittest

from reaper.fundamental_atoms import (
    FundamentalAtomError,
    atom,
    atoms,
    byte_swap,
    count_leading_zeros,
    count_trailing_zeros,
    decode_vlq,
    extract_bits,
    ieee754_fields,
    popcount,
    rotate_left,
    twos_complement,
    validate_utf8,
)


class FundamentalAtomsTests(unittest.TestCase):
    def test_registry_is_complete_and_ordered(self) -> None:
        entries = atoms()
        self.assertEqual(len(entries), 136)
        self.assertEqual(entries[0].ordinal, 1)
        self.assertEqual(atom("futex_word").ordinal, 136)
        self.assertEqual(len({entry.id for entry in entries}), 136)

    def test_checked_bitfield_and_rotate_operations(self) -> None:
        self.assertEqual(extract_bits(0x1234, 8, 8), 0x12)
        self.assertEqual(rotate_left(0x81, 1, width=8), 0x03)
        with self.assertRaises(FundamentalAtomError):
            extract_bits(0, 63, 2)
        with self.assertRaises(FundamentalAtomError):
            rotate_left(0, 1, width=0)

    def test_integer_and_ieee754_representations(self) -> None:
        self.assertEqual(popcount(0xF0F0), 8)
        self.assertEqual(count_leading_zeros(0), 64)
        self.assertEqual(count_trailing_zeros(0), 64)
        self.assertEqual(byte_swap(0x12345678, byte_count=4), 0x78563412)
        self.assertEqual(twos_complement(0xFF, width=8), -1)
        self.assertEqual(ieee754_fields(bytes.fromhex("7ff8000000000001")), (0, 2047, 2251799813685249))

    def test_utf8_and_vlq_boundaries(self) -> None:
        self.assertTrue(validate_utf8("🦆".encode("utf-8")))
        self.assertFalse(validate_utf8(b"\xc0\x80"))
        self.assertEqual(decode_vlq(b"\x81\x00"), (128, 2))
        with self.assertRaises(FundamentalAtomError):
            decode_vlq(b"\x81")
        with self.assertRaises(FundamentalAtomError):
            decode_vlq(b"\xff" * 10)

    def test_invalid_atom_and_byte_width_are_rejected(self) -> None:
        with self.assertRaises(FundamentalAtomError):
            atom("missing_atom")
        with self.assertRaises(FundamentalAtomError):
            byte_swap(0, byte_count=True)


if __name__ == "__main__":
    unittest.main()
