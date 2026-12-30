#include "reaper/ventu_delivery.h"

#include "reaper/sha256.h"

#include <ctype.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define REAPER_VENTU_MAX_ID_LENGTH 96u
#define REAPER_VENTU_MAX_TEXT_LENGTH 1024u
#define REAPER_VENTU_MIN_TRUE_PEAK_TESTS 9u

typedef struct {
    char *data;
    size_t capacity;
    size_t length;
    bool ok;
} JsonWriter;

static bool bounded_length(const char *value, size_t maximum, size_t *length)
{
    size_t index;
    if (value == NULL || length == NULL) return false;
    for (index = 0u; index <= maximum; ++index) {
        if (value[index] == '\0') {
            *length = index;
            return true;
        }
    }
    return false;
}

static bool valid_identifier(const char *value)
{
    size_t length = 0u;
    size_t index;
    if (!bounded_length(value, REAPER_VENTU_MAX_ID_LENGTH, &length) ||
        length == 0u || strcmp(value, ".") == 0 || strcmp(value, "..") == 0) {
        return false;
    }
    for (index = 0u; index < length; ++index) {
        const unsigned char ch = (unsigned char)value[index];
        if (!(isalnum(ch) || ch == '_' || ch == '-' || ch == '.')) return false;
    }
    return true;
}

static bool valid_text(const char *value, size_t maximum)
{
    size_t length = 0u;
    size_t index;
    if (!bounded_length(value, maximum, &length) || length == 0u) return false;
    for (index = 0u; index < length; ++index) {
        if ((unsigned char)value[index] < 0x20u) return false;
    }
    return true;
}

bool reaper_ventu_valid_sha256(const char *value)
{
    size_t index;
    size_t length = 0u;
    if (!bounded_length(value, REAPER_VENTU_SHA256_HEX_LENGTH, &length) ||
        length != REAPER_VENTU_SHA256_HEX_LENGTH) {
        return false;
    }
    for (index = 0u; index < length; ++index) {
        const unsigned char ch = (unsigned char)value[index];
        if (!((ch >= '0' && ch <= '9') ||
              (ch >= 'a' && ch <= 'f') ||
              (ch >= 'A' && ch <= 'F'))) {
            return false;
        }
    }
    return true;
}

bool reaper_ventu_sha256_buffer_matches(
    const void *bytes,
    size_t byte_count,
    const char *expected_sha256)
{
    char actual[65];
    if ((byte_count > 0u && bytes == NULL) ||
        !reaper_ventu_valid_sha256(expected_sha256) ||
        !reaper_sha256_buffer(bytes, byte_count, actual)) {
        return false;
    }
    return strcmp(actual, expected_sha256) == 0;
}

static bool digest_equal(const char *left, const char *right)
{
    size_t index;
    unsigned difference = 0u;
    if (!reaper_ventu_valid_sha256(left) || !reaper_ventu_valid_sha256(right)) {
        return false;
    }
    for (index = 0u; index < REAPER_VENTU_SHA256_HEX_LENGTH; ++index) {
        const unsigned char a = (unsigned char)tolower((unsigned char)left[index]);
        const unsigned char b = (unsigned char)tolower((unsigned char)right[index]);
        difference |= (unsigned)(a ^ b);
    }
    return difference == 0u;
}

bool reaper_ventu_valid_relative_path(const char *path)
{
    size_t length = 0u;
    size_t segment_start = 0u;
    size_t index;
    if (!bounded_length(path, 4096u, &length) || length == 0u) return false;
    if (path[0] == '/' || path[0] == '\\') return false;
    if (length >= 2u && isalpha((unsigned char)path[0]) && path[1] == ':') {
        return false;
    }
    for (index = 0u; index <= length; ++index) {
        const char ch = index == length ? '/' : path[index];
        if (ch == '\0' || (unsigned char)ch < 0x20u || ch == ':') return false;
        if (ch == '/' || ch == '\\') {
            const size_t segment_length = index - segment_start;
            if (segment_length == 0u) return false;
            if ((segment_length == 1u && path[segment_start] == '.') ||
                (segment_length == 2u && path[segment_start] == '.' &&
                 path[segment_start + 1u] == '.')) {
                return false;
            }
            segment_start = index + 1u;
        }
    }
    return true;
}

static bool supported_sample_rate(uint32_t rate)
{
    return rate == 44100u || rate == 48000u ||
           rate == 88200u || rate == 96000u;
}

static bool valid_profile(const ReaperVentuDeliveryProfile *profile)
{
    if (profile == NULL ||
        !valid_identifier(profile->profile_id) ||
        profile->schema_version != 1u ||
        (profile->asset_kind != REAPER_VENTU_ASSET_ONE_SHOT &&
         profile->asset_kind != REAPER_VENTU_ASSET_LOOP &&
         profile->asset_kind != REAPER_VENTU_ASSET_STEM) ||
        (profile->destination != REAPER_VENTU_DESTINATION_UNIVERSAL &&
         profile->destination != REAPER_VENTU_DESTINATION_SPLICE_SOUNDS) ||
        !supported_sample_rate(profile->required_sample_rate_hz) ||
        (profile->required_channels != 1u && profile->required_channels != 2u) ||
        profile->required_bit_depth != 24u ||
        profile->required_encoding != REAPER_VENTU_ENCODING_INTEGER_PCM ||
        !isfinite(profile->maximum_true_peak_dbtp) ||
        profile->maximum_true_peak_dbtp < -12.0 ||
        profile->maximum_true_peak_dbtp > -0.1 ||
        !isfinite(profile->maximum_absolute_dc_offset) ||
        profile->maximum_absolute_dc_offset <= 0.0 ||
        profile->maximum_absolute_dc_offset > 0.01 ||
        !profile->require_zero_clipped_samples ||
        !profile->require_manifest_readback ||
        !profile->require_sha256_match ||
        !profile->require_rights_for_redistribution ||
        !profile->require_derivative_rights ||
        !profile->require_human_review) {
        return false;
    }
    if (profile->asset_kind == REAPER_VENTU_ASSET_LOOP) {
        if (profile->loop_tempo_milli_bpm < 20000u ||
            profile->loop_tempo_milli_bpm > 300000u ||
            profile->loop_time_signature_numerator == 0u ||
            profile->loop_time_signature_numerator > 16u ||
            profile->loop_time_signature_denominator == 0u ||
            profile->loop_time_signature_denominator > 16u ||
            profile->loop_bar_count == 0u ||
            profile->loop_bar_count > 256u ||
            profile->loop_grid_tolerance_frames > 1u) {
            return false;
        }
    }
    return true;
}

