#ifndef REAPER_PROJECT_QUALITY_H
#define REAPER_PROJECT_QUALITY_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_PROJECT_QUALITY_ABI_VERSION 1u
#define REAPER_QUALITY_CONCEPT_COUNT 6u
#define REAPER_QUALITY_ALIASES_PER_CONCEPT 20u
#define REAPER_QUALITY_MAX_FORMULAS 32u

typedef enum {
    REAPER_QUALITY_SPECIALIZATION = 0,
    REAPER_QUALITY_TACTFULNESS,
    REAPER_QUALITY_FORMULA_TECHNICALITY,
    REAPER_QUALITY_NAMING,
    REAPER_QUALITY_MARKETING,
    REAPER_QUALITY_RECOGNITION
} ReaperQualityDimension;

typedef struct {
    const char *id;
    const char *label_en;
    const char *label_ru;
    const char *definition;
    const char *const *aliases_ru;
    size_t alias_count;
} ReaperQualityConcept;

typedef enum {
    REAPER_FORMULA_BINARY32 = 0,
    REAPER_FORMULA_BINARY64,
    REAPER_FORMULA_DECIMAL128,
    REAPER_FORMULA_EXACT_INTEGER
} ReaperFormulaPrecision;

typedef enum {
    REAPER_ROUND_NEAREST_EVEN = 0,
    REAPER_ROUND_TOWARD_ZERO,
    REAPER_ROUND_DOWN,
    REAPER_ROUND_UP
} ReaperRoundingMode;

typedef struct {
    const char *id;
    const char *unit;
    ReaperFormulaPrecision precision;
    ReaperRoundingMode rounding;
    double absolute_tolerance;
    double relative_tolerance;
    int deterministic;
} ReaperFormulaContract;

typedef enum {
    REAPER_QUALITY_AUDIENCE_END_USER = 0,
    REAPER_QUALITY_AUDIENCE_OPERATOR,
    REAPER_QUALITY_AUDIENCE_DEVELOPER
} ReaperQualityAudience;

typedef enum {
    REAPER_QUALITY_TONE_RESPECTFUL = 0,
    REAPER_QUALITY_TONE_NEUTRAL
} ReaperQualityTone;

typedef enum {
    REAPER_QUALITY_URGENCY_INFORMATIONAL = 0,
    REAPER_QUALITY_URGENCY_NOTICE,
    REAPER_QUALITY_URGENCY_WARNING,
    REAPER_QUALITY_URGENCY_CRITICAL
} ReaperQualityUrgency;

typedef enum {
    REAPER_RECOGNITION_UNMEASURED = 0,
    REAPER_RECOGNITION_MEASURED
} ReaperRecognitionStatus;

typedef enum {
    REAPER_QUALITY_OK = 0,
    REAPER_QUALITY_INVALID_ARGUMENT,
    REAPER_QUALITY_INVALID_SPECIALIZATION,
    REAPER_QUALITY_INVALID_INTERACTION,
    REAPER_QUALITY_INVALID_FORMULA,
    REAPER_QUALITY_INVALID_NAME,
    REAPER_QUALITY_UNSUPPORTED_MARKETING_CLAIM,
    REAPER_QUALITY_INVALID_RECOGNITION
} ReaperQualityStatus;

typedef struct {
    const char *id;
    const char *statement;
    const char *const *evidence_refs;
    size_t evidence_count;
} ReaperMarketingClaim;

typedef struct {
    const char *specialization_id;
    const char *const *scope_ids;
    size_t scope_count;
    const char *const *exclusion_ids;
    size_t exclusion_count;
    ReaperQualityAudience audience;
    ReaperQualityTone tone;
    ReaperQualityUrgency urgency;
    int consent_required;
    int uncertainty_explicit;
    const char *brand_name;
    const char *name_slug;
    const char *value_proposition;
    const ReaperMarketingClaim *claims;
    size_t claim_count;
    ReaperRecognitionStatus recognition;
    size_t recognition_sample_count;
    const char *recognition_source_id;
    unsigned recognition_window_days;
    double recognition_rate;
    const ReaperFormulaContract *formulas;
    size_t formula_count;
} ReaperProjectQualityProfile;

size_t reaper_quality_concept_count(void);
const ReaperQualityConcept *reaper_quality_concept_at(size_t index);
const ReaperQualityConcept *reaper_quality_concept_find(const char *id);
size_t reaper_quality_alias_lookup(
    const char *alias,
    const ReaperQualityConcept **matches,
    size_t capacity
);
int reaper_quality_concept_validate(void);

int reaper_quality_slug_valid(const char *slug);
int reaper_quality_slug_registry_validate(const char *const *slugs, size_t count);
ReaperQualityStatus reaper_quality_profile_validate(
    const ReaperProjectQualityProfile *profile
);
int reaper_quality_formula_matches(
    const ReaperFormulaContract *contract,
    double actual,
    double expected,
    double *absolute_error
);

#ifdef __cplusplus
}
#endif

#endif
