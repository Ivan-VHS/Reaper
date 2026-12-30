#include "reaper/ventu_delivery.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static const char *kHashA =
    "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
static const char *kHashB =
    "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855";

static ReaperVentuTruePeakAttestation base_true_peak(void)
{
    ReaperVentuTruePeakAttestation attestation = {
        .standard_id = "ITU-R BS.1770-6 Annex 2",
        .meter_build_id = "ventu-meter-2026.12.1",
        .source_sample_rate_hz = 48000u,
        .oversampling_ratio = 4u,
        .oversampled_sample_rate_hz = 192000u,
        .minimum_test_cases_total = 9u,
        .minimum_test_cases_passed = 9u,
        .minimum_test_error_db = -0.30,
        .maximum_test_error_db = 0.15,
        .uses_four_phase_fir = true,
        .test_vectors_match_current_build = true
    };
    return attestation;
}

static ReaperVentuDeliveryProfile base_profile(ReaperVentuAssetKind kind)
{
    ReaperVentuDeliveryProfile profile = {
        .profile_id = "ida26-one-shot-pcm24",
        .schema_version = 1u,
        .asset_kind = kind,
        .destination = REAPER_VENTU_DESTINATION_UNIVERSAL,
        .required_sample_rate_hz = 48000u,
        .required_channels = 2u,
        .required_bit_depth = 24u,
        .required_encoding = REAPER_VENTU_ENCODING_INTEGER_PCM,
        .maximum_true_peak_dbtp = -1.0,
        .maximum_absolute_dc_offset = 0.001,
        .require_zero_clipped_samples = true,
        .require_manifest_readback = true,
        .require_sha256_match = true,
        .require_rights_for_redistribution = true,
        .require_derivative_rights = true,
        .require_human_review = true,
        .require_mono_compatibility_review = true,
        .loop_tempo_milli_bpm = 120000u,
        .loop_time_signature_numerator = 4u,
        .loop_time_signature_denominator = 4u,
        .loop_bar_count = 4u,
        .loop_grid_tolerance_frames = 1u
    };
    return profile;
}

static ReaperVentuAssetEvidence base_asset(void)
{
    ReaperVentuAssetEvidence asset = {
        .asset_id = "kick-001",
        .relative_path = "samples/kick.wav",
        .render_id = "render-2026-12-31-a",
        .project_seed = 420042u,
        .manifest_sha256 = kHashA,
        .reopened_file_sha256 = kHashA,
        .manifest_byte_size = 192044u,
        .reopened_file_byte_size = 192044u,
        .manifest_frames = 48000u,
        .reopened_file_frames = 48000u,
        .sample_rate_hz = 48000u,
        .channels = 2u,
        .bit_depth = 24u,
        .encoding = REAPER_VENTU_ENCODING_INTEGER_PCM,
        .wav_file_reopened = true,
        .decoded_metadata_matches_manifest = true,
        .sample_peak_dbfs = -2.0,
        .rms_dbfs = -12.0,
        .duration_seconds = 1.0,
        .integrated_lufs_available = false,
        .integrated_lufs = 0.0,
        .true_peak_dbtp = -1.2,
        .absolute_dc_offset = 0.0001,
        .clipped_sample_count = 0u,
        .digital_silence = false,
        .stereo_correlation_available = true,
        .stereo_correlation = 0.98,
        .mono_fold_down_available = true,
        .mono_fold_down_rms_ratio = 0.91,
        .mono_compatibility_review_approved = true,
        .rights_status = REAPER_VENTU_RIGHTS_ORIGINAL,
        .redistribution_allowed = true,
        .derivatives_allowed = true,
        .provenance = REAPER_VENTU_PROVENANCE_PROCEDURAL,
        .generative_ai_content = false,
        .tempo_milli_bpm = 120000u,
        .time_signature_numerator = 4u,
        .time_signature_denominator = 4u,
        .bar_count = 4u,
        .loop_grid_metadata_verified = true,
        .start_frame = 0u,
        .relative_stem_balance_preserved = true,
        .true_peak_attestation = {
            .standard_id = "ITU-R BS.1770-6 Annex 2",
            .meter_build_id = "ventu-meter-2026.12.1",
            .source_sample_rate_hz = 48000u,
            .oversampling_ratio = 4u,
            .oversampled_sample_rate_hz = 192000u,
            .minimum_test_cases_total = 9u,
            .minimum_test_cases_passed = 9u,
            .minimum_test_error_db = -0.30,
            .maximum_test_error_db = 0.15,
            .uses_four_phase_fir = true,
            .test_vectors_match_current_build = true
        },
        .human_listening_review_approved = true
    };
    return asset;
}

