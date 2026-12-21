from __future__ import annotations

import unittest

from reaper.formatter import format_document


class FormatterTests(unittest.TestCase):
    def test_normalizes_indentation_and_trailing_whitespace(self):
        source = "craft greet(name) {\n emit name   \n}\n"
        self.assertEqual(format_document(source), "craft greet(name) {\n    emit name\n}\n")

    def test_ignores_braces_inside_strings(self):
        source = 'craft show() {\n emit "{"\n}\n'
        self.assertEqual(format_document(source), 'craft show() {\n    emit "{"\n}\n')

    def test_preserves_one_blank_line_in_default_profile(self):
        source = "craft run() {\n\n emit 1\n}"
        self.assertEqual(format_document(source), "craft run() {\n\n    emit 1\n}\n")

    def test_profiles_control_visual_density(self):
        source = "craft run() {\n emit 1\n\n\n emit 2\n}"
        self.assertEqual(
            format_document(source, style="minimal"),
            "craft run() {\n  emit 1\n\n  emit 2\n}\n",
        )
        self.assertEqual(
            format_document(source, style="compact"),
            "craft run() {\n  emit 1\n  emit 2\n}\n",
        )
        self.assertEqual(
            format_document(source, style="expressive"),
            "craft run() {\n    emit 1\n\n\n    emit 2\n}\n",
        )

    def test_explicit_indent_width_overrides_profile(self):
        self.assertEqual(
            format_document("craft run() {\n emit 1\n}", style="minimal", indent_width=4),
            "craft run() {\n    emit 1\n}\n",
        )

    def test_rejects_unknown_style_width_and_oversized_documents(self):
        with self.assertRaises(ValueError):
            format_document("emit 1", style="not-a-style")
        with self.assertRaises(ValueError):
            format_document("emit 1", indent_width=0)
        with self.assertRaises(ValueError):
            format_document("x" * (2 * 1024 * 1024 + 1))


if __name__ == "__main__":
    unittest.main()
