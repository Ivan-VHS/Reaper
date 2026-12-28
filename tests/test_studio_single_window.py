"""Regression contract: every Reaper IDE/Studio GUI surface shares one Tk root."""
from __future__ import annotations

from pathlib import Path
import re
import unittest


ROOT = Path(__file__).resolve().parents[1]
EMBEDDED_GUI_MODULES = (
    "reaper/desktop.py",
    "reaper/studio_native.py",
    "reaper/rpr_editor.py",
    "reaper/ui_ux_builder.py",
    "reaper/gui_builder_studio.py",
    "reaper/studio_ui_builder.py",
    "reaper/codex66_ui.py",
    "reaper/ui_builder.py",
    "reaper/uiux_cli.py",
    "reaper/studio_portfolio.py",
    "reaper/input_modes_ui.py",
    "reaper/retro_studio.py",
    "reaper/ui_motion.py",
    "reaper/polyglot_studio.py",
    "reaper/imageforge/studio.py",
)
TOPLEVEL_CONSTRUCTOR = re.compile(r"\b(?:tk\.)?Toplevel\s*\(")
SECOND_ROOT_CONSTRUCTOR = re.compile(r"\b(?:tk\.)?Tk\s*\(")


class ReaperSingleWindowContractTests(unittest.TestCase):
    def _source(self, relative_path: str) -> str:
        path = ROOT / relative_path
        self.assertTrue(path.is_file(), f"missing integrated GUI module: {relative_path}")
        return path.read_text(encoding="utf-8")

    def test_integrated_tools_do_not_create_secondary_windows(self) -> None:
        violations: list[str] = []
        for relative_path in EMBEDDED_GUI_MODULES:
            source = self._source(relative_path)
            if TOPLEVEL_CONSTRUCTOR.search(source):
                violations.append(f"{relative_path}: tk.Toplevel")
            if SECOND_ROOT_CONSTRUCTOR.search(source):
                violations.append(f"{relative_path}: tk.Tk()")
        self.assertEqual(violations, [], "Integrated tools must be frames/pages under ReaperStudio.")

    def test_reaper_studio_is_the_only_root_owner(self) -> None:
        root_owner = re.compile(r"^class ([A-Za-z_]\\w*)\\((?:tk\\.)?Tk\\):", re.MULTILINE)
        owners = []
        for relative_path in EMBEDDED_GUI_MODULES:
            owners.extend(
                (relative_path, name)
                for name in root_owner.findall(self._source(relative_path))
            )
        self.assertEqual(owners, [("reaper/desktop.py", "ReaperStudio")])
        desktop = self._source("reaper/desktop.py")
        self.assertIn("self.main_views = ttk.Notebook(self)", desktop)
        self.assertIn('("workspace", "Workspace")', desktop)
        self.assertIn('("design", "Design")', desktop)
        self.assertIn('("tools", "Tools")', desktop)

    def test_native_workbench_requires_an_embedded_parent(self) -> None:
        native = self._source("reaper/studio_native.py")
        self.assertIn("def __init__(self, app: Any, parent: Any) -> None:", native)
        self.assertNotIn("tk.Toplevel(app)", native)

    def test_repository_and_generation_studios_delegate_to_reaper_host(self) -> None:
        polyglot = self._source("reaper/polyglot_studio.py")
        imageforge = self._source("reaper/imageforge/studio.py")
        self.assertIn("parent=parent, host=host", polyglot)
        self.assertIn("root.show_polyglot_studio(workspace)", polyglot)
        self.assertIn("class ImageForgeStudio(ttk.Frame):", imageforge)
        self.assertIn("root.show_imageforge_studio(", imageforge)


if __name__ == "__main__":
    unittest.main()
