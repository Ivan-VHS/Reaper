#include "reaper/nextgen_fabric.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static ReaperFrontierProfile base_profile(void) {
    const ReaperFrontierProfile profile = {
        "reaper.ngf.tensor.v1",
        "Bounded tensor contract",
        REAPER_FRONTIER_DOMAIN_TENSOR,
        REAPER_FRONTIER_STAGE_TYPED,
        REAPER_FRONTIER_EFFECT_MODEL_INFER | REAPER_FRONTIER_EFFECT_ALLOCATE,
        REAPER_FRONTIER_EFFECT_MODEL_INFER | REAPER_FRONTIER_EFFECT_ALLOCATE,
        REAPER_FRONTIER_TARGET_SIMD,
        REAPER_FRONTIER_TARGET_SIMD | REAPER_FRONTIER_TARGET_MATRIX,
        "pytyliki.sve2.v1",
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        0U,
        0U
    };
    return profile;
}

static void test_domain_and_stage_names(void) {
    assert(strcmp(reaper_frontier_domain_name(REAPER_FRONTIER_DOMAIN_CRYPTO), "crypto") == 0);
    assert(strcmp(reaper_frontier_domain_name(REAPER_FRONTIER_DOMAIN_MACHINE_CODE), "machine-code") == 0);
    assert(strcmp(reaper_frontier_domain_name((ReaperFrontierDomain)99), "unknown") == 0);
    assert(strcmp(reaper_frontier_stage_name(REAPER_FRONTIER_STAGE_TYPED), "typed") == 0);
    assert(strcmp(reaper_frontier_stage_name((ReaperFrontierStage)99), "unknown") == 0);
}

static void test_typed_profile_and_effect_admission(void) {
    ReaperFrontierProfile profile = base_profile();
    assert(reaper_frontier_profile_validate(&profile) == REAPER_SEMANTIC_OK);

    profile.granted_effects = REAPER_FRONTIER_EFFECT_ALLOCATE;
    assert(reaper_frontier_profile_validate(&profile) == REAPER_SEMANTIC_PERMISSION_DENIED);

    profile = base_profile();
    profile.required_effects |= (UINT32_C(1) << 28);
    assert(reaper_frontier_profile_validate(&profile) == REAPER_SEMANTIC_INVALID_ARGUMENT);
}

static void test_target_feature_contract(void) {
    ReaperFrontierProfile profile = base_profile();
    profile.available_target_features = REAPER_FRONTIER_TARGET_MATRIX;
    assert(reaper_frontier_profile_validate(&profile) == REAPER_SEMANTIC_TARGET_UNSUPPORTED);

    profile = base_profile();
    profile.target_profile_id = NULL;
    assert(reaper_frontier_profile_validate(&profile) == REAPER_SEMANTIC_INVALID_CONTRACT);

    profile = base_profile();
    profile.available_target_features |= (UINT64_C(1) << 28);
    assert(reaper_frontier_profile_validate(&profile) == REAPER_SEMANTIC_INVALID_ARGUMENT);
}

static void test_verification_and_lowering_evidence(void) {
    ReaperFrontierProfile profile = base_profile();
    profile.stage = REAPER_FRONTIER_STAGE_VERIFIED;
    assert(reaper_frontier_profile_validate(&profile) == REAPER_SEMANTIC_EVIDENCE_REQUIRED);

    profile.verifier_id = "reaper.verifier.v1";
    profile.evidence_sha256 = "0000000000000000000000000000000000000000000000000000000000000000";
    assert(reaper_frontier_profile_validate(&profile) == REAPER_SEMANTIC_OK);

    profile.evidence_sha256 = "000000000000000000000000000000000000000000000000000000000000000g";
    assert(reaper_frontier_profile_validate(&profile) == REAPER_SEMANTIC_INVALID_CONTRACT);

    profile.evidence_sha256 = "0000000000000000000000000000000000000000000000000000000000000000";
    profile.stage = REAPER_FRONTIER_STAGE_LOWERED;
    profile.target_profile_id = NULL;
    assert(reaper_frontier_profile_validate(&profile) == REAPER_SEMANTIC_INVALID_CONTRACT);
}

static void test_execution_and_claim_gates(void) {
    ReaperFrontierProfile profile = base_profile();
    profile.stage = REAPER_FRONTIER_STAGE_EXECUTED;
    profile.verifier_id = "reaper.verifier.v1";
    profile.evidence_sha256 = "abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789";
    assert(reaper_frontier_profile_validate(&profile) == REAPER_SEMANTIC_EVIDENCE_REQUIRED);

    profile.execution_receipt_id = "target-run.001";
    assert(reaper_frontier_profile_validate(&profile) == REAPER_SEMANTIC_OK);

    profile.claims_hardware_execution = 1U;
    assert(reaper_frontier_profile_validate(&profile) == REAPER_SEMANTIC_OK);

    profile.claims_speedup = 1U;
    assert(reaper_frontier_profile_validate(&profile) == REAPER_SEMANTIC_INVALID_CONTRACT);

    profile.benchmark_id = "bench.ngf.001";
    profile.baseline_id = "baseline.c17.001";
    assert(reaper_frontier_profile_validate(&profile) == REAPER_SEMANTIC_OK);

    profile.stage = REAPER_FRONTIER_STAGE_LOWERED;
    assert(reaper_frontier_profile_validate(&profile) == REAPER_SEMANTIC_INVALID_CONTRACT);
}

static void test_invalid_profile_shape(void) {
    ReaperFrontierProfile profile = base_profile();
    assert(reaper_frontier_profile_validate(NULL) == REAPER_SEMANTIC_INVALID_ARGUMENT);

    profile.profile_id = "not a valid id";
    assert(reaper_frontier_profile_validate(&profile) == REAPER_SEMANTIC_INVALID_ARGUMENT);

    profile = base_profile();
    profile.display_name = "";
    assert(reaper_frontier_profile_validate(&profile) == REAPER_SEMANTIC_INVALID_ARGUMENT);

    profile = base_profile();
    profile.domain = (ReaperFrontierDomain)99;
    assert(reaper_frontier_profile_validate(&profile) == REAPER_SEMANTIC_INVALID_ARGUMENT);
}

int main(void) {
    test_domain_and_stage_names();
    test_typed_profile_and_effect_admission();
    test_target_feature_contract();
    test_verification_and_lowering_evidence();
    test_execution_and_claim_gates();
    test_invalid_profile_shape();
    puts("next-generation semantic fabric: all checks passed");
    return 0;
}
