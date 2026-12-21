from __future__ import annotations

import tempfile
import unittest
from pathlib import Path

from reaper.gui_builder_project import load_project, resolve_project_layout, validate_project
from reaper.gui_builder_rpr import (
    GuiBuilderRprError,
    load_rpr_project,
    parse_rpr_declarations,
    project_from_rpr_source,
)

EXAMPLE = (
    Path(__file__).resolve().parents[1]
    / "examples" / "gui-builder" / "ivan_vhs_shells.rpr"
)


class GuiBuilderRprImportTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.source = EXAMPLE.read_text(encoding="utf-8")

    def test_source_catalog_contains_all_ten_products(self) -> None:
        declarations = parse_rpr_declarations(self.source, str(EXAMPLE))
        catalog = declarations["repository_catalog"]
        self.assertEqual(len(catalog), 10)
        self.assertEqual(
            [entry[0] for entry in catalog],
            ["Pytyliki", "Reaper", "OPlague", "VentuSample", "DAK",
             "Kaskad", "Ynifed", "MEMENTO", "SAM", "Kungen"],
        )

    def test_collage_and_inspector_import_as_valid_rgui_projects(self) -> None:
        collage = load_rpr_project(EXAMPLE, "collage")
        inspector = load_rpr_project(EXAMPLE, "inspector")
        for project in (collage, inspector):
            self.assertEqual(validate_project(project), project)
            self.assertEqual(len(resolve_project_layout(project)), len(project["nodes"]))
            self.assertEqual(project["schema"], "reaper.gui-builder.v1")
            self.assertEqual(project["theme"]["accent"], "#FFD600")
        self.assertEqual(len(collage["nodes"]), 74)
        self.assertEqual(len(inspector["nodes"]), 30)

    def test_rgui_project_round_trip_uses_canonical_persistence(self) -> None:
        project = project_from_rpr_source(self.source, "collage", str(EXAMPLE))
        with tempfile.TemporaryDirectory() as directory:
            destination = Path(directory) / "collage.rgui.json"
            from reaper.gui_builder_project import save_project
            save_project(project, destination)
            loaded = load_project(destination)
        self.assertEqual(loaded, project)

    def test_calls_and_unresolved_names_are_not_evaluated(self) -> None:
        with self.assertRaisesRegex(GuiBuilderRprError, "not allowed"):
            parse_rpr_declarations("make payload := [danger()]")
        with self.assertRaisesRegex(GuiBuilderRprError, "not allowed"):
            parse_rpr_declarations("make payload := external_value")

    def test_mutable_and_executable_declarations_are_rejected(self) -> None:
        with self.assertRaisesRegex(GuiBuilderRprError, "immutable make"):
            parse_rpr_declarations("vary payload := [1, 2]")
        with self.assertRaisesRegex(GuiBuilderRprError, "top-level make"):
            parse_rpr_declarations("craft do_work() { yield 1 }")

    def test_duplicate_names_and_unknown_payloads_are_rejected(self) -> None:
        with self.assertRaisesRegex(GuiBuilderRprError, "duplicate declaration"):
            parse_rpr_declarations("make payload := [1]\nmake payload := [2]")
        with self.assertRaisesRegex(GuiBuilderRprError, "seven-item list"):
            project_from_rpr_source("make collage := [1, 2]", "collage")
        with self.assertRaisesRegex(GuiBuilderRprError, "was not found"):
            project_from_rpr_source(self.source, "missing")

    def test_import_limits_bound_source_and_literal_complexity(self) -> None:
        with self.assertRaisesRegex(GuiBuilderRprError, "1 MB"):
            parse_rpr_declarations(" " * (1_000_001))


if __name__ == "__main__":
    unittest.main()
