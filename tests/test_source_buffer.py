from __future__ import annotations

import unittest

from reaper.source import LineIndex, SourceBuffer, SourceSpan, SourceMap


class SourceBufferTests(unittest.TestCase):
    def test_utf8_byte_offsets_project_to_utf16_lsp_positions(self) -> None:
        text = 'make title := "😀"\nemit title'
        buffer = SourceBuffer.from_text(text, "memory:unicode.rpr")
        offset = len('make title := "😀"'.encode("utf-8"))
        self.assertEqual(buffer.line_index.lsp_position(offset), (0, 18))
        self.assertEqual(buffer.line_index.lsp_position(offset + 1), (1, 0))

    def test_source_span_exposes_canonical_byte_offset_aliases(self) -> None:
        span = SourceSpan(0, 1, 1, 1, 1, 2, 0, 4, "memory:utf8")
        self.assertEqual(span.start_offset, 0)
        self.assertEqual(span.end_offset, 4)

    def test_source_map_snapshot_replacement_is_explicit(self) -> None:
        first = SourceBuffer.from_text("emit 1", "memory:main.rpr")
        second = SourceBuffer.from_text("emit 2", "memory:main.rpr")
        source_map = SourceMap.from_buffers([first])
        with self.assertRaisesRegex(ValueError, "different text"):
            source_map.add(second)
        source_map.replace(second)
        self.assertEqual(len(source_map), 1)
        self.assertEqual(source_map.get("memory:main.rpr").text, "emit 2")

    def test_source_mode_is_preserved_in_new_spans(self) -> None:
        buffer = SourceBuffer.from_text("emit 1", "memory:flow.rpr", syntax_mode="flow")
        span = buffer.span(0, 4)
        self.assertEqual(span.syntax_mode, "flow")
        self.assertEqual(buffer.filename, "memory:flow.rpr")

    def test_unpaired_surrogates_do_not_break_byte_or_lsp_mapping(self) -> None:
        index = LineIndex(chr(0xD800) + "x")
        self.assertEqual(index.byte_length, 4)
        self.assertEqual(index.byte_position(3), (1, 2))
        self.assertEqual(index.lsp_position(3), (0, 1))

    def test_line_index_rejects_offsets_outside_utf8_buffer(self) -> None:
        index = LineIndex("😀")
        with self.assertRaises(ValueError):
            index.lsp_position(5)


if __name__ == "__main__":
    unittest.main()