bool reaper_ventu_qualify_true_peak(
    const ReaperVentuTruePeakAttestation *attestation)
{
    uint64_t effective_rate;
    if (attestation == NULL ||
        attestation->standard_id == NULL ||
        strcmp(attestation->standard_id, "ITU-R BS.1770-6 Annex 2") != 0 ||
        !valid_identifier(attestation->meter_build_id) ||
        !supported_sample_rate(attestation->source_sample_rate_hz) ||
        attestation->oversampling_ratio < 4u ||
        attestation->oversampling_ratio > 64u ||
        attestation->minimum_test_cases_total != REAPER_VENTU_MIN_TRUE_PEAK_TESTS ||
        attestation->minimum_test_cases_passed != attestation->minimum_test_cases_total ||
        !isfinite(attestation->minimum_test_error_db) ||
        !isfinite(attestation->maximum_test_error_db) ||
        attestation->minimum_test_error_db < -0.4 ||
        attestation->maximum_test_error_db > 0.2 ||
        attestation->minimum_test_error_db > attestation->maximum_test_error_db ||
        !attestation->uses_four_phase_fir ||
        !attestation->test_vectors_match_current_build) {
        return false;
    }
    effective_rate = (uint64_t)attestation->source_sample_rate_hz *
                     (uint64_t)attestation->oversampling_ratio;
    if (effective_rate < 192000u || effective_rate > UINT32_MAX ||
        attestation->oversampled_sample_rate_hz != (uint32_t)effective_rate) {
        return false;
    }
    return true;
}

static bool checked_multiply_u64(uint64_t left, uint64_t right, uint64_t *result)
{
    if (result == NULL || (right != 0u && left > UINT64_MAX / right)) return false;
    *result = left * right;
    return true;
}

bool reaper_ventu_calculate_loop_frames(
    uint32_t sample_rate_hz,
    uint32_t tempo_milli_bpm,
    uint16_t time_signature_numerator,
    uint16_t time_signature_denominator,
    uint16_t bar_count,
    uint64_t *expected_frames)
{
    uint64_t numerator;
    uint64_t denominator;
    uint64_t partial;
    if (expected_frames == NULL ||
        sample_rate_hz < 8000u || sample_rate_hz > 192000u ||
        tempo_milli_bpm < 20000u || tempo_milli_bpm > 300000u ||
        time_signature_numerator == 0u || time_signature_numerator > 16u ||
        time_signature_denominator == 0u || time_signature_denominator > 16u ||
        bar_count == 0u || bar_count > 256u) {
        return false;
    }

    if (!checked_multiply_u64(sample_rate_hz, UINT64_C(60000), &partial) ||
        !checked_multiply_u64(partial, time_signature_numerator, &partial) ||
        !checked_multiply_u64(partial, bar_count, &numerator) ||
        !checked_multiply_u64(tempo_milli_bpm, time_signature_denominator, &denominator) ||
        denominator == 0u) {
        return false;
    }

    *expected_frames = numerator / denominator;
    if ((numerator % denominator) >= (denominator + 1u) / 2u) {
        if (*expected_frames == UINT64_MAX) return false;
        ++(*expected_frames);
    }
    return true;
}

static void add_issue(
    ReaperVentuPackReport *report,
    ReaperVentuIssueCode code,
    size_t asset_index,
    bool hold
)
{
    if (report == NULL) return;
    if (hold) {
        if (report->hold_count < REAPER_VENTU_MAX_ISSUES) ++report->hold_count;
        if (report->result == REAPER_VENTU_RESULT_PASS) {
            report->result = REAPER_VENTU_RESULT_HOLD;
        }
    } else {
        if (report->error_count < REAPER_VENTU_MAX_ISSUES) ++report->error_count;
        report->result = REAPER_VENTU_RESULT_FAIL;
    }
    if (report->issue_count < REAPER_VENTU_MAX_ISSUES) {
        report->issues[report->issue_count].code = code;
        report->issues[report->issue_count].asset_index = asset_index;
        ++report->issue_count;
    }
}

static bool asset_id_valid(const ReaperVentuAssetEvidence *asset)
{
    return asset != NULL && valid_identifier(asset->asset_id);
}

