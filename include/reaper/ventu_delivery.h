#ifndef REAPER_VENTU_DELIVERY_H
#define REAPER_VENTU_DELIVERY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_VENTU_DELIVERY_SCHEMA "reaper.ventu-delivery-evidence.v1"
#define REAPER_VENTU_DELIVERY_VERSION 1u
#define REAPER_VENTU_MAX_PACK_ASSETS 4096u
#define REAPER_VENTU_MAX_ISSUES 256u
#define REAPER_VENTU_SHA256_HEX_LENGTH 64u

typedef enum {
    REAPER_VENTU_ASSET_ONE_SHOT = 1,
    REAPER_VENTU_ASSET_LOOP = 2,
    REAPER_VENTU_ASSET_STEM = 3
} ReaperVentuAssetKind;

typedef enum {
    REAPER_VENTU_DESTINATION_UNIVERSAL = 1,
    REAPER_VENTU_DESTINATION_SPLICE_SOUNDS = 2
} ReaperVentuDestination;

typedef enum {
    REAPER_VENTU_ENCODING_INTEGER_PCM = 1,
    REAPER_VENTU_ENCODING_FLOAT_PCM = 2
} ReaperVentuEncoding;

typedef enum {
    REAPER_VENTU_RIGHTS_ORIGINAL = 1,
    REAPER_VENTU_RIGHTS_LICENSED = 2,
    REAPER_VENTU_RIGHTS_PUBLIC_DOMAIN = 3,
    REAPER_VENTU_RIGHTS_UNKNOWN = 4,
    REAPER_VENTU_RIGHTS_RESTRICTED = 5
} ReaperVentuRightsStatus;

typedef enum {
    REAPER_VENTU_PROVENANCE_HUMAN_RECORDED = 1,
    REAPER_VENTU_PROVENANCE_PROCEDURAL = 2,
    REAPER_VENTU_PROVENANCE_LICENSED_SAMPLE = 3,
    REAPER_VENTU_PROVENANCE_AI_GENERATED = 4,
    REAPER_VENTU_PROVENANCE_UNKNOWN = 5
} ReaperVentuProvenance;

typedef enum {
    REAPER_VENTU_RESULT_PASS = 0,
    REAPER_VENTU_RESULT_HOLD = 1,
    REAPER_VENTU_RESULT_FAIL = 2
} ReaperVentuResult;

typedef enum {
    REAPER_VENTU_ISSUE_NONE = 0,
    REAPER_VENTU_ISSUE_INVALID_PROFILE,
    REAPER_VENTU_ISSUE_INVALID_MANIFEST,
    REAPER_VENTU_ISSUE_TOO_MANY_ASSETS,
    REAPER_VENTU_ISSUE_INVALID_PATH,
    REAPER_VENTU_ISSUE_DUPLICATE_ASSET_ID,
    REAPER_VENTU_ISSUE_DUPLICATE_PATH,
    REAPER_VENTU_ISSUE_FILE_NOT_REOPENED,
    REAPER_VENTU_ISSUE_FILE_SIZE_MISMATCH,
    REAPER_VENTU_ISSUE_FILE_HASH_MISMATCH,
    REAPER_VENTU_ISSUE_FORMAT_MISMATCH,
    REAPER_VENTU_ISSUE_METADATA_MISMATCH,
    REAPER_VENTU_ISSUE_EMPTY_OR_SILENT,
    REAPER_VENTU_ISSUE_CLIPPING,
    REAPER_VENTU_ISSUE_DC_OFFSET,
    REAPER_VENTU_ISSUE_TRUE_PEAK_UNQUALIFIED,
    REAPER_VENTU_ISSUE_TRUE_PEAK_OVER_CEILING,
    REAPER_VENTU_ISSUE_RIGHTS_NOT_CLEARED,
    REAPER_VENTU_ISSUE_PROVENANCE_UNKNOWN,
    REAPER_VENTU_ISSUE_SPLICE_AI_POLICY,
    REAPER_VENTU_ISSUE_LOOP_METADATA_MISSING,
    REAPER_VENTU_ISSUE_LOOP_GRID_MISMATCH,
    REAPER_VENTU_ISSUE_STEM_ALIGNMENT_MISMATCH,
    REAPER_VENTU_ISSUE_STEM_BALANCE_NOT_PRESERVED,
    REAPER_VENTU_ISSUE_MONO_COMPATIBILITY_REVIEW,
    REAPER_VENTU_ISSUE_HUMAN_REVIEW_PENDING,
    REAPER_VENTU_ISSUE_REVIEW_IDENTITY_MISSING,
    REAPER_VENTU_ISSUE_REVIEW_TIMESTAMP_INVALID,
    REAPER_VENTU_ISSUE_RECEIPT_BUFFER_TOO_SMALL
} ReaperVentuIssueCode;