static ReaperVentuPackEvidence base_pack(const ReaperVentuAssetEvidence *assets,
                                          size_t asset_count)
{
    ReaperVentuPackEvidence pack = {
        .pack_id = "utka-heavyweight-vol-01",
        .title = "UTKA Heavyweight Vol. 01",
        .creator = "ivan-vhs",
        .version = "1.0.0",
        .render_id = "render-2026-12-31-a",
        .project_seed = 420042u,
        .manifest_sha256 = kHashB,
        .reopened_manifest_sha256 = kHashB,
        .declared_asset_count = (uint64_t)asset_count,
        .manifest_reopened = true,
        .manifest_schema_valid = true,
        .manifest_paths_contained = true,
        .asset_count = asset_count,
        .assets = assets
    };
    return pack;
}

static ReaperVentuHumanReview approved_review(void)
{
    ReaperVentuHumanReview review = {
        .approved = true,
        .reviewer_id = "qa-reviewer-01",
        .timestamp_utc = "2026-12-31T22:15:00Z"
    };
    return review;
}

static bool report_has_issue(const ReaperVentuPackReport *report,
                             ReaperVentuIssueCode code)
{
    size_t index;
    for (index = 0u; index < report->issue_count; ++index) {
        if (report->issues[index].code == code) return true;
    }
    return false;
}

static void test_sha256_and_safe_paths(void)
{
    static const char expected_abc[] =
        "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
    assert(reaper_ventu_sha256_buffer_matches("abc", 3u, expected_abc));
    assert(!reaper_ventu_sha256_buffer_matches("abcd", 4u, expected_abc));
    assert(reaper_ventu_valid_sha256(expected_abc));
    assert(!reaper_ventu_valid_sha256("not-a-digest"));
    assert(reaper_ventu_valid_relative_path("samples/kick.wav"));
    assert(reaper_ventu_valid_relative_path("loops/east-coast/loop_93bpm.wav"));
    assert(!reaper_ventu_valid_relative_path("../outside.wav"));
    assert(!reaper_ventu_valid_relative_path("samples/../../outside.wav"));
    assert(!reaper_ventu_valid_relative_path("/absolute/kick.wav"));
    assert(!reaper_ventu_valid_relative_path("C:\\samples\\kick.wav"));
    assert(!reaper_ventu_valid_relative_path("samples//kick.wav"));
}

static void test_true_peak_qualification(void)
{
    ReaperVentuTruePeakAttestation attestation = base_true_peak();
    assert(reaper_ventu_qualify_true_peak(&attestation));

    attestation.source_sample_rate_hz = 44100u;
    attestation.oversampled_sample_rate_hz = 176400u;
    assert(!reaper_ventu_qualify_true_peak(&attestation));
    attestation.oversampling_ratio = 5u;
    attestation.oversampled_sample_rate_hz = 220500u;
    assert(reaper_ventu_qualify_true_peak(&attestation));

    attestation.minimum_test_cases_passed = 8u;
    assert(!reaper_ventu_qualify_true_peak(&attestation));
    attestation.minimum_test_cases_passed = 9u;
    attestation.minimum_test_error_db = -0.41;
    assert(!reaper_ventu_qualify_true_peak(&attestation));
    attestation.minimum_test_error_db = -0.40;
    attestation.maximum_test_error_db = 0.20;
    assert(reaper_ventu_qualify_true_peak(&attestation));

    attestation.standard_id = "ITU-R BS.1770-5 Annex 2";
    assert(!reaper_ventu_qualify_true_peak(&attestation));
}

static void test_loop_frame_math(void)
{
    uint64_t frames = 0u;
    assert(reaper_ventu_calculate_loop_frames(
        48000u, 120000u, 4u, 4u, 4u, &frames));
    assert(frames == 384000u);
    assert(!reaper_ventu_calculate_loop_frames(
        48000u, 0u, 4u, 4u, 4u, &frames));
}