static bool asset_matches_profile(
    const ReaperVentuDeliveryProfile *profile,
    const ReaperVentuAssetEvidence *asset,
    size_t asset_index,
    ReaperVentuPackReport *report
)
{
    bool okay = true;
    if (!asset_id_valid(asset) || !reaper_ventu_valid_relative_path(asset->relative_path)) {
        add_issue(report, REAPER_VENTU_ISSUE_INVALID_PATH, asset_index, false);
        return false;
    }
    if (!valid_identifier(asset->render_id)) {
        add_issue(report, REAPER_VENTU_ISSUE_METADATA_MISMATCH, asset_index, false);
        okay = false;
    }
    if (!asset->wav_file_reopened) {
        add_issue(report, REAPER_VENTU_ISSUE_FILE_NOT_REOPENED, asset_index, true);
        okay = false;
    }
    if (asset->manifest_byte_size == 0u ||
        asset->reopened_file_byte_size != asset->manifest_byte_size ||
        asset->manifest_frames == 0u ||
        asset->reopened_file_frames != asset->manifest_frames) {
        add_issue(report, REAPER_VENTU_ISSUE_FILE_SIZE_MISMATCH, asset_index, false);
        okay = false;
    }
    if (!digest_equal(asset->manifest_sha256, asset->reopened_file_sha256)) {
        add_issue(report, REAPER_VENTU_ISSUE_FILE_HASH_MISMATCH, asset_index, false);
        okay = false;
    }
    if (!asset->decoded_metadata_matches_manifest) {
        add_issue(report, REAPER_VENTU_ISSUE_METADATA_MISMATCH, asset_index, false);
        okay = false;
    }
    if (asset->sample_rate_hz != profile->required_sample_rate_hz ||
        asset->channels != profile->required_channels ||
        asset->bit_depth != profile->required_bit_depth ||
        asset->encoding != profile->required_encoding) {
        add_issue(report, REAPER_VENTU_ISSUE_FORMAT_MISMATCH, asset_index, false);
        okay = false;
    }
    if (asset->digital_silence || asset->reopened_file_frames == 0u) {
        add_issue(report, REAPER_VENTU_ISSUE_EMPTY_OR_SILENT, asset_index, false);
        okay = false;
    }
    if (profile->require_zero_clipped_samples && asset->clipped_sample_count != 0u) {
        add_issue(report, REAPER_VENTU_ISSUE_CLIPPING, asset_index, false);
        okay = false;
    }
    if (!isfinite(asset->absolute_dc_offset) ||
        asset->absolute_dc_offset > profile->maximum_absolute_dc_offset) {
        add_issue(report, REAPER_VENTU_ISSUE_DC_OFFSET, asset_index, false);
        okay = false;
    }
    if (!isfinite(asset->sample_peak_dbfs) || asset->sample_peak_dbfs > 0.0) {
        add_issue(report, REAPER_VENTU_ISSUE_CLIPPING, asset_index, false);
        okay = false;
    }
    if (!isfinite(asset->rms_dbfs) || asset->rms_dbfs < -160.0 ||
        asset->rms_dbfs > 0.0 || !isfinite(asset->duration_seconds) ||
        asset->duration_seconds <= 0.0 || asset->sample_rate_hz == 0u ||
        fabs(asset->duration_seconds -
             ((double)asset->reopened_file_frames / (double)asset->sample_rate_hz)) >
             (1.0 / (double)asset->sample_rate_hz)) {
        add_issue(report, REAPER_VENTU_ISSUE_METADATA_MISMATCH, asset_index, false);
        okay = false;
    }
    if (asset->integrated_lufs_available &&
        (!isfinite(asset->integrated_lufs) ||
         asset->integrated_lufs < -120.0 || asset->integrated_lufs > 24.0)) {
        add_issue(report, REAPER_VENTU_ISSUE_METADATA_MISMATCH, asset_index, false);
        okay = false;
    }
    if (!reaper_ventu_qualify_true_peak(&asset->true_peak_attestation) ||
        asset->true_peak_attestation.source_sample_rate_hz != asset->sample_rate_hz ||
        !isfinite(asset->true_peak_dbtp)) {
        add_issue(report, REAPER_VENTU_ISSUE_TRUE_PEAK_UNQUALIFIED, asset_index, true);
        okay = false;
    } else if (asset->true_peak_dbtp > profile->maximum_true_peak_dbtp) {
        add_issue(report, REAPER_VENTU_ISSUE_TRUE_PEAK_OVER_CEILING, asset_index, false);
        okay = false;
    }

    if (profile->require_rights_for_redistribution &&
        !asset->redistribution_allowed) {
        add_issue(report, REAPER_VENTU_ISSUE_RIGHTS_NOT_CLEARED, asset_index, false);
        okay = false;
    }
    if (profile->require_derivative_rights && !asset->derivatives_allowed) {
        add_issue(report, REAPER_VENTU_ISSUE_RIGHTS_NOT_CLEARED, asset_index, false);
        okay = false;
    }
    if (asset->rights_status != REAPER_VENTU_RIGHTS_ORIGINAL &&
        asset->rights_status != REAPER_VENTU_RIGHTS_LICENSED &&
        asset->rights_status != REAPER_VENTU_RIGHTS_PUBLIC_DOMAIN) {
        add_issue(report, REAPER_VENTU_ISSUE_RIGHTS_NOT_CLEARED, asset_index, false);
        okay = false;
    }
    if (asset->provenance == REAPER_VENTU_PROVENANCE_UNKNOWN ||
        asset->provenance < REAPER_VENTU_PROVENANCE_HUMAN_RECORDED ||
        asset->provenance > REAPER_VENTU_PROVENANCE_UNKNOWN) {
        add_issue(report, REAPER_VENTU_ISSUE_PROVENANCE_UNKNOWN, asset_index, false);
        okay = false;
    }
    if (profile->destination == REAPER_VENTU_DESTINATION_SPLICE_SOUNDS &&
        (asset->generative_ai_content ||
         asset->provenance == REAPER_VENTU_PROVENANCE_AI_GENERATED)) {
        add_issue(report, REAPER_VENTU_ISSUE_SPLICE_AI_POLICY, asset_index, false);
        okay = false;
    }

    if (profile->asset_kind == REAPER_VENTU_ASSET_LOOP) {
        uint64_t expected_frames = 0u;
        uint64_t difference;
        if (!asset->loop_grid_metadata_verified ||
            asset->tempo_milli_bpm == 0u ||
            asset->time_signature_numerator == 0u ||
            asset->time_signature_denominator == 0u ||
            asset->bar_count == 0u) {
            add_issue(report, REAPER_VENTU_ISSUE_LOOP_METADATA_MISSING, asset_index, false);
            okay = false;
        } else if (asset->tempo_milli_bpm != profile->loop_tempo_milli_bpm ||
                   asset->time_signature_numerator != profile->loop_time_signature_numerator ||
                   asset->time_signature_denominator != profile->loop_time_signature_denominator ||
                   asset->bar_count != profile->loop_bar_count ||
                   !reaper_ventu_calculate_loop_frames(
                       asset->sample_rate_hz, asset->tempo_milli_bpm,
                       asset->time_signature_numerator,
                       asset->time_signature_denominator,
                       asset->bar_count, &expected_frames)) {
            add_issue(report, REAPER_VENTU_ISSUE_LOOP_METADATA_MISSING, asset_index, false);
            okay = false;
        } else {
            difference = expected_frames > asset->reopened_file_frames
                ? expected_frames - asset->reopened_file_frames
                : asset->reopened_file_frames - expected_frames;
            if (difference > profile->loop_grid_tolerance_frames) {
                add_issue(report, REAPER_VENTU_ISSUE_LOOP_GRID_MISMATCH, asset_index, false);
                okay = false;
            }
        }
    }

    if (profile->asset_kind == REAPER_VENTU_ASSET_STEM &&
        !asset->relative_stem_balance_preserved) {
        add_issue(report, REAPER_VENTU_ISSUE_STEM_BALANCE_NOT_PRESERVED, asset_index, false);
        okay = false;
    }

    if (profile->require_mono_compatibility_review &&
        asset->channels == 2u) {
        if (!asset->stereo_correlation_available ||
            !asset->mono_fold_down_available) {
            add_issue(report, REAPER_VENTU_ISSUE_MONO_COMPATIBILITY_REVIEW, asset_index, true);
            okay = false;
        } else if (asset->mono_fold_down_rms_ratio < 0.25 &&
                   !asset->mono_compatibility_review_approved) {
            add_issue(report, REAPER_VENTU_ISSUE_MONO_COMPATIBILITY_REVIEW, asset_index, true);
            okay = false;
        }
    }

    if (profile->require_human_review &&
        !asset->human_listening_review_approved) {
        add_issue(report, REAPER_VENTU_ISSUE_HUMAN_REVIEW_PENDING, asset_index, true);
        okay = false;
    }
    return okay;
}

