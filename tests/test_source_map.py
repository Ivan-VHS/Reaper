from __future__ import annotations

import unittest

from reaper.source import SourceBuffer, SourceMap, SourceSpan


class SourceBufferTests(unittest.TestCase):
    def test_utf8_byte_offsets_resolve_to_lsp_utf16_positions(self) -> None:
        source = "a😀b\nnext"
        buffer = SourceBuffer.from_text(source, "fixture.rpr")
        start = SourceSpan(
            start=1, end=2, line=1, column=2, end_line=1, end_column=3,
            byte_start=1, byte_end=5, source_id="fixture.rpr",
        )
        self.assertEqual(buffer.line_index.lsp_position(start.start_offset), (0, 1))
        self.assertEqual(buffer.line_index.lsp_position(start.end_offset), (0, 3))

    def test_source_map_resolves_imported_buffers_by_identity(self) -> None:
        root = SourceBuffer.from_text("emit 1", "root.rpr")
        imported = SourceBuffer.from_text("export make value := 7", "lib.rpr")
        source_map = SourceMap.from_buffers([root])
        source_map.add(imported)
        span = SourceSpan(
            start=7, end=12, line=1, column=8, end_line=1, end_column=13,
            byte_start=7, byte_end=12, source_id="lib.rpr",
        )
        resolved_buffer, line, column = source_map.resolve(span)
        self.assertIs(resolved_buffer, imported)
        self.assertEqual((line, column), (1, 8))
        self.assertEqual(resolved_buffer.excerpt(span), "export make value := 7")

    def test_source_map_rejects_ambiguous_reused_identity(self) -> None:
        source_map = SourceMap.from_buffers([SourceBuffer.from_text("a", "same.rpr")])
        with self.assertRaisesRegex(ValueError, "different text"):
            source_map.add(SourceBuffer.from_text("b", "same.rpr"))


if __name__ == "__main__":
    unittest.main()
