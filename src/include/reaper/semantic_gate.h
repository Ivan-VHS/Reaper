#ifndef REAPER_SEMANTIC_GATE_H
#define REAPER_SEMANTIC_GATE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_SEM_EFFECT_BRIDGE       (UINT64_C(1) << 0)
#define REAPER_SEM_EFFECT_CLOCK        (UINT64_C(1) << 1)
#define REAPER_SEM_EFFECT_CONSOLE      (UINT64_C(1) << 2)
#define REAPER_SEM_EFFECT_FFI          (UINT64_C(1) << 3)
#define REAPER_SEM_EFFECT_FILESYSTEM   (UINT64_C(1) << 4)
#define REAPER_SEM_EFFECT_HARDWARE     (UINT64_C(1) << 5)
#define REAPER_SEM_EFFECT_MEMORY       (UINT64_C(1) << 6)
#define REAPER_SEM_EFFECT_NETWORK      (UINT64_C(1) << 7)
#define REAPER_SEM_EFFECT_PROCESS      (UINT64_C(1) << 8)
#define REAPER_SEM_EFFECT_RANDOM       (UINT64_C(1) << 9)
#define REAPER_SEM_EFFECT_SECURITY     (UINT64_C(1) << 10)
#define REAPER_SEM_EFFECT_UI           (UINT64_C(1) << 11)
#define REAPER_SEM_EFFECT_ALL          ((UINT64_C(1) << 12) - UINT64_C(1))

#define REAPER_SEM_CAP_BRIDGE_INVOKE      (UINT64_C(1) << 0)
#define REAPER_SEM_CAP_CLOCK_READ         (UINT64_C(1) << 1)
#define REAPER_SEM_CAP_CONSOLE_INPUT      (UINT64_C(1) << 2)
#define REAPER_SEM_CAP_CONSOLE_OUTPUT     (UINT64_C(1) << 3)
#define REAPER_SEM_CAP_FFI_INVOKE         (UINT64_C(1) << 4)
#define REAPER_SEM_CAP_FILESYSTEM_READ    (UINT64_C(1) << 5)
#define REAPER_SEM_CAP_FILESYSTEM_WRITE   (UINT64_C(1) << 6)
#define REAPER_SEM_CAP_HARDWARE_ACCESS    (UINT64_C(1) << 7)
#define REAPER_SEM_CAP_MEMORY_ALLOCATE    (UINT64_C(1) << 8)
#define REAPER_SEM_CAP_MEMORY_UNSAFE      (UINT64_C(1) << 9)
#define REAPER_SEM_CAP_NETWORK_CONNECT    (UINT64_C(1) << 10)
#define REAPER_SEM_CAP_PROCESS_SPAWN      (UINT64_C(1) << 11)
#define REAPER_SEM_CAP_RANDOM_READ        (UINT64_C(1) << 12)
#define REAPER_SEM_CAP_SECURITY_AUTHORIZE (UINT64_C(1) << 13)
#define REAPER_SEM_CAP_UI_UPDATE          (UINT64_C(1) << 14)
#define REAPER_SEM_CAP_ALL                ((UINT64_C(1) << 15) - UINT64_C(1))

#define REAPER_SEM_PROOF_TYPE       (UINT64_C(1) << 0)
#define REAPER_SEM_PROOF_EFFECT_ROW (UINT64_C(1) << 1)
#define REAPER_SEM_PROOF_OWNERSHIP  (UINT64_C(1) << 2)
#define REAPER_SEM_PROOF_CAPABILITY (UINT64_C(1) << 3)
#define REAPER_SEM_PROOF_ALL        ((UINT64_C(1) << 4) - UINT64_C(1))

#define REAPER_SEMANTIC_GATE_INIT {0}

typedef enum {
    REAPER_SEMANTIC_GATE_OK = 0,
    REAPER_SEMANTIC_GATE_INVALID_ARGUMENT = -1,
    REAPER_SEMANTIC_GATE_INVALID_STATE = -2,
    REAPER_SEMANTIC_GATE_INVALID_MASK = -3,
    REAPER_SEMANTIC_GATE_EFFECT_UNDECLARED = -4,
    REAPER_SEMANTIC_GATE_EFFECT_DENIED = -5,
    REAPER_SEMANTIC_GATE_CAPABILITY_DENIED = -6,
    REAPER_SEMANTIC_GATE_PROOF_MISSING = -7,
    REAPER_SEMANTIC_GATE_AFFINE_REUSED = -8
} ReaperSemanticGateStatus;

typedef struct {
    uint64_t declared_effects;
    uint64_t granted_effects;
    uint64_t granted_capabilities;
    uint64_t affine_capabilities;
    uint64_t verified_proofs;
} ReaperSemanticGateConfig;

typedef struct {
    uint64_t required_effects;
    uint64_t required_capabilities;
    uint64_t required_proofs;
    uint64_t affine_capability_uses;
} ReaperSemanticGateRequest;

typedef struct {
    ReaperSemanticGateConfig config;
    uint64_t consumed_affine_capabilities;
    uint32_t initialized;
} ReaperSemanticGate;

/*
 * Initialize gate storage with REAPER_SEMANTIC_GATE_INIT before calling init().
 * The host builds this config only after verifying source proofs and original
 * capability tokens. The gate validates the admitted mask contract; it does
 * not verify HMAC tokens or prove compiler facts. Each instance belongs to one
 * execution context and must be externally serialized.
 */
ReaperSemanticGateStatus reaper_semantic_gate_init(
    ReaperSemanticGate *gate,
    const ReaperSemanticGateConfig *config
);

ReaperSemanticGateStatus reaper_semantic_gate_authorize(
    ReaperSemanticGate *gate,
    const ReaperSemanticGateRequest *request
);

#ifdef __cplusplus
}
#endif

#endif