static bool pack_level_valid(
    const ReaperVentuDeliveryProfile *profile,
    const ReaperVentuPackEvidence *pack,
    ReaperVentuPackReport *report
)
{
    size_t index;
    size_t prior;
    bool okay = true;
    if (pack == NULL || report == NULL ||
        !valid_identifier(pack->pack_id) ||
        !valid_text(pack->title, REAPER_VENTU_MAX_TEXT_LENGTH) ||
        !valid_identifier(pack->creator) ||
        !valid_identifier(pack->version) ||
        !valid_identifier(pack->render_id) ||
        !reaper_ventu_valid_sha256(pack->manifest_sha256) ||
        !reaper_ventu_valid_sha256(pack->reopened_manifest_sha256) ||
        !pack->manifest_reopened ||
        !pack->manifest_schema_valid ||
        !pack->manifest_paths_contained ||
        pack->asset_count == 0u ||
        pack->assets == NULL) {
        add_issue(report, REAPER_VENTU_ISSUE_INVALID_MANIFEST, SIZE_MAX, false);
        return false;
    }
    if (pack->asset_count > REAPER_VENTU_MAX_PACK_ASSETS) {
        add_issue(report, REAPER_VENTU_ISSUE_TOO_MANY_ASSETS, SIZE_MAX, false);
        return false;
    }
    if (pack->declared_asset_count != (uint64_t)pack->asset_count) {
        add_issue(report, REAPER_VENTU_ISSUE_INVALID_MANIFEST, SIZE_MAX, false);
        okay = false;
    }
    if (!digest_equal(pack->manifest_sha256, pack->reopened_manifest_sha256)) {
        add_issue(report, REAPER_VENTU_ISSUE_FILE_HASH_MISMATCH, SIZE_MAX, false);
        okay = false;
    }

    for (index = 0u; index < pack->asset_count; ++index) {
        const ReaperVentuAssetEvidence *asset = &pack->assets[index];
        if (!asset_id_valid(asset) ||
            !reaper_ventu_valid_relative_path(asset->relative_path) ||
            !valid_identifier(asset->render_id)) {
            add_issue(report, REAPER_VENTU_ISSUE_INVALID_PATH, index, false);
            okay = false;
            continue;
        }
        if (strcmp(asset->render_id, pack->render_id) != 0 ||
            asset->project_seed != pack->project_seed) {
            add_issue(report, REAPER_VENTU_ISSUE_METADATA_MISMATCH, index, false);
            okay = false;
        }
        for (prior = 0u; prior < index; ++prior) {
            if (pack->assets[prior].asset_id != NULL &&
                strcmp(asset->asset_id, pack->assets[prior].asset_id) == 0) {
                add_issue(report, REAPER_VENTU_ISSUE_DUPLICATE_ASSET_ID, index, false);
                okay = false;
                break;
            }
        }
        for (prior = 0u; prior < index; ++prior) {
            if (pack->assets[prior].relative_path != NULL &&
                strcmp(asset->relative_path, pack->assets[prior].relative_path) == 0) {
                add_issue(report, REAPER_VENTU_ISSUE_DUPLICATE_PATH, index, false);
                okay = false;
                break;
            }
        }
    }

    if (profile->asset_kind == REAPER_VENTU_ASSET_STEM && pack->asset_count > 1u) {
        const ReaperVentuAssetEvidence *reference = &pack->assets[0];
        for (index = 1u; index < pack->asset_count; ++index) {
            const ReaperVentuAssetEvidence *asset = &pack->assets[index];
            if (asset->sample_rate_hz != reference->sample_rate_hz ||
                asset->channels != reference->channels ||
                asset->bit_depth != reference->bit_depth ||
                asset->encoding != reference->encoding ||
                asset->reopened_file_frames != reference->reopened_file_frames ||
                asset->start_frame != reference->start_frame ||
                asset->project_seed != reference->project_seed ||
                strcmp(asset->render_id, reference->render_id) != 0) {
                add_issue(report, REAPER_VENTU_ISSUE_STEM_ALIGNMENT_MISMATCH, index, false);
                okay = false;
            }
        }
    }
    return okay;
}

bool reaper_ventu_validate_pack(
    const ReaperVentuDeliveryProfile *profile,
    const ReaperVentuPackEvidence *pack,
    ReaperVentuPackReport *report)
{
    size_t index;
    bool pack_okay;
    if (report == NULL) return false;
    memset(report, 0, sizeof *report);
    report->result = REAPER_VENTU_RESULT_PASS;

    if (!valid_profile(profile)) {
        add_issue(report, REAPER_VENTU_ISSUE_INVALID_PROFILE, SIZE_MAX, false);
        return false;
    }
    pack_okay = pack_level_valid(profile, pack, report);
    if (pack == NULL || pack->assets == NULL ||
        pack->asset_count > REAPER_VENTU_MAX_PACK_ASSETS) {
        report->result = REAPER_VENTU_RESULT_FAIL;
        return false;
    }

    for (index = 0u; index < pack->asset_count; ++index) {
        ++report->assets_checked;
        if (asset_matches_profile(profile, &pack->assets[index], index, report)) {
            ++report->assets_passed;
        }
    }
    if (!pack_okay && report->result == REAPER_VENTU_RESULT_PASS) {
        report->result = REAPER_VENTU_RESULT_FAIL;
    }
    return true;
}

static bool valid_utc_timestamp(const char *timestamp)
{
    static const size_t expected_length = 20u;
    static const size_t digit_positions[] = {
        0u, 1u, 2u, 3u, 5u, 6u, 8u, 9u, 11u, 12u,
        14u, 15u, 17u, 18u
    };
    size_t length = 0u;
    size_t index;
    if (!bounded_length(timestamp, expected_length, &length) ||
        length != expected_length ||
        timestamp[4] != '-' || timestamp[7] != '-' ||
        timestamp[10] != 'T' || timestamp[13] != ':' ||
        timestamp[16] != ':' || timestamp[19] != 'Z') {
        return false;
    }
    for (index = 0u; index < sizeof digit_positions / sizeof digit_positions[0]; ++index) {
        if (!isdigit((unsigned char)timestamp[digit_positions[index]])) return false;
    }
    return true;
}

