from __future__ import annotations

import unittest

from reaper.runtime import Interpreter



LOUDNESS_V5_V6_SOURCE = r'''
import "../stdlib/audio_loudness.rpr" as loudness
import "../reaper/stdlib/json.rpr" as jsonlib

make v5 := jsonlib["decode_json"]("{\"schema\":\"pytyliki.audio-loudness.v1\",\"algorithm\":\"itu-r.bs.1770-5\",\"mode\":\"ebu-r128\",\"sample_rate\":48000,\"channels\":2,\"frames\":48000,\"momentary_valid\":true,\"momentary_lufs_milli\":-23000,\"short_term_valid\":false,\"short_term_lufs_milli\":0,\"integrated_valid\":false,\"integrated_lufs_milli\":0,\"integrated_blocks_total\":0,\"integrated_blocks_used\":0}")
make v6 := jsonlib["decode_json"]("{\"schema\":\"pytyliki.audio-loudness.v1\",\"algorithm\":\"itu-r.bs.1770-6\",\"mode\":\"ebu-r128\",\"sample_rate\":48000,\"channels\":2,\"frames\":48000,\"momentary_valid\":true,\"momentary_lufs_milli\":-23000,\"short_term_valid\":false,\"short_term_lufs_milli\":0,\"integrated_valid\":false,\"integrated_lufs_milli\":0,\"integrated_blocks_total\":0,\"integrated_blocks_used\":0}")
assert(loudness["audio_loudness_report_valid"](v5), "legacy BS.1770-5 evidence stays compatible")
assert(loudness["audio_loudness_report_valid"](v6), "new BS.1770-6 evidence is accepted")
emit "REAPER_AUDIO_LOUDNESS_V5_V6:PASS"
'''


