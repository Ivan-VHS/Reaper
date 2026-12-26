#ifndef REAPER_NEXTGEN_FABRIC_H
#define REAPER_NEXTGEN_FABRIC_H

#include <stdint.h>

#include "reaper/semantic_features.h"

#define REAPER_FRONTIER_SHA256_HEX_LENGTH 64U

/* These bits describe requests. They do not grant host authority. */
#define REAPER_FRONTIER_EFFECT_NATIVE       (UINT32_C(1) << 0)
#define REAPER_FRONTIER_EFFECT_MODEL_INFER  (UINT32_C(1) << 1)
#define REAPER_FRONTIER_EFFECT_NETWORK      (UINT32_C(1) << 2)
#define REAPER_FRONTIER_EFFECT_DEVICE       (UINT32_C(1) << 3)
#define REAPER_FRONTIER_EFFECT_CRYPTO       (UINT32_C(1) << 4)
#define REAPER_FRONTIER_EFFECT_UNSAFE       (UINT32_C(1) << 5)
#define REAPER_FRONTIER_EFFECT_ALLOCATE     (UINT32_C(1) << 6)
#define REAPER_FRONTIER_EFFECT_CLOCK        (UINT32_C(1) << 7)
#define REAPER_FRONTIER_EFFECT_FILESYSTEM   (UINT32_C(1) << 8)
#define REAPER_FRONTIER_EFFECT_PROCESS      (UINT32_C(1) << 9)
#define REAPER_FRONTIER_EFFECT_KNOWN_MASK   ((UINT32_C(1) << 10) - UINT32_C(1))

/* Target features are facts supplied by a validated target profile. */
#define REAPER_FRONTIER_TARGET_SIMD         (UINT64_C(1) << 0)
#define REAPER_FRONTIER_TARGET_MATRIX      (UINT64_C(1) << 1)
#define REAPER_FRONTIER_TARGET_NPU         (UINT64_C(1) << 2)
#define REAPER_FRONTIER_TARGET_TPU         (UINT64_C(1) << 3)
#define REAPER_FRONTIER_TARGET_CXL         (UINT64_C(1) << 4)
#define REAPER_FRONTIER_TARGET_CHERI       (UINT64_C(1) << 5)
#define REAPER_FRONTIER_TARGET_FPGA        (UINT64_C(1) << 6)
#define REAPER_FRONTIER_TARGET_CGRA        (UINT64_C(1) << 7)
#define REAPER_FRONTIER_TARGET_PHOTONIC    (UINT64_C(1) << 8)
#define REAPER_FRONTIER_TARGET_NEUROMORPHIC (UINT64_C(1) << 9)
#define REAPER_FRONTIER_TARGET_KNOWN_MASK  ((UINT64_C(1) << 10) - UINT64_C(1))

typedef enum {
    REAPER_FRONTIER_DOMAIN_SEMANTICS = 0,
    REAPER_FRONTIER_DOMAIN_STREAMING,
    REAPER_FRONTIER_DOMAIN_NEURAL,
    REAPER_FRONTIER_DOMAIN_TENSOR,
    REAPER_FRONTIER_DOMAIN_CRYPTO,
    REAPER_FRONTIER_DOMAIN_PROOF,
    REAPER_FRONTIER_DOMAIN_HARDWARE,
    REAPER_FRONTIER_DOMAIN_MEMORY,
    REAPER_FRONTIER_DOMAIN_MACHINE_CODE,
    REAPER_FRONTIER_DOMAIN_VERIFICATION,
    REAPER_FRONTIER_DOMAIN_SECURITY,
    REAPER_FRONTIER_DOMAIN_DELIVERY
} ReaperFrontierDomain;

typedef enum {
    REAPER_FRONTIER_STAGE_SPECIFIED = 0,
    REAPER_FRONTIER_STAGE_PARSED,
    REAPER_FRONTIER_STAGE_TYPED,
    REAPER_FRONTIER_STAGE_VERIFIED,
    REAPER_FRONTIER_STAGE_LOWERED,
    REAPER_FRONTIER_STAGE_EXECUTED
} ReaperFrontierStage;

typedef struct {
    const char *profile_id;
    const char *display_name;
    ReaperFrontierDomain domain;
    ReaperFrontierStage stage;
    uint32_t required_effects;
    uint32_t granted_effects;
    uint64_t required_target_features;
    uint64_t available_target_features;
    const char *target_profile_id;
    const char *verifier_id;
    const char *evidence_sha256;
    const char *execution_receipt_id;
    const char *benchmark_id;
    const char *baseline_id;
    uint8_t claims_hardware_execution;
    uint8_t claims_speedup;
} ReaperFrontierProfile;

const char *reaper_frontier_domain_name(ReaperFrontierDomain domain);
const char *reaper_frontier_stage_name(ReaperFrontierStage stage);

/*
 * Validate an evidence-gated capability profile.
 *
 * This checks structure, declared effects, target-feature compatibility and
 * evidence references. It does not execute models, cryptography, machine code
 * or device operations, and it does not authenticate the referenced evidence.
 */
ReaperSemanticStatus reaper_frontier_profile_validate(
    const ReaperFrontierProfile *profile
);

#endif