static bool valid_review(const ReaperVentuHumanReview *review)
{
    return review != NULL && review->approved &&
           valid_identifier(review->reviewer_id) &&
           valid_utc_timestamp(review->timestamp_utc);
}

bool reaper_ventu_build_policy_evidence(
    const ReaperVentuDeliveryProfile *profile,
    const ReaperVentuPackEvidence *pack,
    const ReaperVentuPackReport *report,
    const ReaperVentuHumanReview *review,
    bool receipt_persisted,
    bool receipt_readback_valid,
    ReaperVentuPolicyEvidence *evidence)
{
    size_t index;
    ReaperVentuPackReport verified_report;
    bool report_matches = true;
    bool wav_readback = true;
    bool file_hashes = true;
    bool true_peak = true;
    bool format_metadata = true;
    bool structure = true;
    bool rights = true;
    bool human_review = true;

    if (evidence == NULL) return false;
    memset(evidence, 0, sizeof *evidence);
    evidence->result = REAPER_VENTU_RESULT_FAIL;

    if (!valid_profile(profile) || pack == NULL || report == NULL ||
        pack->assets == NULL || pack->asset_count == 0u ||
        pack->asset_count > REAPER_VENTU_MAX_PACK_ASSETS ||
        !reaper_ventu_validate_pack(profile, pack, &verified_report)) {
        return false;
    }

    report_matches =
        report->result == verified_report.result &&
        report->issue_count == verified_report.issue_count &&
        report->error_count == verified_report.error_count &&
        report->hold_count == verified_report.hold_count &&
        report->assets_checked == verified_report.assets_checked &&
        report->assets_passed == verified_report.assets_passed;
    if (report_matches) {
        for (index = 0u; index < verified_report.issue_count; ++index) {
            if (report->issues[index].code != verified_report.issues[index].code ||
                report->issues[index].asset_index != verified_report.issues[index].asset_index) {
                report_matches = false;
                break;
            }
        }
    }

    evidence->assets_checked = verified_report.assets_checked;
    evidence->error_count = verified_report.error_count;
    evidence->hold_count = verified_report.hold_count;

    evidence->wav_readback_complete = pack->manifest_reopened;
    evidence->manifest_sha256_valid =
        pack->manifest_reopened &&
        pack->manifest_schema_valid &&
        pack->manifest_paths_contained &&
        digest_equal(pack->manifest_sha256, pack->reopened_manifest_sha256);
    evidence->all_asset_sha256_valid = true;
    evidence->all_true_peak_qualified = true;
    evidence->format_and_metadata_match = true;
    evidence->kind_specific_structure_valid = true;
    evidence->rights_and_destination_valid = true;
    evidence->human_review_complete = valid_review(review);
    evidence->receipt_persisted = receipt_persisted;
    evidence->receipt_readback_valid = receipt_readback_valid;

    for (index = 0u; index < pack->asset_count; ++index) {
        const ReaperVentuAssetEvidence *asset = &pack->assets[index];
        bool asset_peak_valid;
        bool asset_format_valid;
        bool asset_rights_valid;
        bool asset_structure_valid = true;

        if (!asset->wav_file_reopened) wav_readback = false;
        if (!digest_equal(asset->manifest_sha256, asset->reopened_file_sha256)) {
            file_hashes = false;
        }
        asset_peak_valid =
            reaper_ventu_qualify_true_peak(&asset->true_peak_attestation) &&
            asset->true_peak_attestation.source_sample_rate_hz == asset->sample_rate_hz &&
            isfinite(asset->true_peak_dbtp);
        if (!asset_peak_valid) true_peak = false;

        asset_format_valid =
            asset->wav_file_reopened &&
            asset->manifest_byte_size == asset->reopened_file_byte_size &&
            asset->manifest_frames == asset->reopened_file_frames &&
            asset->decoded_metadata_matches_manifest &&
            asset->sample_rate_hz == profile->required_sample_rate_hz &&
            asset->channels == profile->required_channels &&
            asset->bit_depth == profile->required_bit_depth &&
            asset->encoding == profile->required_encoding;
        if (!asset_format_valid) format_metadata = false;

        asset_rights_valid =
            asset->redistribution_allowed &&
            asset->derivatives_allowed &&
            (asset->rights_status == REAPER_VENTU_RIGHTS_ORIGINAL ||
             asset->rights_status == REAPER_VENTU_RIGHTS_LICENSED ||
             asset->rights_status == REAPER_VENTU_RIGHTS_PUBLIC_DOMAIN) &&
            asset->provenance != REAPER_VENTU_PROVENANCE_UNKNOWN &&
            asset->provenance >= REAPER_VENTU_PROVENANCE_HUMAN_RECORDED &&
            asset->provenance <= REAPER_VENTU_PROVENANCE_UNKNOWN &&
            !(profile->destination == REAPER_VENTU_DESTINATION_SPLICE_SOUNDS &&
              (asset->generative_ai_content ||
               asset->provenance == REAPER_VENTU_PROVENANCE_AI_GENERATED));
        if (!asset_rights_valid) rights = false;

        if (profile->asset_kind == REAPER_VENTU_ASSET_LOOP) {
            uint64_t expected_frames = 0u;
            uint64_t frame_delta;
            asset_structure_valid =
                asset->loop_grid_metadata_verified &&
                asset->tempo_milli_bpm == profile->loop_tempo_milli_bpm &&
                asset->time_signature_numerator == profile->loop_time_signature_numerator &&
                asset->time_signature_denominator == profile->loop_time_signature_denominator &&
                asset->bar_count == profile->loop_bar_count &&
                reaper_ventu_calculate_loop_frames(
                    asset->sample_rate_hz, asset->tempo_milli_bpm,
                    asset->time_signature_numerator,
                    asset->time_signature_denominator,
                    asset->bar_count, &expected_frames);
            if (asset_structure_valid) {
                frame_delta = expected_frames > asset->reopened_file_frames
                    ? expected_frames - asset->reopened_file_frames
                    : asset->reopened_file_frames - expected_frames;
                asset_structure_valid = frame_delta <= profile->loop_grid_tolerance_frames;
            }
        } else if (profile->asset_kind == REAPER_VENTU_ASSET_STEM) {
            const ReaperVentuAssetEvidence *reference = &pack->assets[0];
            asset_structure_valid =
                asset->relative_stem_balance_preserved &&
                asset->sample_rate_hz == reference->sample_rate_hz &&
                asset->channels == reference->channels &&
                asset->bit_depth == reference->bit_depth &&
                asset->encoding == reference->encoding &&
                asset->reopened_file_frames == reference->reopened_file_frames &&
                asset->start_frame == reference->start_frame &&
                asset->project_seed == reference->project_seed &&
                asset->render_id != NULL && reference->render_id != NULL &&
                strcmp(asset->render_id, reference->render_id) == 0;
        }
        if (!asset_structure_valid) structure = false;
        if (asset->human_listening_review_approved != true) human_review = false;
    }

    evidence->wav_readback_complete = evidence->wav_readback_complete && wav_readback;
    evidence->all_asset_sha256_valid = file_hashes;
    evidence->all_true_peak_qualified = true_peak;
    evidence->format_and_metadata_match = format_metadata;
    evidence->kind_specific_structure_valid = structure;
    evidence->rights_and_destination_valid = rights;
    evidence->human_review_complete = evidence->human_review_complete && human_review;

    if (!report_matches ||
        verified_report.result == REAPER_VENTU_RESULT_FAIL ||
        verified_report.error_count > 0u ||
        verified_report.assets_checked != pack->asset_count ||
        !evidence->manifest_sha256_valid ||
        !evidence->all_asset_sha256_valid ||
        !evidence->format_and_metadata_match ||
        !evidence->kind_specific_structure_valid ||
        !evidence->rights_and_destination_valid) {
        evidence->result = REAPER_VENTU_RESULT_FAIL;
    } else if (verified_report.result == REAPER_VENTU_RESULT_HOLD ||
               verified_report.hold_count > 0u ||
               !evidence->wav_readback_complete ||
               !evidence->all_true_peak_qualified ||
               !evidence->human_review_complete ||
               !evidence->receipt_persisted ||
               !evidence->receipt_readback_valid) {
        evidence->result = REAPER_VENTU_RESULT_HOLD;
    } else {
        evidence->result = REAPER_VENTU_RESULT_PASS;
    }
    return true;
}

