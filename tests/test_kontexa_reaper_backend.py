from __future__ import annotations
import unittest
from kontexa.reaper_backend import backend_status, validate_translation_request
from kontexa.engine import KontexaError

class ReaperTranslationPolicyTests(unittest.TestCase):
    def request(self, **overrides):
        payload={"text":"A small source document.","source_lang":"English","target_lang":"Ukrainian","chunk_chars":4200}
        payload.update(overrides)
        return payload
    def test_backend_reports_actual_execution_mode(self):
        status=backend_status()
        self.assertIn(status["engine"],{"reaper-treewalk","host-compatibility"})
        self.assertEqual(status["policy"],"kontexa.translation-policy.v1")
        self.assertEqual(status["reaper_available"],status["engine"]=="reaper-treewalk")
    def test_valid_request_is_accepted(self):
        result=validate_translation_request(self.request())
        self.assertTrue(result["accepted"])
        self.assertEqual(result["code"],"OK")
        self.assertEqual(result["source_chars"],len("A small source document."))
    def test_document_limit_is_enforced(self):
        with self.assertRaisesRegex(KontexaError,"60,000"):
            validate_translation_request(self.request(text="x"*60001))
    def test_same_language_pair_is_rejected_case_insensitively(self):
        with self.assertRaisesRegex(KontexaError,"must differ"):
            validate_translation_request(self.request(source_lang="ENGLISH",target_lang="English"))
    def test_chunk_bounds_and_boolean_types_are_rejected(self):
        for value in (True,799,8001):
            with self.subTest(value=value),self.assertRaises(KontexaError):
                validate_translation_request(self.request(chunk_chars=value))
    def test_invalid_document_type_and_nul_are_rejected(self):
        with self.assertRaisesRegex(KontexaError,"Document must be text"):
            validate_translation_request(self.request(text=[]))
        with self.assertRaisesRegex(KontexaError,"NUL"):
            validate_translation_request(self.request(text="bad\x00text"))

if __name__=="__main__":unittest.main()
