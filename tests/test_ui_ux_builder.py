from __future__ import annotations

import unittest
from pathlib import Path

from reaper import Interpreter
from reaper.ui_ux_builder import _default_document, _read_module_catalog, _rpr_literal, _wire_document


class UiUxBuilderTests(unittest.TestCase):
    def test_reaper_native_uiux_builder_contract(self) -> None:
        repository = Path(__file__).resolve().parents[1]
        program = repository / "applications" / "ui_ux_builder" / "checks.rpr"
        output: list[str] = []

        Interpreter(output=output.append, max_steps=500_000).run(
            program.read_text(encoding="utf-8"),
            str(program),
        )

        self.assertEqual(output, ["REAPER_UIUX_BUILDER_V1_OK"])

    def test_uiux_module_catalog_is_read_from_the_reaper_registry(self) -> None:
        modules = _read_module_catalog()
        self.assertEqual(len(modules), 50)
        self.assertEqual(modules[0][0], "ReaperCore")
        self.assertEqual(modules[-1][0], "ReaperStudio")

    def test_default_project_serializes_to_the_reaper_wire_schema(self) -> None:
        document = _default_document()
        wire = _wire_document(document)
        self.assertEqual(wire[0], "reaper.uiux.project.v1")
        self.assertEqual(wire[5], 1)
        self.assertEqual(wire[6][0][0], "root")
        self.assertIn("reaper.uiux.project.v1", _rpr_literal(wire))


if __name__ == "__main__":
    unittest.main()