static void test_clean_pack_passes_and_writes_receipt(void)
{
    ReaperVentuDeliveryProfile profile = base_profile(REAPER_VENTU_ASSET_ONE_SHOT);
    ReaperVentuAssetEvidence asset = base_asset();
    ReaperVentuPackEvidence pack = base_pack(&asset, 1u);
    ReaperVentuPackReport report;
    ReaperVentuHumanReview review = approved_review();
    ReaperVentuReceiptMetadata metadata = {
        .application_version = "VentuSample-2026.12",
        .renderer_version = "ventu-render-4",
        .resampler_version = "blackman-sinc-32",
        .policy_version = "reaper-ventu-delivery-1",
        .receipt_id = "receipt-0001"
    };
    char receipt[8192];
    size_t written = 0u;

    assert(reaper_ventu_validate_pack(&profile, &pack, &report));
    assert(report.result == REAPER_VENTU_RESULT_PASS);
    assert(report.assets_checked == 1u);
    assert(report.assets_passed == 1u);
    assert(reaper_ventu_export_admission(&report, &review) == REAPER_VENTU_RESULT_PASS);

    assert(reaper_ventu_write_receipt_json(
        &profile, &pack, &report, &review, &metadata,
        receipt, sizeof receipt, &written));
    assert(written > 0u);
    assert(strstr(receipt, "\"result\":\"PASS\"") != NULL);
    assert(strstr(receipt, "\"true_peak_standard\":\"ITU-R BS.1770-6 Annex 2\"") != NULL);
    assert(strstr(receipt, "\"signature_status\":\"unsigned_not_implemented\"") != NULL);
    assert(strstr(receipt, "kick-001") != NULL);
    {
        FILE *fixture = fopen("ventusample-quality-receipt.fixture.json", "wb");
        require(fixture != NULL, "receipt fixture output should be created");
        require(fwrite(receipt, 1u, written, fixture) == written,
                "complete generated receipt should be written to the CTest directory");
        require(fclose(fixture) == 0, "generated receipt fixture should close cleanly");
    }

    assert(!reaper_ventu_write_receipt_json(
        &profile, &pack, &report, &review, &metadata,
        receipt, 24u, &written));
}

static void test_policy_evidence_bridge_fails_closed(void)
{
    ReaperVentuDeliveryProfile profile = base_profile(REAPER_VENTU_ASSET_ONE_SHOT);
    ReaperVentuAssetEvidence asset = base_asset();
    ReaperVentuPackEvidence pack = base_pack(&asset, 1u);
    ReaperVentuPackReport report;
    ReaperVentuHumanReview review = approved_review();
    ReaperVentuPolicyEvidence evidence;

    assert(reaper_ventu_validate_pack(&profile, &pack, &report));
    assert(report.result == REAPER_VENTU_RESULT_PASS);
    assert(reaper_ventu_build_policy_evidence(
        &profile, &pack, &report, &review, true, true, &evidence));
    assert(evidence.result == REAPER_VENTU_RESULT_PASS);
    assert(evidence.wav_readback_complete);
    assert(evidence.manifest_sha256_valid);
    assert(evidence.all_asset_sha256_valid);
    assert(evidence.all_true_peak_qualified);
    assert(evidence.format_and_metadata_match);
    assert(evidence.kind_specific_structure_valid);
    assert(evidence.rights_and_destination_valid);
    assert(evidence.human_review_complete);
    assert(evidence.receipt_persisted && evidence.receipt_readback_valid);

    assert(reaper_ventu_build_policy_evidence(
        &profile, &pack, &report, &review, false, false, &evidence));
    assert(evidence.result == REAPER_VENTU_RESULT_HOLD);

    pack.reopened_manifest_sha256 = kHashA;
    assert(reaper_ventu_validate_pack(&profile, &pack, &report));
    assert(report.result == REAPER_VENTU_RESULT_FAIL);
    assert(reaper_ventu_build_policy_evidence(
        &profile, &pack, &report, &review, true, true, &evidence));
    assert(evidence.result == REAPER_VENTU_RESULT_FAIL);
    assert(!evidence.manifest_sha256_valid);

    asset = base_asset();
    pack = base_pack(&asset, 1u);
    assert(reaper_ventu_validate_pack(&profile, &pack, &report));
    assert(report.result == REAPER_VENTU_RESULT_PASS);
    report.error_count = 0u;
    report.hold_count = 0u;
    report.issue_count = 0u;
    pack.reopened_manifest_sha256 = kHashA;
    assert(reaper_ventu_build_policy_evidence(
        &profile, &pack, &report, &review, true, true, &evidence));
    assert(evidence.result == REAPER_VENTU_RESULT_FAIL);
}

