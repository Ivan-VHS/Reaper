from __future__ import annotations

import json
import unittest
from pathlib import Path

from reaper.ide_support import highlight_spans
from reaper.syntax_spectrum import (
    DARK_SYNTAX_PALETTE,
    HIGH_CONTRAST_SYNTAX_PALETTE,
    LIGHT_SYNTAX_PALETTE,
    syntax_palette_for,
)
from reaper.ui_theme import syntax_palette_for as studio_syntax_palette_for

ROOT = Path(__file__).parents[1]


def role_map(source: str) -> dict[str, str]:
    return {
        source[span.start:span.end]: span.role or span.kind
        for span in highlight_spans(source, filename="sample.rpr")
    }


class ReaperSpectrumTests(unittest.TestCase):
    def test_repository_tokens_match_runtime_spectrum(self) -> None:
        path = ROOT / "design-system" / "mora" / "tokens.v1.json"
        tokens = json.loads(path.read_text(encoding="utf-8"))
        self.assertEqual(tokens["themes"]["dark"]["syntax"], DARK_SYNTAX_PALETTE)
        self.assertEqual(tokens["themes"]["light"]["syntax"], LIGHT_SYNTAX_PALETTE)
        self.assertEqual(
            tokens["themes"]["high_contrast"]["syntax"],
            HIGH_CONTRAST_SYNTAX_PALETTE,
        )

    def test_all_modes_publish_the_same_semantic_roles(self) -> None:
        expected = set(DARK_SYNTAX_PALETTE)
        self.assertEqual(set(LIGHT_SYNTAX_PALETTE), expected)
        self.assertEqual(set(HIGH_CONTRAST_SYNTAX_PALETTE), expected)
        self.assertEqual(set(syntax_palette_for("dark")), expected)
        self.assertEqual(
            studio_syntax_palette_for("light"),
            LIGHT_SYNTAX_PALETTE,
        )

    def test_palettes_are_returned_as_independent_copies(self) -> None:
        palette = syntax_palette_for("dark")
        palette["function"] = "#000000"
        self.assertNotEqual(
            syntax_palette_for("dark")["function"],
            "#000000",
        )
        self.assertNotEqual(
            syntax_palette_for("dark"),
            syntax_palette_for("light"),
        )

    def test_reaper_source_uses_semantic_roles(self) -> None:
        source = (
            "module ui::dashboard\n"
            "import graphics::renderer\n"
            "const MAX_WIDTH := 1920\n"
            "craft render(window: Window, title: String) {\n"
            '  when window.width > MAX_WIDTH {\n'
            '    renderer::draw("hello\\nworld")\n'
            "  }\n"
            "  yield true\n"
            "}\n"
        )
        roles = role_map(source)
        expected = {
            "module": "reserved",
            "import": "import",
            "const": "reserved",
            "MAX_WIDTH": "constant",
            "1920": "number",
            "craft": "declaration",
            "render": "function",
            "window": "parameter",
            "Window": "type",
            "String": "type",
            "when": "control",
            "width": "property",
            "::": "pipeline",
            "draw": "function",
            '"hello': "string",
            'world"': "string",
            "true": "constant",
        }
        for token, role in expected.items():
            self.assertEqual(roles.get(token), role, token)
        spans = highlight_spans(source, filename="sample.rpr")
        self.assertIn("escape", {span.role for span in spans})

    def test_binding_names_and_parameter_references_keep_their_roles(self) -> None:
        source = (
            'craft render(name: String) { make title := "preview"\n'
            " emit name }"
        )
        roles = role_map(source)
        self.assertEqual(roles["render"], "function")
        self.assertEqual(roles["name"], "parameter")
        self.assertEqual(roles["title"], "identifier")

    def test_native_studio_builtin_registry_matches_reaper_runtime(self) -> None:
        from reaper.shellfish_taxonomy import SHELLFISH_FUNCTION_NAMES
        from reaper.typecheck import BUILTIN_ARITY

        native_path = ROOT / "studio" / "native" / "win32_main.c"
        native_source = native_path.read_text(encoding="utf-8")
        table_start = native_source.index("static int syntax_is_builtin")
        table_end = native_source.index(
            "static int syntax_is_upper_constant",
            table_start,
        )
        native_table = native_source[table_start:table_end]

        for name in set(BUILTIN_ARITY) | set(SHELLFISH_FUNCTION_NAMES):
            self.assertIn(f'"{name}"', native_table, name)

        colors = (
            "RGB(199, 146, 234)",
            "RGB(255, 158, 100)",
            "RGB(130, 170, 255)",
            "RGB(86, 214, 201)",
        )
        for color in colors:
            self.assertIn(color, native_source)

    def test_reserved_words_are_not_misrepresented_as_executable(self) -> None:
        roles = role_map("fn future_feature() { return nothing }")
        self.assertEqual(roles["fn"], "reserved")
        self.assertEqual(roles["return"], "reserved")
        self.assertEqual(roles["nothing"], "constant")

    def test_unicode_offsets_are_ordered_and_non_overlapping(self) -> None:
        source = 'функция нарисовать(окно: Окно) { вывести "привет" }'
        spans = highlight_spans(source, filename="пример.rpr")
        self.assertEqual(
            list(spans),
            sorted(spans, key=lambda span: span.start),
        )
        for left, right in zip(spans, spans[1:]):
            self.assertLessEqual(left.end, right.start)
        for span in spans:
            self.assertTrue(source[span.start:span.end])


if __name__ == "__main__":
    unittest.main()
