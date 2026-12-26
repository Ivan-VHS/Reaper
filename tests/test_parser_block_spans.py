from __future__ import annotations

import unittest

from reaper.parser import parse
from reaper.source_profile import span_for_node


class ParserBlockSpanTests(unittest.TestCase):
    def test_function_block_span_includes_both_braces(self) -> None:
        source = "craft double(value) { yield value * 2 }"
        tree = parse(source)
        function = tree.children[0]
        block = function.children[0]

        span = span_for_node(block)

        self.assertEqual(span.start, source.index("{"))
        self.assertEqual(span.end, source.rindex("}") + 1)
        self.assertEqual(source[span.start:span.end], "{ yield value * 2 }")


    def test_nested_control_flow_blocks_are_parsed(self) -> None:
        source = (
            "craft compute(value) {\n"
            " when value > 0 {\n"
            "  loop while value > 1 {\n"
            "   change value := value - 1\n"
            "  }\n"
            " } otherwise {\n"
            "  yield 0\n"
            " }\n"
            " yield value\n"
            "}\n"
        )

        tree = parse(source)

        self.assertEqual(tree.children[0].kind, "function")
        self.assertEqual(tree.children[0].children[0].kind, "block")

    def test_block_nesting_limit_is_enforced(self) -> None:
        from reaper.errors import ParseError
        from reaper.parser import MAX_BLOCK_DEPTH

        nesting = MAX_BLOCK_DEPTH + 1
        source = ("when true {\n" * nesting) + "emit 1" + ("\n}" * nesting)

        with self.assertRaisesRegex(ParseError, "block nesting limit"):
            parse(source)


if __name__ == "__main__":
    unittest.main()
