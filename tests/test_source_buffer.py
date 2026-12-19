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

    def test_source_map_replaces_snapshot_by_source_identity(self) -> None:
        first = SourceBuffer.from_text("emit 1", "memory:main.rpr")
        second = SourceBuffer.from_text("emit 2", "memory:main.rpr")
        source_map = SourceMap.from_buffers([first])
        source_map.add(second)
        self.assertEqual(len(source_map), 1)
        self.assertEqual(source_map.get("memory:main.rpr").text, "emit 2")

    def test_line_index_rejects_offsets_outside_utf8_buffer(self) -> None:
        index = LineIndex("😀")
        with self.assertRaises(ValueError):
            index.lsp_position(5)


if __name__ == "__main__":
    unittest.main()