SOURCE = r'''
import "../stdlib/axiom_verifier.rpr" as axiom
import "../reaper/stdlib/json.rpr" as jsonlib

make valid_report := jsonlib["decode_json"]("{\"schema\":\"ventusample.axiom-verifier.v1\",\"profile\":\"axiom.oneshot.v1\",\"valid\":true,\"compliant\":true,\"measurement_basis\":\"ITU-R BS.1770-6 gated loudness; internal 8x windowed-sinc peak estimate.\",\"true_peak_dbtp\":-13.9794,\"true_peak_ceiling_dbtp\":0,\"integrated_lufs\":null,\"target_integrated_lufs\":null,\"loudness_tolerance_lu\":1.5,\"dynamic_range\":{\"crest_db\":9.2,\"attack_to_body_ratio\":1.1,\"clipping_ratio\":0},\"phase\":{\"applicable\":false,\"minimum_correlation\":null,\"mean_correlation\":null,\"maximum_correlation\":null,\"anti_phase_windows\":0},\"spectrum\":{\"valid\":true,\"centroid_hz\":1450,\"flatness\":0.15,\"band_energy_ratio\":[0.1,0.2,0.5,0.15,0.05]},\"findings\":[{\"code\":\"axiom.loudness.not_applicable\",\"severity\":\"Info\",\"dimension\":\"loudness\",\"message\":\"Integrated LUFS is not required for a short one-shot.\",\"recommendation\":\"Use transient and peak checks.\"},{\"code\":\"axiom.phase.not_applicable\",\"severity\":\"Info\",\"dimension\":\"phase\",\"message\":\"Stereo phase does not apply to mono audio.\",\"recommendation\":\"No action.\"}],\"message\":\"Axiom release gate passed.\"}")
assert(axiom["axiom_verifier_report_valid"](valid_report), "valid OneShot evidence must pass structural validation")
make valid_admission := axiom["axiom_verifier_release_admission"](valid_report)
assert(valid_admission[0], "passing evidence must be admitted")
assert(valid_admission[1] == "AXIOM_RELEASE_GATE_PASSED", "successful admission must use the stable result code")
assert(valid_admission[2] == "EVIDENCE_ONLY_NO_AUDIO_MUTATION", "Reaper must not mutate samples")

make extra_report := jsonlib["decode_json"]("{\"schema\":\"ventusample.axiom-verifier.v1\",\"profile\":\"axiom.oneshot.v1\",\"valid\":true,\"compliant\":true,\"measurement_basis\":\"ITU-R BS.1770-6 gated loudness; internal 8x windowed-sinc peak estimate.\",\"true_peak_dbtp\":-13.9794,\"true_peak_ceiling_dbtp\":0,\"integrated_lufs\":null,\"target_integrated_lufs\":null,\"loudness_tolerance_lu\":1.5,\"dynamic_range\":{\"crest_db\":9.2,\"attack_to_body_ratio\":1.1,\"clipping_ratio\":0},\"phase\":{\"applicable\":false,\"minimum_correlation\":null,\"mean_correlation\":null,\"maximum_correlation\":null,\"anti_phase_windows\":0},\"spectrum\":{\"valid\":true,\"centroid_hz\":1450,\"flatness\":0.15,\"band_energy_ratio\":[0.1,0.2,0.5,0.15,0.05]},\"findings\":[{\"code\":\"axiom.loudness.not_applicable\",\"severity\":\"Info\",\"dimension\":\"loudness\",\"message\":\"Integrated LUFS is not required for a short one-shot.\",\"recommendation\":\"Use transient and peak checks.\"},{\"code\":\"axiom.phase.not_applicable\",\"severity\":\"Info\",\"dimension\":\"phase\",\"message\":\"Stereo phase does not apply to mono audio.\",\"recommendation\":\"No action.\"}],\"message\":\"Axiom release gate passed.\",\"unexpected\":true}")
assert(not axiom["axiom_verifier_report_valid"](extra_report), "unknown top-level fields must fail closed")
assert(axiom["axiom_verifier_release_admission"](extra_report)[1] == "AXIOM_REPORT_INVALID",
       "malformed evidence must return a stable invalid-report code")

make error_report := jsonlib["decode_json"]("{\"schema\":\"ventusample.axiom-verifier.v1\",\"profile\":\"axiom.oneshot.v1\",\"valid\":true,\"compliant\":true,\"measurement_basis\":\"ITU-R BS.1770-6 gated loudness; internal 8x windowed-sinc peak estimate.\",\"true_peak_dbtp\":-13.9794,\"true_peak_ceiling_dbtp\":0,\"integrated_lufs\":null,\"target_integrated_lufs\":null,\"loudness_tolerance_lu\":1.5,\"dynamic_range\":{\"crest_db\":9.2,\"attack_to_body_ratio\":1.1,\"clipping_ratio\":0},\"phase\":{\"applicable\":false,\"minimum_correlation\":null,\"mean_correlation\":null,\"maximum_correlation\":null,\"anti_phase_windows\":0},\"spectrum\":{\"valid\":true,\"centroid_hz\":1450,\"flatness\":0.15,\"band_energy_ratio\":[0.1,0.2,0.5,0.15,0.05]},\"findings\":[{\"code\":\"axiom.true_peak.exceeded\",\"severity\":\"Error\",\"dimension\":\"true_peak\",\"message\":\"True peak exceeded.\",\"recommendation\":\"Reduce peak.\"}],\"message\":\"Axiom release gate passed.\"}")
assert(not axiom["axiom_verifier_report_valid"](error_report),
       "a compliant report containing an Error finding is internally inconsistent")

make failed_report := jsonlib["decode_json"]("{\"schema\":\"ventusample.axiom-verifier.v1\",\"profile\":\"axiom.oneshot.v1\",\"valid\":true,\"compliant\":false,\"measurement_basis\":\"ITU-R BS.1770-6 gated loudness; internal 8x windowed-sinc peak estimate.\",\"true_peak_dbtp\":-13.9794,\"true_peak_ceiling_dbtp\":0,\"integrated_lufs\":null,\"target_integrated_lufs\":null,\"loudness_tolerance_lu\":1.5,\"dynamic_range\":{\"crest_db\":9.2,\"attack_to_body_ratio\":1.1,\"clipping_ratio\":0},\"phase\":{\"applicable\":false,\"minimum_correlation\":null,\"mean_correlation\":null,\"maximum_correlation\":null,\"anti_phase_windows\":0},\"spectrum\":{\"valid\":true,\"centroid_hz\":1450,\"flatness\":0.15,\"band_energy_ratio\":[0.1,0.2,0.5,0.15,0.05]},\"findings\":[{\"code\":\"axiom.loudness.not_applicable\",\"severity\":\"Info\",\"dimension\":\"loudness\",\"message\":\"Integrated LUFS is not required for a short one-shot.\",\"recommendation\":\"Use transient and peak checks.\"},{\"code\":\"axiom.phase.not_applicable\",\"severity\":\"Info\",\"dimension\":\"phase\",\"message\":\"Stereo phase does not apply to mono audio.\",\"recommendation\":\"No action.\"}],\"message\":\"Axiom release gate rejected the audio.\"}")
make peak_mismatch_report := jsonlib["decode_json"]("{\"schema\":\"ventusample.axiom-verifier.v1\",\"profile\":\"axiom.oneshot.v1\",\"valid\":true,\"compliant\":true,\"measurement_basis\":\"VentuSample K-weighted gated loudness implementation.\",\"true_peak_dbtp\":-0.5,\"true_peak_ceiling_dbtp\":-1,\"integrated_lufs\":null,\"target_integrated_lufs\":null,\"loudness_tolerance_lu\":1.5,\"dynamic_range\":{\"crest_db\":9.2,\"attack_to_body_ratio\":1.1,\"clipping_ratio\":0},\"phase\":{\"applicable\":false,\"minimum_correlation\":null,\"mean_correlation\":null,\"maximum_correlation\":null,\"anti_phase_windows\":0},\"spectrum\":{\"valid\":true,\"centroid_hz\":1450,\"flatness\":0.15,\"band_energy_ratio\":[0.1,0.2,0.5,0.15,0.05]},\"findings\":[],\"message\":\"Axiom release gate passed.\"}")
assert(not axiom["axiom_verifier_report_valid"](peak_mismatch_report),
       "a passing report with true peak above its own ceiling must fail consistency validation")
assert(axiom["axiom_verifier_report_valid"](failed_report),
       "a failed but structurally correct report remains valid evidence")
assert(not axiom["axiom_verifier_release_admission"](failed_report)[0],
       "a valid report that failed Axiom must not be admitted")
assert(axiom["axiom_verifier_release_admission"](failed_report)[1] == "AXIOM_RELEASE_GATE_FAILED",
       "failed evidence must return the stable release-gate code")

make streaming_report := jsonlib["decode_json"]("{\"schema\":\"ventusample.axiom-verifier.v1\",\"profile\":\"axiom.spotify-streaming-master.v1\",\"valid\":true,\"compliant\":true,\"measurement_basis\":\"ITU-R BS.1770-6 gated loudness; internal 8x windowed-sinc peak estimate.\",\"true_peak_dbtp\":-13.9794,\"true_peak_ceiling_dbtp\":0,\"integrated_lufs\":null,\"target_integrated_lufs\":-14,\"loudness_tolerance_lu\":1.5,\"dynamic_range\":{\"crest_db\":9.2,\"attack_to_body_ratio\":1.1,\"clipping_ratio\":0},\"phase\":{\"applicable\":false,\"minimum_correlation\":null,\"mean_correlation\":null,\"maximum_correlation\":null,\"anti_phase_windows\":0},\"spectrum\":{\"valid\":true,\"centroid_hz\":1450,\"flatness\":0.15,\"band_energy_ratio\":[0.1,0.2,0.5,0.15,0.05]},\"findings\":[{\"code\":\"axiom.loudness.not_applicable\",\"severity\":\"Info\",\"dimension\":\"loudness\",\"message\":\"Integrated LUFS is not required for a short one-shot.\",\"recommendation\":\"Use transient and peak checks.\"},{\"code\":\"axiom.phase.not_applicable\",\"severity\":\"Info\",\"dimension\":\"phase\",\"message\":\"Stereo phase does not apply to mono audio.\",\"recommendation\":\"No action.\"}],\"message\":\"Axiom release gate passed.\"}")
assert(not axiom["axiom_verifier_report_valid"](streaming_report),
       "a streaming target with unavailable integrated loudness cannot claim compliance")

emit "REAPER_AXIOM_REPORT_POLICY_V1:PASS"

'''


class AxiomReportPolicyTests(unittest.TestCase):
    def _run(self, engine: str) -> list[str]:
        output: list[str] = []
        result = Interpreter(output=output.append).run(
            SOURCE, "tests/axiom_verifier_policy.rpr", engine=engine
        )
        self.assertIsNone(result)
        return output


    def test_audio_loudness_adapter_accepts_v5_and_v6(self) -> None:
        expected = ["REAPER_AUDIO_LOUDNESS_V5_V6:PASS"]
        for engine in ("treewalk", "vm"):
            output: list[str] = []
            result = Interpreter(output=output.append).run(
                LOUDNESS_V5_V6_SOURCE,
                "tests/axiom_loudness_compatibility.rpr",
                engine=engine,
            )
            self.assertIsNone(result)
            self.assertEqual(output, expected)

    def test_treewalk_and_vm_enforce_identical_read_only_policy(self) -> None:
        expected = ["REAPER_AXIOM_REPORT_POLICY_V1:PASS"]
        self.assertEqual(self._run("treewalk"), expected)
        self.assertEqual(self._run("vm"), expected)


if __name__ == "__main__":
    unittest.main()
