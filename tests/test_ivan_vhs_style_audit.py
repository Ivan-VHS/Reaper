from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path

from tools.ivan_vhs_style_audit import audit_repository, relative_contrast


class IvanVhsStyleAuditTests(unittest.TestCase):
    def make_repo(self, root: Path) -> None:
        (root / "README.md").write_text("# Fixture\n", encoding="utf-8")
        profile = {
            "schema": "ivhs.ui-implementation-profile.v1",
            "version": "1.0.0",
            "repository": "Ivan-VHS/Fixture",
            "product": "Fixture",
            "status": "existing-native-ui",
            "primary_surface": "src/main.cpp",
            "renderer": {"framework": "Qt", "language": "C++20", "platform": "Desktop", "maturity": "implemented"},
            "supporting_stack": ["CMake"],
            "shared_contracts": ["Ivan-VHS/Reaper:docs/IVAN_VHS_STYLE_SYSTEM_V1.md"],
            "reuse_from": [],
            "owned_surfaces": ["Main window"],
            "guardrails": ["Do not fabricate state."],
            "next_steps": ["Add screen tests."],
            "validation": ["Run CTest."]
        }
        (root / "ui-implementation-profile.v1.json").write_text(json.dumps(profile), encoding="utf-8")
        design = root / "design-system"
        design.mkdir()
        palette = {"semantic": {
            "dark": {"page": "#050505", "surface": "#141414", "text": "#FFFFFF"},
            "light": {"page": "#FCFBF7", "surface": "#FFFFFF", "text": "#0A0A0A"}
        }}
        (design / "ivhs-color-system-v1.json").write_text(json.dumps(palette), encoding="utf-8")

    def test_wcag_contrast_calculation(self) -> None:
        self.assertAlmostEqual(relative_contrast("#FFFFFF", "#000000"), 21.0, places=2)

    def test_valid_profile_and_palette(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary) / "Fixture"
            root.mkdir()
            self.make_repo(root)
            result = audit_repository(root)
        self.assertEqual(result["errors"], [])
        self.assertEqual(len(result["contrast_checks"]), 4)

    def test_repository_identity_mismatch_fails(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary) / "Fixture"
            root.mkdir()
            self.make_repo(root)
            path = root / "ui-implementation-profile.v1.json"
            profile = json.loads(path.read_text(encoding="utf-8"))
            profile["repository"] = "Ivan-VHS/Other"
            path.write_text(json.dumps(profile), encoding="utf-8")
            result = audit_repository(root)
        self.assertTrue(any("profile repository" in item for item in result["errors"]))

    def test_low_contrast_fails(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary) / "Fixture"
            root.mkdir()
            self.make_repo(root)
            path = root / "design-system" / "ivhs-color-system-v1.json"
            palette = json.loads(path.read_text(encoding="utf-8"))
            palette["semantic"]["light"]["text"] = "#FFFFFF"
            path.write_text(json.dumps(palette), encoding="utf-8")
            result = audit_repository(root)
        self.assertTrue(any("contrast" in item and "< 4.5:1" in item for item in result["errors"]))

    def test_unknown_palette_shape_is_warning(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary) / "Fixture"
            root.mkdir()
            self.make_repo(root)
            path = root / "design-system" / "ivhs-color-system-v1.json"
            path.write_text(json.dumps({"palette": [{"hex": "#FFD400"}]}), encoding="utf-8")
            result = audit_repository(root)
        self.assertEqual(result["errors"], [])
        self.assertTrue(any("structural JSON check only" in item for item in result["warnings"]))


if __name__ == "__main__":
    unittest.main()