ReaperVentuResult reaper_ventu_export_admission(
    const ReaperVentuPackReport *report,
    const ReaperVentuHumanReview *review)
{
    if (report == NULL || report->result == REAPER_VENTU_RESULT_FAIL) {
        return REAPER_VENTU_RESULT_FAIL;
    }
    if (report->result != REAPER_VENTU_RESULT_PASS || !valid_review(review)) {
        return REAPER_VENTU_RESULT_HOLD;
    }
    return REAPER_VENTU_RESULT_PASS;
}

const char *reaper_ventu_result_name(ReaperVentuResult result)
{
    switch (result) {
    case REAPER_VENTU_RESULT_PASS: return "PASS";
    case REAPER_VENTU_RESULT_HOLD: return "HOLD";
    case REAPER_VENTU_RESULT_FAIL: return "FAIL";
    default: return "INVALID";
    }
}

const char *reaper_ventu_issue_name(ReaperVentuIssueCode code)
{
    switch (code) {
    case REAPER_VENTU_ISSUE_NONE: return "none";
    case REAPER_VENTU_ISSUE_INVALID_PROFILE: return "invalid_profile";
    case REAPER_VENTU_ISSUE_INVALID_MANIFEST: return "invalid_manifest";
    case REAPER_VENTU_ISSUE_TOO_MANY_ASSETS: return "too_many_assets";
    case REAPER_VENTU_ISSUE_INVALID_PATH: return "invalid_path";
    case REAPER_VENTU_ISSUE_DUPLICATE_ASSET_ID: return "duplicate_asset_id";
    case REAPER_VENTU_ISSUE_DUPLICATE_PATH: return "duplicate_path";
    case REAPER_VENTU_ISSUE_FILE_NOT_REOPENED: return "exported_wav_not_reopened";
    case REAPER_VENTU_ISSUE_FILE_SIZE_MISMATCH: return "file_size_or_frames_mismatch";
    case REAPER_VENTU_ISSUE_FILE_HASH_MISMATCH: return "sha256_mismatch";
    case REAPER_VENTU_ISSUE_FORMAT_MISMATCH: return "audio_format_mismatch";
    case REAPER_VENTU_ISSUE_METADATA_MISMATCH: return "manifest_metadata_mismatch";
    case REAPER_VENTU_ISSUE_EMPTY_OR_SILENT: return "empty_or_silent_audio";
    case REAPER_VENTU_ISSUE_CLIPPING: return "clipped_samples";
    case REAPER_VENTU_ISSUE_DC_OFFSET: return "dc_offset_out_of_profile";
    case REAPER_VENTU_ISSUE_TRUE_PEAK_UNQUALIFIED: return "true_peak_meter_unqualified";
    case REAPER_VENTU_ISSUE_TRUE_PEAK_OVER_CEILING: return "true_peak_over_ceiling";
    case REAPER_VENTU_ISSUE_RIGHTS_NOT_CLEARED: return "rights_not_cleared";
    case REAPER_VENTU_ISSUE_PROVENANCE_UNKNOWN: return "provenance_unknown";
    case REAPER_VENTU_ISSUE_SPLICE_AI_POLICY: return "splice_ai_origin_not_allowed";
    case REAPER_VENTU_ISSUE_LOOP_METADATA_MISSING: return "loop_metadata_missing";
    case REAPER_VENTU_ISSUE_LOOP_GRID_MISMATCH: return "loop_grid_mismatch";
    case REAPER_VENTU_ISSUE_STEM_ALIGNMENT_MISMATCH: return "stem_alignment_mismatch";
    case REAPER_VENTU_ISSUE_STEM_BALANCE_NOT_PRESERVED: return "relative_stem_balance_not_preserved";
    case REAPER_VENTU_ISSUE_MONO_COMPATIBILITY_REVIEW: return "mono_compatibility_review_required";
    case REAPER_VENTU_ISSUE_HUMAN_REVIEW_PENDING: return "human_listening_review_pending";
    case REAPER_VENTU_ISSUE_REVIEW_IDENTITY_MISSING: return "review_identity_missing";
    case REAPER_VENTU_ISSUE_REVIEW_TIMESTAMP_INVALID: return "review_timestamp_invalid";
    case REAPER_VENTU_ISSUE_RECEIPT_BUFFER_TOO_SMALL: return "receipt_buffer_too_small";
    default: return "unknown_issue";
    }
}

