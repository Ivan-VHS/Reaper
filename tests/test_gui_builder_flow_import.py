from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path

from reaper.gui_builder_flow_import import (
    FlowImportError,
    import_flow_file,
    load_theme_tokens,
    project_from_legacy_flow_source,
)
from reaper.gui_builder_project import resolve_project_layout, validate_project


class LegacyFlowUiImportTests(unittest.TestCase):
    def test_nested_controls_become_the_canonical_rgui_tree(self) -> None:
        source = r'''
import ui_schema
flow nested -> Window {
  title: "Nested screen"
  width: 800
  height: 600
  theme: "test"
  children: [
    Panel { id: "outer" x: 8 y: 8 w: 500 h: 400 children: [
      Grid { id: "tiles" x: 12 y: 12 w: 460 h: 320 cols: 2 children: [
        Button { id: "go" label: "Open Project" x: 0 y: 0 w: 180 h: 40 on_click: launch_app }
      ] }
    ] }
  ]
}
'''
        project = project_from_legacy_flow_source(source)
        self.assertEqual(project["schema"], "reaper.gui-builder.v1")
        self.assertEqual(validate_project(project), project)
        self.assertEqual(len(resolve_project_layout(project)), 4)
        grid = next(node for node in project["nodes"] if node["text"] == "tiles")
        self.assertEqual((grid["component"], grid["layout"], grid["grid_columns"]), ("panel", "grid", 2))
        self.assertIn("launch_app", project["metadata"]["description"])
        self.assertEqual(project["nodes"][-1]["on_click"], "")

    def test_theme_tokens_are_discovered_and_mapped(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "src").mkdir()
            theme_path = root / "theme.tokens.json"
            theme_path.write_text(json.dumps({
                "name": "DAK-RPR-QUIET-PRISM",
                "palette": {
                    "bg": "#0D0D0D",
                    "surface": "#FFFFFF",
                    "text_on_dark": "#FFFFFF",
                    "muted": "#777777",
                    "accent": "#FFD600",
                    "border": "#0D0D0D",
                    "text_on_light": "#0D0D0D",
                    "cobalt": "#0055FF",
                },
            }), encoding="utf-8")
            source_path = root / "src" / "builder.ui.rpr"
            source_path.write_text(
                'flow deck -> Window { title: "Deck" children: [Button { id: "play" label: "Play" }] }',
                encoding="utf-8",
            )
            self.assertEqual(load_theme_tokens(theme_path)["name"], "DAK-RPR-QUIET-PRISM")
            project = import_flow_file(source_path, write=False)
        self.assertEqual(project["theme"]["accent"], "#FFD600")
        self.assertIn("cobalt=#0055FF", project["metadata"]["description"])

    def test_import_writes_project_without_modifying_source(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            source = root / "test.rpr"
            original = b'flow screen -> Window { title: "Test" children: [Label { id: "name" text: "Reaper" }] }'
            source.write_bytes(original)
            output = root / "screen.rgui.json"
            project = import_flow_file(source, output_path=output)
            self.assertTrue(output.is_file())
            self.assertEqual(source.read_bytes(), original)
            data = json.loads(output.read_text(encoding="utf-8"))
            self.assertEqual(data, project)

    def test_escaped_strings_and_utf8_capacity(self) -> None:
        source = r'''flow screen -> Window {
            title: "Escape"
            children: [Label { id: "caption" text: "quote: \" and slash: \\" }]
        }'''
        project = project_from_legacy_flow_source(source)
        self.assertIn('quote: "', project["nodes"][1]["text"])
        too_long = "я" * 64
        source = f'flow screen -> Window {{ children: [Label {{ id: "caption" text: "{too_long}" }}] }}'
        with self.assertRaisesRegex(FlowImportError, "127-byte native UTF-8"):
            project_from_legacy_flow_source(source)

    def test_rejects_executable_syntax_unknown_fields_and_duplicates(self) -> None:
        invalid_sources = (
            'flow x -> Window { children: [Button { id: "b" label: danger() }] }',
            'import os\nflow x -> Window { children: [] }',
            'flow x -> Window { title: "a" title: "b" children: [] }',
            'flow x -> Window { children: [Button { id: "b" command: "launch" }] }',
            'flow x -> Window { children: [Widget { id: "w" }] }',
            'flow x -> Window { width: 1.5 children: [] }',
        )
        for source in invalid_sources:
            with self.subTest(source=source), self.assertRaises(FlowImportError):
                project_from_legacy_flow_source(source)

    def test_rejects_duplicate_ids_invalid_geometry_and_slider_ranges(self) -> None:
        duplicate = '''flow x -> Window { children: [
          Panel { id: "same" }, Button { id: "SAME" }
        ] }'''
        with self.assertRaisesRegex(FlowImportError, "duplicate legacy component id"):
            project_from_legacy_flow_source(duplicate)
        invalid_size = '''flow x -> Window { children: [Panel { id: "panel" w: -5 }] }'''
        with self.assertRaises(FlowImportError):
            project_from_legacy_flow_source(invalid_size)
        invalid_slider = '''flow x -> Window { children: [
          Slider { id: "gain" min: 10 max: 0 value: 5 }
        ] }'''
        with self.assertRaisesRegex(FlowImportError, "slider requires"):
            project_from_legacy_flow_source(invalid_slider)


if __name__ == "__main__":
    unittest.main()