typedef struct {
    const char *profile_id;
    uint32_t schema_version;
    ReaperVentuAssetKind asset_kind;
    ReaperVentuDestination destination;
    uint32_t required_sample_rate_hz;
    uint16_t required_channels;
    uint8_t required_bit_depth;
    ReaperVentuEncoding required_encoding;
    double maximum_true_peak_dbtp;
    double maximum_absolute_dc_offset;
    bool require_zero_clipped_samples;
    bool require_manifest_readback;
    bool require_sha256_match;
    bool require_rights_for_redistribution;
    bool require_derivative_rights;
    bool require_human_review;
    bool require_mono_compatibility_review;
    uint32_t loop_tempo_milli_bpm;
    uint16_t loop_time_signature_numerator;
    uint16_t loop_time_signature_denominator;
    uint16_t loop_bar_count;
    uint32_t loop_grid_tolerance_frames;
} ReaperVentuDeliveryProfile;

/*
 * A true-peak attestation is produced by the audio owner after analyzing the
 * re-opened WAV. Reaper validates the declared algorithm, effective meter rate,
 * oversampling ratio, and published EBU minimum test set. It does not process
 * audio samples or claim to have measured the signal itself.
 */
typedef struct {
    const char *standard_id;       /* "ITU-R BS.1770-6 Annex 2" */
    const char *meter_build_id;
    uint32_t source_sample_rate_hz;
    uint32_t oversampling_ratio;
    uint32_t oversampled_sample_rate_hz;
    uint32_t minimum_test_cases_total;  /* EBU Tech 3341 cases 15-23: 9 */
    uint32_t minimum_test_cases_passed;
    double minimum_test_error_db;       /* Must be >= -0.4 dB */
    double maximum_test_error_db;       /* Must be <= +0.2 dB */
    bool uses_four_phase_fir;
    bool test_vectors_match_current_build;
} ReaperVentuTruePeakAttestation;

typedef struct {
    const char *asset_id;
    const char *relative_path;
    const char *render_id;
    uint64_t project_seed;

    const char *manifest_sha256;
    const char *reopened_file_sha256;
    uint64_t manifest_byte_size;
    uint64_t reopened_file_byte_size;
    uint64_t manifest_frames;
    uint64_t reopened_file_frames;

    uint32_t sample_rate_hz;
    uint16_t channels;
    uint8_t bit_depth;
    ReaperVentuEncoding encoding;
    bool wav_file_reopened;
    bool decoded_metadata_matches_manifest;

    double sample_peak_dbfs;
    double rms_dbfs;
    double duration_seconds;
    bool integrated_lufs_available;
    double integrated_lufs;
    double true_peak_dbtp;
    double absolute_dc_offset;
    uint64_t clipped_sample_count;
    bool digital_silence;

    bool stereo_correlation_available;
    double stereo_correlation;
    bool mono_fold_down_available;
    double mono_fold_down_rms_ratio;
    bool mono_compatibility_review_approved;

    ReaperVentuRightsStatus rights_status;
    bool redistribution_allowed;
    bool derivatives_allowed;
    ReaperVentuProvenance provenance;
    bool generative_ai_content;

    /* Required when profile.asset_kind == LOOP. Tempo is in milli-BPM. */
    uint32_t tempo_milli_bpm;
    uint16_t time_signature_numerator;
    uint16_t time_signature_denominator;
    uint16_t bar_count;
    bool loop_grid_metadata_verified;

    /* Required when profile.asset_kind == STEM. */
    uint64_t start_frame;
    bool relative_stem_balance_preserved;

    ReaperVentuTruePeakAttestation true_peak_attestation;
    bool human_listening_review_approved;
} ReaperVentuAssetEvidence;