static void writer_append(JsonWriter *writer, const char *value)
{
    size_t length;
    if (writer == NULL || !writer->ok || value == NULL) return;
    length = strlen(value);
    if (length > writer->capacity - writer->length) {
        writer->ok = false;
        return;
    }
    memcpy(writer->data + writer->length, value, length);
    writer->length += length;
}

static void writer_format(JsonWriter *writer, const char *format, ...)
{
    va_list args;
    va_list copy;
    int required;
    if (writer == NULL || !writer->ok || format == NULL) return;
    va_start(args, format);
    va_copy(copy, args);
    required = vsnprintf(NULL, 0u, format, copy);
    va_end(copy);
    if (required < 0 || (size_t)required >= writer->capacity - writer->length) {
        writer->ok = false;
        va_end(args);
        return;
    }
    (void)vsnprintf(writer->data + writer->length,
                    writer->capacity - writer->length,
                    format, args);
    writer->length += (size_t)required;
    va_end(args);
}

static void writer_json_string(JsonWriter *writer, const char *value)
{
    size_t length = 0u;
    size_t index;
    if (value == NULL) {
        writer_append(writer, "null");
        return;
    }
    if (!bounded_length(value, REAPER_VENTU_MAX_TEXT_LENGTH, &length)) {
        writer->ok = false;
        return;
    }
    writer_append(writer, "\"");
    for (index = 0u; index < length && writer->ok; ++index) {
        const unsigned char ch = (unsigned char)value[index];
        switch (ch) {
        case '"': writer_append(writer, "\\\""); break;
        case '\\': writer_append(writer, "\\\\"); break;
        case '\b': writer_append(writer, "\\b"); break;
        case '\f': writer_append(writer, "\\f"); break;
        case '\n': writer_append(writer, "\\n"); break;
        case '\r': writer_append(writer, "\\r"); break;
        case '\t': writer_append(writer, "\\t"); break;
        default:
            if (ch < 0x20u) {
                writer_format(writer, "\\u%04x", (unsigned)ch);
            } else {
                char byte[2] = {(char)ch, '\0'};
                writer_append(writer, byte);
            }
            break;
        }
    }
    writer_append(writer, "\"");
}

static const char *rights_name(ReaperVentuRightsStatus status)
{
    switch (status) {
    case REAPER_VENTU_RIGHTS_ORIGINAL: return "original";
    case REAPER_VENTU_RIGHTS_LICENSED: return "licensed";
    case REAPER_VENTU_RIGHTS_PUBLIC_DOMAIN: return "public_domain";
    case REAPER_VENTU_RIGHTS_UNKNOWN: return "unknown";
    case REAPER_VENTU_RIGHTS_RESTRICTED: return "restricted";
    default: return "invalid";
    }
}

static const char *provenance_name(ReaperVentuProvenance provenance)
{
    switch (provenance) {
    case REAPER_VENTU_PROVENANCE_HUMAN_RECORDED: return "human_recorded";
    case REAPER_VENTU_PROVENANCE_PROCEDURAL: return "procedural";
    case REAPER_VENTU_PROVENANCE_LICENSED_SAMPLE: return "licensed_sample";
    case REAPER_VENTU_PROVENANCE_AI_GENERATED: return "ai_generated";
    case REAPER_VENTU_PROVENANCE_UNKNOWN: return "unknown";
    default: return "invalid";
    }
}

static const char *destination_name(ReaperVentuDestination destination)
{
    return destination == REAPER_VENTU_DESTINATION_SPLICE_SOUNDS
        ? "splice_sounds" : "universal";
}

