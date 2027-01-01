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


if __name__ == "__main__":
    unittest.main()