static void test_readback_hash_and_peak_fail_closed(void)
{
    ReaperVentuDeliveryProfile profile = base_profile(REAPER_VENTU_ASSET_ONE_SHOT);
    ReaperVentuAssetEvidence asset = base_asset();
    ReaperVentuPackEvidence pack = base_pack(&asset, 1u);
    ReaperVentuPackReport report;

    asset.wav_file_reopened = false;
    assert(reaper_ventu_validate_pack(&profile, &pack, &report));
    assert(report.result == REAPER_VENTU_RESULT_HOLD);
    assert(report_has_issue(&report, REAPER_VENTU_ISSUE_FILE_NOT_REOPENED));

    asset = base_asset();
    asset.reopened_file_sha256 = kHashB;
    pack = base_pack(&asset, 1u);
    assert(reaper_ventu_validate_pack(&profile, &pack, &report));
    assert(report.result == REAPER_VENTU_RESULT_FAIL);
    assert(report_has_issue(&report, REAPER_VENTU_ISSUE_FILE_HASH_MISMATCH));

    asset = base_asset();
    asset.true_peak_dbtp = -0.5;
    pack = base_pack(&asset, 1u);
    assert(reaper_ventu_validate_pack(&profile, &pack, &report));
    assert(report.result == REAPER_VENTU_RESULT_FAIL);
    assert(report_has_issue(&report, REAPER_VENTU_ISSUE_TRUE_PEAK_OVER_CEILING));

    asset = base_asset();
    asset.true_peak_attestation.minimum_test_cases_passed = 8u;
    pack = base_pack(&asset, 1u);
    assert(reaper_ventu_validate_pack(&profile, &pack, &report));
    assert(report.result == REAPER_VENTU_RESULT_HOLD);
    assert(report_has_issue(&report, REAPER_VENTU_ISSUE_TRUE_PEAK_UNQUALIFIED));
}

static void test_rights_and_destination_rules(void)
{
    ReaperVentuDeliveryProfile profile = base_profile(REAPER_VENTU_ASSET_ONE_SHOT);
    ReaperVentuAssetEvidence asset = base_asset();
    ReaperVentuPackEvidence pack;
    ReaperVentuPackReport report;

    asset.rights_status = REAPER_VENTU_RIGHTS_UNKNOWN;
    asset.redistribution_allowed = false;
    asset.derivatives_allowed = false;
    pack = base_pack(&asset, 1u);
    assert(reaper_ventu_validate_pack(&profile, &pack, &report));
    assert(report.result == REAPER_VENTU_RESULT_FAIL);
    assert(report_has_issue(&report, REAPER_VENTU_ISSUE_RIGHTS_NOT_CLEARED));

    profile.destination = REAPER_VENTU_DESTINATION_SPLICE_SOUNDS;
    asset = base_asset();
    asset.generative_ai_content = true;
    asset.provenance = REAPER_VENTU_PROVENANCE_AI_GENERATED;
    pack = base_pack(&asset, 1u);
    assert(reaper_ventu_validate_pack(&profile, &pack, &report));
    assert(report.result == REAPER_VENTU_RESULT_FAIL);
    assert(report_has_issue(&report, REAPER_VENTU_ISSUE_SPLICE_AI_POLICY));
}

static void test_loop_grid_profile(void)
{
    ReaperVentuDeliveryProfile profile = base_profile(REAPER_VENTU_ASSET_LOOP);
    ReaperVentuAssetEvidence asset = base_asset();
    ReaperVentuPackEvidence pack;
    ReaperVentuPackReport report;

    asset.manifest_frames = 384001u;
    asset.reopened_file_frames = 384001u;
    asset.duration_seconds = 384001.0 / 48000.0;
    asset.tempo_milli_bpm = 120000u;
    asset.time_signature_numerator = 4u;
    asset.time_signature_denominator = 4u;
    asset.bar_count = 4u;
    asset.loop_grid_metadata_verified = true;
    pack = base_pack(&asset, 1u);
    assert(reaper_ventu_validate_pack(&profile, &pack, &report));
    assert(report.result == REAPER_VENTU_RESULT_PASS);

    asset.manifest_frames = 384002u;
    asset.reopened_file_frames = 384002u;
    asset.duration_seconds = 384002.0 / 48000.0;
    pack = base_pack(&asset, 1u);
    assert(reaper_ventu_validate_pack(&profile, &pack, &report));
    assert(report.result == REAPER_VENTU_RESULT_FAIL);
    assert(report_has_issue(&report, REAPER_VENTU_ISSUE_LOOP_GRID_MISMATCH));
}