bool reaper_ventu_write_receipt_json(
    const ReaperVentuDeliveryProfile *profile,
    const ReaperVentuPackEvidence *pack,
    const ReaperVentuPackReport *report,
    const ReaperVentuHumanReview *review,
    const ReaperVentuReceiptMetadata *metadata,
    char *output,
    size_t output_capacity,
    size_t *written)
{
    JsonWriter writer;
    ReaperVentuResult final_result;
    size_t index;
    if (written != NULL) *written = 0u;
    if (!valid_profile(profile) || pack == NULL || report == NULL ||
        metadata == NULL || output == NULL || output_capacity == 0u ||
        !valid_identifier(pack->pack_id) ||
        !valid_identifier(metadata->policy_version)) {
        return false;
    }

    writer.data = output;
    writer.capacity = output_capacity;
    writer.length = 0u;
    writer.ok = true;
    final_result = reaper_ventu_export_admission(report, review);

    writer_append(&writer, "{\"schema\":\"ventusample.quality-receipt.v1\",");
    writer_format(&writer, "\"version\":1,\"standard_year\":2026,\"result\":\"%s\",",
                  reaper_ventu_result_name(final_result));
    writer_append(&writer, "\"standard\":\"ventusample.industry-delivery-standard.v1\",");
    writer_append(&writer, "\"true_peak_standard\":\"ITU-R BS.1770-6 Annex 2\",");
    writer_append(&writer, "\"profile\":{");
    writer_append(&writer, "\"id\":");
    writer_json_string(&writer, profile->profile_id);
    writer_format(&writer,
        ",\"asset_kind\":%u,\"destination\":\"%s\",\"sample_rate_hz\":%u,"
        "\"channels\":%u,\"bit_depth\":%u,\"encoding\":%u,"
        "\"maximum_true_peak_dbtp\":%.6f,\"maximum_absolute_dc_offset\":%.9f},",
        (unsigned)profile->asset_kind, destination_name(profile->destination),
        profile->required_sample_rate_hz, (unsigned)profile->required_channels,
        (unsigned)profile->required_bit_depth, (unsigned)profile->required_encoding,
        profile->maximum_true_peak_dbtp, profile->maximum_absolute_dc_offset);

    writer_append(&writer, "\"pack\":{");
    writer_append(&writer, "\"pack_id\":");
    writer_json_string(&writer, pack->pack_id);
    writer_append(&writer, ",\"title\":");
    writer_json_string(&writer, pack->title);
    writer_append(&writer, ",\"creator\":");
    writer_json_string(&writer, pack->creator);
    writer_append(&writer, ",\"version\":");
    writer_json_string(&writer, pack->version);
    writer_append(&writer, ",\"render_id\":");
    writer_json_string(&writer, pack->render_id);
    writer_format(&writer, ",\"project_seed\":%llu,\"manifest_sha256\":",
                  (unsigned long long)pack->project_seed);
    writer_json_string(&writer, pack->manifest_sha256);
    writer_format(&writer, ",\"asset_count\":%zu},", pack->asset_count);

    writer_append(&writer, "\"toolchain\":{");
    writer_append(&writer, "\"application_version\":");
    writer_json_string(&writer, metadata->application_version);
    writer_append(&writer, ",\"renderer_version\":");
    writer_json_string(&writer, metadata->renderer_version);
    writer_append(&writer, ",\"resampler_version\":");
    writer_json_string(&writer, metadata->resampler_version);
    writer_append(&writer, ",\"policy_version\":");
    writer_json_string(&writer, metadata->policy_version);
    writer_append(&writer, ",\"receipt_id\":");
    writer_json_string(&writer, metadata->receipt_id);
    writer_append(&writer, "},\"human_review\":{");
    writer_format(&writer, "\"approved\":%s,\"reviewer_id\":",
                  valid_review(review) ? "true" : "false");
    writer_json_string(&writer, review != NULL ? review->reviewer_id : NULL);
    writer_append(&writer, ",\"timestamp_utc\":");
    writer_json_string(&writer, review != NULL ? review->timestamp_utc : NULL);
    writer_append(&writer, "},");
    writer_format(&writer,
        "\"summary\":{\"assets_checked\":%zu,\"assets_passed\":%zu,"
        "\"errors\":%zu,\"holds\":%zu},\"issues\":[",
        report->assets_checked, report->assets_passed,
        report->error_count, report->hold_count);

    for (index = 0u; index < report->issue_count && writer.ok; ++index) {
        if (index > 0u) writer_append(&writer, ",");
        writer_append(&writer, "{\"code\":");
        writer_json_string(&writer, reaper_ventu_issue_name(report->issues[index].code));
        if (report->issues[index].asset_index == SIZE_MAX) {
            writer_append(&writer, ",\"asset_index\":null}");
        } else {
            writer_format(&writer, ",\"asset_index\":%zu}",
                          report->issues[index].asset_index);
        }
    }
    writer_append(&writer, "],\"assets\":[");

    for (index = 0u; index < pack->asset_count && index < REAPER_VENTU_MAX_PACK_ASSETS &&
                    writer.ok; ++index) {
        const ReaperVentuAssetEvidence *asset = &pack->assets[index];
        if (index > 0u) writer_append(&writer, ",");
        writer_append(&writer, "{\"asset_id\":");
        writer_json_string(&writer, asset->asset_id);
        writer_append(&writer, ",\"path\":");
        writer_json_string(&writer, asset->relative_path);
        writer_append(&writer, ",\"sha256\":");
        writer_json_string(&writer, asset->reopened_file_sha256);
        writer_format(&writer,
            ",\"file_size_bytes\":%llu,\"frames\":%llu,\"duration_seconds\":%.9f,"
            "\"sample_rate_hz\":%u,\"channels\":%u,\"bit_depth\":%u,"
            "\"sample_peak_dbfs\":%.6f,\"rms_dbfs\":%.6f,"
            "\"true_peak_dbtp\":%.6f,\"true_peak_standard\":",
            (unsigned long long)asset->reopened_file_byte_size,
            (unsigned long long)asset->reopened_file_frames,
            asset->duration_seconds, asset->sample_rate_hz, (unsigned)asset->channels,
            (unsigned)asset->bit_depth, asset->sample_peak_dbfs, asset->rms_dbfs,
            asset->true_peak_dbtp);
        writer_json_string(&writer, asset->true_peak_attestation.standard_id);
        writer_append(&writer, ",\"true_peak_meter_build_id\":");
        writer_json_string(&writer, asset->true_peak_attestation.meter_build_id);
        writer_format(&writer,
            ",\"true_peak_oversampling\":%u,\"true_peak_oversampled_rate_hz\":%u,"
            "\"true_peak_test_cases_passed\":%u,\"true_peak_test_cases_total\":%u,"
            "\"true_peak_minimum_error_db\":%.6f,\"true_peak_maximum_error_db\":%.6f,"
            "\"true_peak_four_phase_fir\":%s,"
            "\"true_peak_test_vectors_match_current_build\":%s,"
            "\"dc_offset\":%.9f,\"clipped_sample_count\":%llu,\"integrated_lufs\":",
            asset->true_peak_attestation.oversampling_ratio,
            asset->true_peak_attestation.oversampled_sample_rate_hz,
            asset->true_peak_attestation.minimum_test_cases_passed,
            asset->true_peak_attestation.minimum_test_cases_total,
            asset->true_peak_attestation.minimum_test_error_db,
            asset->true_peak_attestation.maximum_test_error_db,
            asset->true_peak_attestation.uses_four_phase_fir ? "true" : "false",
            asset->true_peak_attestation.test_vectors_match_current_build ? "true" : "false",
            asset->absolute_dc_offset,
            (unsigned long long)asset->clipped_sample_count);
        if (asset->integrated_lufs_available) {
            writer_format(&writer, "%.6f", asset->integrated_lufs);
        } else {
            writer_append(&writer, "null");
        }
        writer_append(&writer, ",\"rights\":");
        writer_json_string(&writer, rights_name(asset->rights_status));
        writer_append(&writer, ",\"provenance\":");
        writer_json_string(&writer, provenance_name(asset->provenance));
        writer_format(&writer,
            ",\"tempo_milli_bpm\":%u,\"time_signature_numerator\":%u,"
            "\"time_signature_denominator\":%u,\"bar_count\":%u,"
            "\"start_frame\":%llu,\"relative_stem_balance_preserved\":%s}",
            asset->tempo_milli_bpm,
            (unsigned)asset->time_signature_numerator,
            (unsigned)asset->time_signature_denominator,
            (unsigned)asset->bar_count,
            (unsigned long long)asset->start_frame,
            asset->relative_stem_balance_preserved ? "true" : "false");
    }
    writer_append(&writer, "],\"receipt_signature\":null,"
                          "\"signature_status\":\"unsigned_not_implemented\"}");

    if (!writer.ok || writer.length >= writer.capacity) {
        if (output_capacity > 0u) output[0] = '\0';
        return false;
    }
    output[writer.length] = '\0';
    if (written != NULL) *written = writer.length;
    return true;
}
