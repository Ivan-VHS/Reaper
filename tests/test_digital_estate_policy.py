import unittest
from reaper.digital_estate import DigitalDirective, EstatePolicy, EstatePolicyError, PersonaManifest

class DigitalEstatePolicyTests(unittest.TestCase):
    def setUp(self):
        self.directive = DigitalDirective(
            "directive-v1", frozenset({"preservation","persona_approximation"}),
            allowed_modalities=frozenset({"file_archive","derivative_agent"}),
            persona_approximation_authorized=True,
            third_party_data_authorized=False,
        )
        self.persona = PersonaManifest(
            "persona-1","estate-1","model-1",
            frozenset({"archive.read_metadata","response.draft"}),
        )
        self.policy = EstatePolicy()

    def test_explicit_archive_read_allowed(self):
        result=self.policy.evaluate(self.directive,purpose="preservation",modality="file_archive",
            action="archive.read_metadata",now_utc="2026-12-05T10:00:00Z")
        self.assertTrue(result.allowed)

    def test_persona_action_requires_manifest_capability(self):
        good=self.policy.evaluate(self.directive,purpose="persona_approximation",modality="derivative_agent",
            action="response.draft",now_utc="2026-12-05T10:00:00Z",persona=self.persona,estate_id="estate-1")
        bad=self.policy.evaluate(self.directive,purpose="persona_approximation",modality="derivative_agent",
            action="archive.read_content",now_utc="2026-12-05T10:00:00Z",persona=self.persona,estate_id="estate-1")
        self.assertTrue(good.allowed)
        self.assertEqual(bad.reason,"persona_capability_not_granted")

    def test_persona_requires_manifest_and_matching_estate(self):
        missing=self.policy.evaluate(self.directive,purpose="persona_approximation",modality="derivative_agent",
            action="response.draft",now_utc="2026-12-05T10:00:00Z")
        mismatch=self.policy.evaluate(self.directive,purpose="persona_approximation",modality="derivative_agent",
            action="response.draft",now_utc="2026-12-05T10:00:00Z",persona=self.persona,estate_id="estate-other")
        self.assertEqual(missing.reason,"persona_manifest_required")
        self.assertEqual(mismatch.reason,"persona_estate_mismatch")

    def test_denies_expired_revoked_and_third_party(self):
        expired=DigitalDirective("expired",frozenset({"preservation"}),
            allowed_modalities=frozenset({"file_archive"}),expires_at_utc="2026-12-01T00:00:00Z")
        result=self.policy.evaluate(expired,purpose="preservation",modality="file_archive",
            action="archive.read_metadata",now_utc="2026-12-05T00:00:00Z")
        self.assertEqual(result.reason,"directive_expired")
        result=self.policy.evaluate(self.directive,purpose="preservation",modality="file_archive",
            action="archive.read_metadata",now_utc="2026-12-05T00:00:00Z",includes_third_party_data=True)
        self.assertEqual(result.reason,"third_party_data_not_authorized")

    def test_denies_external_and_root_capabilities(self):
        result=self.policy.evaluate(self.directive,purpose="preservation",modality="file_archive",
            action="network.egress",now_utc="2026-12-05T00:00:00Z")
        self.assertFalse(result.allowed)
        with self.assertRaises(EstatePolicyError):
            PersonaManifest("persona-2","estate-1","model-1",frozenset({"response.draft"}),root_access=True)

if __name__ == "__main__": unittest.main()
