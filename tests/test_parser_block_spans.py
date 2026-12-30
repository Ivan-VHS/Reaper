from __future__ import annotations

import unittest

from reaper.errors import ParseError
from reaper.parser import MAX_BLOCK_DEPTH, parse
from reaper.source_profile import span_for_node


class ParserBlockSpanTests(unittest.TestCase):
    def test_block_nesting_limit_reports_parse_error(self) -> None:
        depth = MAX_BLOCK_DEPTH + 1
        source = ("when true {\n" * depth) + "emit 1\n" + ("}\n" * depth)

        with self.assertRaises(ParseError):
            parse(source, "deep-blocks.rpr")

    def test_function_block_span_includes_both_braces(self) -> None:
        source = "craft double(value) { yield value * 2 }"
        tree = parse(source)
        function = tree.children[0]
        block = function.children[0]

        span = span_for_node(block)

        self.assertEqual(span.start, source.index("{"))
        self.assertEqual(span.end, source.rindex("}") + 1)
        self.assertEqual(source[span.start:span.end], "{ yield value * 2 }")

    def test_nested_control_flow_blocks_parse_with_complete_spans(self) -> None:
        source = "when true {\n when false {\n emit 1\n }\n}\n"
        tree = parse(source, "nested.rpr")
        pending = [tree]
        blocks = []
        while pending:
            node = pending.pop()
            if node.kind == "block":
                blocks.append(node)
            pending.extend(
                child for child in (node.children or [])
                if hasattr(child, "kind")
            )
        self.assertEqual(len(blocks), 2)
        for block in blocks:
            self.assertIsNotNone(block.span)
            self.assertEqual(block.span.source_id, "nested.rpr")
            self.assertGreater(block.span.end, block.span.start)


if __name__ == "__main__":
    unittest.main()
