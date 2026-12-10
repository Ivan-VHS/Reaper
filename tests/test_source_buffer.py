from __future__ import annotations

import unittest

from reaper.source import SourceBuffer


class SourceBufferTests(unittest.TestCase):
    def test_codepoint_offsets_map_to_lsp_utf16_positions(self):
        source = "a😀\r\nβ"
        buffer = SourceBuffer.from_text(source, "unicode.rpr")
        self.assertEqual(buffer.line_index.line_starts, (0, 4))
        self.assertEqual(buffer.line_index.lsp_position(2), (0, 3))
        self.assertEqual(buffer.line_index.lsp_position(3), (0, 3))
        self.assertEqual(buffer.line_index.lsp_position(4), (1, 0))
        self.assertEqual(buffer.line_index.lsp_position(len(source)), (1, 1))

    def test_span_keeps_codepoint_and_utf8_byte_coordinates(self):
        buffer = SourceBuffer.from_text("a😀\nβ", "unicode.rpr")
        span = buffer.span(1, 2)
        self.assertEqual((span.start, span.end), (1, 2))
        self.assertEqual((span.line, span.column, span.end_line, span.end_column),
                         (1, 2, 1, 3))
        self.assertEqual((span.byte_start, span.byte_end), (1, 5))
        self.assertEqual(span.source_id, "unicode.rpr")

    def test_invalid_ranges_are_rejected_and_surrogates_remain_editable(self):
        buffer = SourceBuffer.from_text("\ud800", "broken.rpr")
        self.assertEqual(buffer.text, "\ud800")
        with self.assertRaises(ValueError):
            buffer.span(2, 1)
        with self.assertRaises(ValueError):
            buffer.line_index.lsp_position(2)


if __name__ == "__main__":
    unittest.main()
