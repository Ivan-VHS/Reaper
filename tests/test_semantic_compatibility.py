from __future__ import annotations
import unittest
import contextlib
import io
from reaper.compatibility import (
    CompatibilityError, build_profile, default_vectors, evaluate, run_conformance,
    I64_MAX, I64_MIN,
)

class SemanticCompatibilityTests(unittest.TestCase):
    def test_reference_implementation_passes_all_profile_vectors(self):
        result=run_conformance("python-reference",evaluate)
        self.assertEqual(result.status,"PASS")
        self.assertEqual(result.vectors_total,len(default_vectors()))
        self.assertEqual(result.vectors_passed,result.vectors_total)
        self.assertEqual(result.vectors_failed,0)
        self.assertEqual(len(result.report_sha256),64)

    def test_overflow_and_division_are_explicit_errors(self):
        with self.assertRaisesRegex(CompatibilityError,"integer_overflow"):
            evaluate("i64.add",[{"type":"i64","value":I64_MAX},{"type":"i64","value":1}])
        with self.assertRaisesRegex(CompatibilityError,"integer_overflow"):
            evaluate("i64.div_trunc",[{"type":"i64","value":I64_MIN},{"type":"i64","value":-1}])
        with self.assertRaisesRegex(CompatibilityError,"division_by_zero"):
            evaluate("i64.div_trunc",[{"type":"i64","value":4},{"type":"i64","value":0}])

    def test_bool_does_not_coerce_to_integer(self):
        with self.assertRaises(CompatibilityError):
            evaluate("i64.add",[{"type":"i64","value":True},{"type":"i64","value":1}])

    def test_unicode_scalar_count_does_not_normalize(self):
        result=evaluate("string.scalar_length",[{"type":"string","value":"e\u0301"}])
        self.assertEqual(result,{"type":"i64","value":2})
        result=evaluate("string.scalar_length",[{"type":"string","value":"🧊"}])
        self.assertEqual(result,{"type":"i64","value":1})

    def test_profile_marks_external_targets_unverified(self):
        profile=build_profile()
        self.assertEqual(profile["profile_id"],"ivan-vhs.typed-core.v1")
        self.assertTrue(profile["support_policy"]["semantic_claim_requires_executed_adapter"])
        self.assertTrue(all(t["status"]=="not_verified" for t in profile["targets"] if t["language"]!="Python"))

    def test_cli_reference_verification(self):
        output = io.StringIO()
        with contextlib.redirect_stdout(output):
            status = main(["verify-reference"])
        self.assertEqual(status, 0)
        self.assertIn('"status": "PASS"', output.getvalue())

    def test_broken_adapter_fails_conformance(self):
        def wrong(operation,arguments):
            return {"type":"i64","value":0}
        result=run_conformance("broken-adapter",wrong,default_vectors()[:1])
        self.assertEqual(result.status,"FAIL")
        self.assertEqual(result.vectors_failed,1)

    def test_rejects_unpaired_surrogates_and_noncanonical_base64(self):
        with self.assertRaises(CompatibilityError):
            evaluate("string.scalar_length",[{"type":"string","value":"\ud800"}])
        with self.assertRaises(CompatibilityError):
            evaluate("bytes.concat",[{"type":"bytes","value":"YQ"},{"type":"bytes","value":"Yg=="}])

if __name__=="__main__": unittest.main()