typedef struct {
    const char *pack_id;
    const char *title;
    const char *creator;
    const char *version;
    const char *render_id;
    uint64_t project_seed;
    const char *manifest_sha256;
    const char *reopened_manifest_sha256;
    uint64_t declared_asset_count;
    bool manifest_reopened;
    bool manifest_schema_valid;
    bool manifest_paths_contained;
    size_t asset_count;
    const ReaperVentuAssetEvidence *assets;
} ReaperVentuPackEvidence;

typedef struct {
    ReaperVentuIssueCode code;
    size_t asset_index; /* SIZE_MAX means pack-level issue. */
} ReaperVentuIssue;

typedef struct {
    ReaperVentuResult result;
    size_t issue_count;
    size_t error_count;
    size_t hold_count;
    size_t assets_checked;
    size_t assets_passed;
    ReaperVentuIssue issues[REAPER_VENTU_MAX_ISSUES];
} ReaperVentuPackReport;

typedef struct {
    bool approved;
    const char *reviewer_id;
    const char *timestamp_utc; /* RFC 3339 UTC, e.g. 2026-12-31T12:00:00Z */
} ReaperVentuHumanReview;

typedef struct {
    ReaperVentuResult result;
    size_t assets_checked;
    size_t error_count;
    size_t hold_count;
    bool wav_readback_complete;
    bool manifest_sha256_valid;
    bool all_asset_sha256_valid;
    bool all_true_peak_qualified;
    bool format_and_metadata_match;
    bool kind_specific_structure_valid;
    bool rights_and_destination_valid;
    bool human_review_complete;
    bool receipt_persisted;
    bool receipt_readback_valid;
} ReaperVentuPolicyEvidence;

typedef struct {
    const char *application_version;
    const char *renderer_version;
    const char *resampler_version;
    const char *policy_version;
    const char *receipt_id;
} ReaperVentuReceiptMetadata;

/* Stable, bounded validators and helpers. */
bool reaper_ventu_valid_sha256(const char *value);
bool reaper_ventu_sha256_buffer_matches(
    const void *bytes, size_t byte_count, const char *expected_sha256
);
bool reaper_ventu_valid_relative_path(const char *path);
bool reaper_ventu_qualify_true_peak(
    const ReaperVentuTruePeakAttestation *attestation
);
bool reaper_ventu_calculate_loop_frames(
    uint32_t sample_rate_hz,
    uint32_t tempo_milli_bpm,
    uint16_t time_signature_numerator,
    uint16_t time_signature_denominator,
    uint16_t bar_count,
    uint64_t *expected_frames
);

/* Validates pack metadata, re-opened-file evidence, rights, and all assets. */
bool reaper_ventu_validate_pack(
    const ReaperVentuDeliveryProfile *profile,
    const ReaperVentuPackEvidence *pack,
    ReaperVentuPackReport *report
);

/* Export is denied unless the native report is PASS and human review is approved. */
ReaperVentuResult reaper_ventu_export_admission(
    const ReaperVentuPackReport *report,
    const ReaperVentuHumanReview *review
);

/*
 * Build the typed policy envelope consumed by Reaper's .rpr admission module.
 * receipt_persisted and receipt_readback_valid are host attestations: the host
 * must write the returned receipt, reopen it, and validate its JSON/schema.
 */
bool reaper_ventu_build_policy_evidence(
    const ReaperVentuDeliveryProfile *profile,
    const ReaperVentuPackEvidence *pack,
    const ReaperVentuPackReport *report,
    const ReaperVentuHumanReview *review,
    bool receipt_persisted,
    bool receipt_readback_valid,
    ReaperVentuPolicyEvidence *evidence
);

/* Deterministic JSON receipt writer; caller owns the output buffer. */
bool reaper_ventu_write_receipt_json(
    const ReaperVentuDeliveryProfile *profile,
    const ReaperVentuPackEvidence *pack,
    const ReaperVentuPackReport *report,
    const ReaperVentuHumanReview *review,
    const ReaperVentuReceiptMetadata *metadata,
    char *output,
    size_t output_capacity,
    size_t *written
);

const char *reaper_ventu_result_name(ReaperVentuResult result);
const char *reaper_ventu_issue_name(ReaperVentuIssueCode code);

#ifdef __cplusplus
}
#endif

#endif