static void test_stem_bundle_alignment(void)
{
    ReaperVentuDeliveryProfile profile = base_profile(REAPER_VENTU_ASSET_STEM);
    ReaperVentuAssetEvidence stems[2] = {base_asset(), base_asset()};
    ReaperVentuPackEvidence pack;
    ReaperVentuPackReport report;

    stems[0].asset_id = "drums";
    stems[0].relative_path = "stems/drums.wav";
    stems[0].manifest_byte_size = 480044u;
    stems[0].reopened_file_byte_size = 480044u;
    stems[0].manifest_frames = 120000u;
    stems[0].reopened_file_frames = 120000u;
    stems[0].duration_seconds = 2.5;
    stems[1].asset_id = "bass";
    stems[1].relative_path = "stems/bass.wav";
    stems[1].manifest_byte_size = 480044u;
    stems[1].reopened_file_byte_size = 480044u;
    stems[1].manifest_frames = 120000u;
    stems[1].reopened_file_frames = 120000u;
    stems[1].duration_seconds = 2.5;
    pack = base_pack(stems, 2u);
    assert(reaper_ventu_validate_pack(&profile, &pack, &report));
    assert(report.result == REAPER_VENTU_RESULT_PASS);

    stems[1].start_frame = 1u;
    pack = base_pack(stems, 2u);
    assert(reaper_ventu_validate_pack(&profile, &pack, &report));
    assert(report.result == REAPER_VENTU_RESULT_FAIL);
    assert(report_has_issue(&report, REAPER_VENTU_ISSUE_STEM_ALIGNMENT_MISMATCH));
}

static void test_manual_review_is_required_for_export(void)
{
    ReaperVentuDeliveryProfile profile = base_profile(REAPER_VENTU_ASSET_ONE_SHOT);
    ReaperVentuAssetEvidence asset = base_asset();
    ReaperVentuPackEvidence pack = base_pack(&asset, 1u);
    ReaperVentuPackReport report;
    ReaperVentuHumanReview review = approved_review();

    asset.human_listening_review_approved = false;
    pack = base_pack(&asset, 1u);
    assert(reaper_ventu_validate_pack(&profile, &pack, &report));
    assert(report.result == REAPER_VENTU_RESULT_HOLD);
    assert(report_has_issue(&report, REAPER_VENTU_ISSUE_HUMAN_REVIEW_PENDING));
    assert(reaper_ventu_export_admission(&report, &review) == REAPER_VENTU_RESULT_HOLD);

    asset = base_asset();
    pack = base_pack(&asset, 1u);
    assert(reaper_ventu_validate_pack(&profile, &pack, &report));
    review.approved = false;
    assert(reaper_ventu_export_admission(&report, &review) == REAPER_VENTU_RESULT_HOLD);
    review = approved_review();
    review.timestamp_utc = "not-a-timestamp";
    assert(reaper_ventu_export_admission(&report, &review) == REAPER_VENTU_RESULT_HOLD);
}

static void test_manifest_and_duplicate_rejection(void)
{
    ReaperVentuDeliveryProfile profile = base_profile(REAPER_VENTU_ASSET_ONE_SHOT);
    ReaperVentuAssetEvidence assets[2] = {base_asset(), base_asset()};
    ReaperVentuPackEvidence pack;
    ReaperVentuPackReport report;

    pack = base_pack(assets, 2u);
    assert(reaper_ventu_validate_pack(&profile, &pack, &report));
    assert(report.result == REAPER_VENTU_RESULT_FAIL);
    assert(report_has_issue(&report, REAPER_VENTU_ISSUE_DUPLICATE_ASSET_ID));
    assert(report_has_issue(&report, REAPER_VENTU_ISSUE_DUPLICATE_PATH));

    assets[1].asset_id = "snare-001";
    assets[1].relative_path = "../outside/snare.wav";
    pack = base_pack(assets, 2u);
    assert(reaper_ventu_validate_pack(&profile, &pack, &report));
    assert(report.result == REAPER_VENTU_RESULT_FAIL);
    assert(report_has_issue(&report, REAPER_VENTU_ISSUE_INVALID_PATH));

    assets[1] = base_asset();
    assets[1].asset_id = "snare-001";
    assets[1].relative_path = "samples/snare.wav";
    pack = base_pack(assets, 2u);
    pack.reopened_manifest_sha256 = kHashA;
    assert(reaper_ventu_validate_pack(&profile, &pack, &report));
    assert(report.result == REAPER_VENTU_RESULT_FAIL);
    assert(report_has_issue(&report, REAPER_VENTU_ISSUE_FILE_HASH_MISMATCH));
}

int main(void)
{
    test_sha256_and_safe_paths();
    test_true_peak_qualification();
    test_loop_frame_math();
    test_clean_pack_passes_and_writes_receipt();
    test_policy_evidence_bridge_fails_closed();
    test_readback_hash_and_peak_fail_closed();
    test_rights_and_destination_rules();
    test_loop_grid_profile();
    test_stem_bundle_alignment();
    test_manual_review_is_required_for_export();
    test_manifest_and_duplicate_rejection();
    puts("Reaper Ventu delivery assurance tests: all checks passed");
    return 0;
}
