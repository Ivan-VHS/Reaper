from __future__ import annotations

import shutil
import tempfile
import unittest
from pathlib import Path

from reaper import Interpreter


class SystemGraphicsMinimumsTests(unittest.TestCase):
    def test_system_widgets_compose_into_a_native_host_packet(self) -> None:
        repository = Path(__file__).resolve().parents[1]
        framework_source = repository / "frameworks"
        fixture = repository / "tests" / "system_graphics_minimums_conformance.rpr"
        output: list[str] = []

        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            framework_target = root / "frameworks"
            framework_target.mkdir(parents=True)
            shutil.copyfile(
                framework_source / "graphics_minimums.rpr",
                framework_target / "graphics_minimums.rpr",
            )
            shutil.copyfile(
                framework_source / "system_graphics_minimums.rpr",
                framework_target / "system_graphics_minimums.rpr",
            )
            entry = root / "system_graphics_minimums_entry.rpr"
            source = (
                'import "frameworks/system_graphics_minimums.rpr" as sgm\n'
                'import "frameworks/graphics_minimums.rpr" as graphics\n\n'
                + fixture.read_text(encoding="utf-8")
            )
            entry.write_text(source, encoding="utf-8")
            Interpreter(output=output.append, max_steps=500_000).run(source, str(entry))

        self.assertEqual(output, ["REAPER_SYSTEM_GRAPHICS_MINIMUMS_V1_OK"])


if __name__ == "__main__":
    unittest.main()
