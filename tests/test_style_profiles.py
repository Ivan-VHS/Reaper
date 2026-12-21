from __future__ import annotations

import unittest

from reaper.style_profiles import get_style_profile, list_style_profiles


class StyleProfileTests(unittest.TestCase):
    def test_profile_ids_are_unique_and_stable(self):
        profiles = list_style_profiles()
        identifiers = [profile.profile_id for profile in profiles]
        self.assertEqual(len(identifiers), len(set(identifiers)))
        self.assertEqual(
            identifiers,
            ["neo-modern", "minimal", "compact", "expressive", "classic"],
        )

    def test_profiles_are_immutable(self):
        profile = get_style_profile("neo-modern")
        with self.assertRaises(AttributeError):
            profile.indent_width = 2

    def test_unknown_profile_has_actionable_error(self):
        with self.assertRaisesRegex(ValueError, "available profiles"):
            get_style_profile("futuristic")


if __name__ == "__main__":
    unittest.main()
