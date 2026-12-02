#include "reaper/project_quality.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void test_catalogue(void) {
    assert(reaper_quality_concept_count() == REAPER_QUALITY_CONCEPT_COUNT);
    assert(reaper_quality_concept_validate());
    for (size_t i = 0; i < REAPER_QUALITY_CONCEPT_COUNT; ++i) {
        const ReaperQualityConcept *concept = reaper_quality_concept_at(i);
        assert(concept != NULL);
        assert(concept->alias_count == REAPER_QUALITY_ALIASES_PER_CONCEPT);
        assert(reaper_quality_concept_find(concept->id) == concept);
    }
    assert(reaper_quality_concept_at(REAPER_QUALITY_CONCEPT_COUNT) == NULL);
    const ReaperQualityConcept *matches[2] = { NULL, NULL };
    assert(reaper_quality_alias_lookup("Дипломатичность", matches, 2u) == 1u);
    assert(matches[0]->id == reaper_quality_concept_at(REAPER_QUALITY_TACTFULNESS)->id);
    assert(reaper_quality_alias_lookup("неизвестный термин", matches, 2u) == 0u);
    assert(reaper_quality_alias_lookup(NULL, matches, 2u) == 0u);
}

static ReaperFormulaContract valid_formula(void) {
    const ReaperFormulaContract formula = {
        "audio.rms.v1", "normalized_sample", REAPER_FORMULA_BINARY64,
        REAPER_ROUND_NEAREST_EVEN, 1e-12, 1e-10, 1
    };
    return formula;
}

static ReaperProjectQualityProfile valid_profile(void) {
    static const ReaperFormulaContract formula = {
        "audio.rms.v1", "normalized_sample", REAPER_FORMULA_BINARY64,
        REAPER_ROUND_NEAREST_EVEN, 1e-12, 1e-10, 1
    };
    const ReaperProjectQualityProfile profile = {
        "systems-language", 2u, 1u,
        REAPER_QUALITY_AUDIENCE_DEVELOPER, REAPER_QUALITY_TONE_RESPECTFUL,
        REAPER_QUALITY_URGENCY_INFORMATIONAL, 1, 1,
        "Reaper", "reaper", "A systems language with visible execution semantics.",
        2u, 2u, REAPER_RECOGNITION_UNMEASURED, 0u, NULL, 0u, 0.0,
        &formula, 1u
    };
    return profile;
}

static void test_profile_contract(void) {
    ReaperProjectQualityProfile profile = valid_profile();
    assert(reaper_quality_profile_validate(&profile) == REAPER_QUALITY_OK);

    profile.scope_count = 0u;
    assert(reaper_quality_profile_validate(&profile) == REAPER_QUALITY_INVALID_SPECIALIZATION);
    profile = valid_profile();
    profile.consent_required = 0;
    assert(reaper_quality_profile_validate(&profile) == REAPER_QUALITY_INVALID_INTERACTION);
    profile = valid_profile();
    profile.claim_evidence_count = 1u;
    assert(reaper_quality_profile_validate(&profile) == REAPER_QUALITY_UNSUPPORTED_MARKETING_CLAIM);
    profile = valid_profile();
    profile.name_slug = "Reaper";
    assert(reaper_quality_profile_validate(&profile) == REAPER_QUALITY_INVALID_NAME);
}

static void test_formula_contract(void) {
    ReaperFormulaContract formula = valid_formula();
    double error = -1.0;
    assert(reaper_quality_formula_matches(&formula, 1.0, 1.0 + 1e-11, &error));
    assert(error > 0.0 && error < 1e-10);
    assert(!reaper_quality_formula_matches(&formula, NAN, 1.0, NULL));
    assert(!reaper_quality_formula_matches(&formula, INFINITY, 1.0, NULL));
    formula.absolute_tolerance = -1.0;
    assert(!reaper_quality_formula_matches(&formula, 1.0, 1.0, NULL));
    formula = valid_formula();
    formula.deterministic = 0;
    assert(!reaper_quality_formula_matches(&formula, 1.0, 1.0, NULL));
}

static void test_recognition_evidence(void) {
    ReaperProjectQualityProfile profile = valid_profile();
    profile.recognition = REAPER_RECOGNITION_MEASURED;
    profile.recognition_sample_count = 120u;
    profile.recognition_source_id = "survey-2026-q4";
    profile.recognition_window_days = 30u;
    profile.recognition_rate = 0.42;
    assert(reaper_quality_profile_validate(&profile) == REAPER_QUALITY_OK);
    profile.recognition_source_id = NULL;
    assert(reaper_quality_profile_validate(&profile) == REAPER_QUALITY_INVALID_RECOGNITION);
    profile = valid_profile();
    profile.recognition_sample_count = 1u;
    assert(reaper_quality_profile_validate(&profile) == REAPER_QUALITY_INVALID_RECOGNITION);
}

static void test_slug(void) {
    assert(reaper_quality_slug_valid("reaper"));
    assert(reaper_quality_slug_valid("duck-os-2"));
    assert(!reaper_quality_slug_valid(""));
    assert(!reaper_quality_slug_valid("-reaper"));
    assert(!reaper_quality_slug_valid("reaper-"));
    assert(!reaper_quality_slug_valid("Reaper"));
    assert(!reaper_quality_slug_valid("two--words"));
    assert(!reaper_quality_slug_valid("reaper space"));
}

int main(void) {
    test_catalogue();
    test_profile_contract();
    test_formula_contract();
    test_recognition_evidence();
    test_slug();
    puts("Reaper project quality v1 tests: PASS");
    return 0;
}
