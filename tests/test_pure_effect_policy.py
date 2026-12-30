from __future__ import annotations
import unittest
from reaper.parser import parse
from reaper.pure_effect_policy import evaluate_pure_policy

class PureEffectPolicyTests(unittest.TestCase):
    def test_local_pure_function_is_accepted(self):
        tree = parse("craft twice(value) { yield value * 2 }\nmake answer := twice(21)")
        result = evaluate_pure_policy(tree)
        self.assertTrue(result.ok, result.as_dict())
    def test_output_effect_is_rejected(self):
        result = evaluate_pure_policy(parse('emit "not pure"'))
        self.assertFalse(result.ok)
        self.assertTrue(result.effects)
    def test_unknown_host_call_is_rejected(self):
        result = evaluate_pure_policy(parse("make answer := unknown_host_operation(1)"))
        self.assertFalse(result.ok)
        self.assertIn("unknown_host_operation", result.unknown_calls)
    def test_neko_io_calls_are_recognized_as_effectful(self):
        result = evaluate_pure_policy(parse('make artifact := neko.pack("a.jpg", "b.mp3")'))
        self.assertFalse(result.ok)
        self.assertIn("filesystem", result.effects)
        self.assertNotIn("neko.pack", result.unknown_calls)

    def test_neko_extension_identity_helper_is_pure(self):
        result = evaluate_pure_policy(parse('make suffix := neko.combine_extension("a.jpg", "b.mp3")'))
        self.assertTrue(result.ok, result.as_dict())
        self.assertNotIn("neko.combine_extension", result.unknown_calls)

    def test_unresolved_import_is_rejected(self):
        # A pure module import must be resolved to an explicit effect summary.
        tree = parse('import "unresolved.module"')
        result = evaluate_pure_policy(tree)
        self.assertFalse(result.ok)
        self.assertTrue(any(item.code == "RPR-EFF0006" for item in result.diagnostics))

if __name__ == "__main__":
    unittest.main()
