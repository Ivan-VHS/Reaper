from __future__ import annotations

import unittest

from reaper.effects import (
    BUILTIN_EFFECTS,
    SUPPORTED_EFFECTS,
    EffectUnavailableError,
    current_effects,
    effect_scope,
    effects_for_builtin,
    get_effect,
    require_effect,
    validate_effect_set,
)


class EffectRegistryTests(unittest.TestCase):
    def test_builtin_effects_are_registered(self):
        self.assertEqual(effects_for_builtin("say"), frozenset({"console"}))
        self.assertEqual(effects_for_builtin("file_open"), frozenset({"filesystem", "allocate"}))
        self.assertEqual(effects_for_builtin("app_run"), frozenset({"process"}))
        self.assertEqual(effects_for_builtin("neko.pack"), frozenset({"filesystem"}))
        self.assertEqual(effects_for_builtin("neko.unpack"), frozenset({"filesystem"}))
        self.assertEqual(effects_for_builtin("neko.extension"), frozenset())
        self.assertEqual(effects_for_builtin("not_a_builtin"), frozenset())
        self.assertTrue(all(
            required <= SUPPORTED_EFFECTS
            for required in BUILTIN_EFFECTS.values()
        ))

    def test_effect_set_validation_is_stable_and_strict(self):
        self.assertEqual(
            validate_effect_set(["filesystem", "console"]),
            ("console", "filesystem"),
        )
        with self.assertRaises(ValueError):
            validate_effect_set(["console", "console"])
        with self.assertRaises(ValueError):
            validate_effect_set(["telepathy"])

    def test_effect_set_has_a_finite_cardinality_limit(self):
        with self.assertRaises(ValueError):
            validate_effect_set(["console"] * 33)

    def test_runtime_effect_scopes_remain_nested_and_task_local(self):
        self.assertEqual(dict(current_effects()), {})
        with effect_scope(console=lambda value: value.upper()):
            self.assertEqual(get_effect("console")("ready"), "READY")
            with effect_scope({"filesystem": object()}):
                self.assertIn("filesystem", current_effects())
                self.assertEqual(require_effect("console")("ok"), "OK")
            self.assertNotIn("filesystem", current_effects())
        with self.assertRaises(EffectUnavailableError):
            get_effect("console")


if __name__ == "__main__":
    unittest.main()
