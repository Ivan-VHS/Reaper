from __future__ import annotations

import unittest
from pathlib import Path


class ReaperStudioPolicyPackagingTests(unittest.TestCase):
    def setUp(self) -> None:
        self.repository_root = Path(__file__).resolve().parents[1]
        self.package_root = self.repository_root / "reaper" / "studio_policy"

    def test_studio_policy_resources_are_bundled_and_match_canonical_sources(self) -> None:
        pairs = (
            (
                self.repository_root / "applications" / "studio_experience" / "backend.rpr",
                self.package_root / "applications" / "studio_experience" / "backend.rpr",
            ),
            (
                self.repository_root / "studio" / "experience_shell.rpr",
                self.package_root / "studio" / "experience_shell.rpr",
            ),
        )
        for canonical, packaged in pairs:
            with self.subTest(resource=canonical.name):
                self.assertTrue(canonical.is_file(), f"canonical source missing: {canonical}")
                self.assertTrue(packaged.is_file(), f"packaged resource missing: {packaged}")
                self.assertEqual(packaged.read_bytes(), canonical.read_bytes())

    def test_studio_policy_package_has_an_importable_package_marker(self) -> None:
        marker = self.package_root / "__init__.py"
        self.assertTrue(marker.is_file())


if __name__ == "__main__":
    unittest.main()
