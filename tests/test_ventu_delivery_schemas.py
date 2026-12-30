import json
import unittest
from pathlib import Path

from jsonschema import Draft202012Validator


ROOT = Path(__file__).resolve().parents[1]
SCHEMAS = ROOT / "schemas"


def load_schema(name):
    value = json.loads((SCHEMAS / name).read_text(encoding="utf-8"))
    Draft202012Validator.check_schema(value)
    return value


class VentuDeliverySchemasTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.profile_schema = load_schema("ventu.delivery-profile.v1.schema.json")
        cls.report_schema = load_schema("reaper.ventu-native-delivery-report.v1.schema.json")
        cls.receipt_schema = load_schema("ventusample.quality-receipt.v1.schema.json")

    def test_profile_schema_admits_pcm24_one_shot_and_rejects_pcm16(self):
        profile = {
            "schema": "ventu.delivery-profile.v1",
            "version": 1,
            "profile_id": "ida26-one-shot-pcm24",
            "asset_kind": "one_shot",
            "destination": "universal",
            "required_sample_rate_hz": 48000,
            "required_channels": 2,
            "required_bit_depth": 24,
            "required_encoding": "integer_pcm",
            "maximum_true_peak_dbtp": -1.0,
            "maximum_absolute_dc_offset": 0.001,
            "require_zero_clipped_samples": True,
            "require_manifest_readback": True,
            "require_sha256_match": True,
            "require_rights_for_redistribution": True,
            "require_derivative_rights": True,
            "require_human_review": True,
            "require_mono_compatibility_review": True,
            "loop": {
                "tempo_milli_bpm": 93000,
                "time_signature_numerator": 4,
                "time_signature_denominator": 4,
                "bar_count": 4,
                "grid_tolerance_frames": 1,
            },
        }
        Draft202012Validator(self.profile_schema).validate(profile)
        profile["required_bit_depth"] = 16
        self.assertFalse(Draft202012Validator(self.profile_schema).is_valid(profile))

    def test_native_report_schema_has_exact_versioned_16_field_layout(self):
        report = [
            "reaper.ventu-native-delivery-report.v1", 1, "PASS", 10, 0, 0,
            True, True, True, True, True, True, True, True, True, True,
        ]
        Draft202012Validator(self.report_schema).validate(report)
        report[9] = "yes"
        self.assertFalse(Draft202012Validator(self.report_schema).is_valid(report))

    def test_receipt_schema_accepts_full_evidence_record(self):
        receipt = {
            "schema": "ventusample.quality-receipt.v1",
            "version": 1,
            "standard_year": 2026,
            "result": "PASS",
            "standard": "ventusample.industry-delivery-standard.v1",
            "true_peak_standard": "ITU-R BS.1770-6 Annex 2",
            "profile": {
                "id": "ida26-one-shot-pcm24", "asset_kind": 1,
                "destination": "universal", "sample_rate_hz": 48000,
                "channels": 2, "bit_depth": 24, "encoding": 1,
                "maximum_true_peak_dbtp": -1.0,
                "maximum_absolute_dc_offset": 0.001,
            },
            "pack": {
                "pack_id": "utka-heavyweight-vol-01",
                "title": "UTKA Heavyweight Vol. 01", "creator": "ivan-vhs",
                "version": "1.0.0", "render_id": "render-2026-12-31-a",
                "project_seed": 420042,
                "manifest_sha256": "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
                "asset_count": 1,
            },
            "toolchain": {
                "application_version": "VentuSample-2026.12",
                "renderer_version": "ventu-render-4",
                "resampler_version": "blackman-sinc-32",
                "policy_version": "reaper-ventu-delivery-1",
                "receipt_id": "receipt-0001",
            },
            "human_review": {
                "approved": True, "reviewer_id": "qa-reviewer-01",
                "timestamp_utc": "2026-12-31T22:15:00Z",
            },
            "summary": {"assets_checked": 1, "assets_passed": 1, "errors": 0, "holds": 0},
            "issues": [],
            "assets": [{
                "asset_id": "kick-001", "path": "samples/kick.wav",
                "sha256": "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
                "file_size_bytes": 192044, "frames": 48000, "duration_seconds": 1.0,
                "sample_rate_hz": 48000, "channels": 2, "bit_depth": 24,
                "sample_peak_dbfs": -2.0, "rms_dbfs": -12.0, "true_peak_dbtp": -1.2,
                "true_peak_standard": "ITU-R BS.1770-6 Annex 2",
                "true_peak_meter_build_id": "ventu-meter-2026.12.1",
                "true_peak_oversampling": 4, "true_peak_oversampled_rate_hz": 192000,
                "true_peak_test_cases_passed": 9, "true_peak_test_cases_total": 9,
                "true_peak_minimum_error_db": -0.3, "true_peak_maximum_error_db": 0.15,
                "true_peak_four_phase_fir": True,
                "true_peak_test_vectors_match_current_build": True,
                "dc_offset": 0.0001, "clipped_sample_count": 0, "integrated_lufs": None,
                "rights": "original", "provenance": "procedural",
                "tempo_milli_bpm": 0, "time_signature_numerator": 0,
                "time_signature_denominator": 0, "bar_count": 0,
                "start_frame": 0, "relative_stem_balance_preserved": True,
            }],
            "receipt_signature": None,
            "signature_status": "unsigned_not_implemented",
        }
        Draft202012Validator(self.receipt_schema).validate(receipt)
        receipt["signature_status"] = "signed"
        self.assertFalse(Draft202012Validator(self.receipt_schema).is_valid(receipt))

    def test_native_generated_receipt_fixture_when_present(self):
        fixture = ROOT / "build" / "ventusample-quality-receipt.fixture.json"
        if not fixture.exists():
            self.skipTest("native CTest has not emitted the receipt fixture yet")
        receipt = json.loads(fixture.read_text(encoding="utf-8"))
        Draft202012Validator(self.receipt_schema).validate(receipt)

    def test_hold_receipt_can_record_missing_meter_attestation(self):
        self.assertEqual(
            self.receipt_schema["properties"]["result"]["enum"],
            ["PASS", "HOLD", "FAIL"],
        )
        assets_schema = self.receipt_schema["properties"]["assets"]["items"]["properties"]
        self.assertEqual(assets_schema["true_peak_standard"]["type"], ["string", "null"])
        self.assertEqual(assets_schema["true_peak_test_cases_passed"]["maximum"], 9)


if __name__ == "__main__":
    unittest.main()
