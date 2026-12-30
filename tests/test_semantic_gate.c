#include "reaper/semantic_gate.h"

#include <assert.h>
#include <stdio.h>

static ReaperSemanticGateConfig valid_config(void) {
    ReaperSemanticGateConfig config;
    config.declared_effects = REAPER_SEM_EFFECT_FILESYSTEM | REAPER_SEM_EFFECT_MEMORY;
    config.granted_effects = REAPER_SEM_EFFECT_FILESYSTEM | REAPER_SEM_EFFECT_MEMORY;
    config.granted_capabilities = REAPER_SEM_CAP_FILESYSTEM_READ | REAPER_SEM_CAP_MEMORY_ALLOCATE;
    config.affine_capabilities = REAPER_SEM_CAP_FILESYSTEM_READ;
    config.verified_proofs = REAPER_SEM_PROOF_TYPE | REAPER_SEM_PROOF_EFFECT_ROW |
                             REAPER_SEM_PROOF_OWNERSHIP | REAPER_SEM_PROOF_CAPABILITY;
    return config;
}

static void accepts_verified_effect_and_capability_request(void) {
    ReaperSemanticGate gate = REAPER_SEMANTIC_GATE_INIT;
    ReaperSemanticGateConfig config = valid_config();
    ReaperSemanticGateRequest request = {
        REAPER_SEM_EFFECT_FILESYSTEM,
        REAPER_SEM_CAP_FILESYSTEM_READ,
        REAPER_SEM_PROOF_TYPE | REAPER_SEM_PROOF_EFFECT_ROW | REAPER_SEM_PROOF_CAPABILITY,
        REAPER_SEM_CAP_FILESYSTEM_READ
    };
    assert(reaper_semantic_gate_init(&gate, &config) == REAPER_SEMANTIC_GATE_OK);
    assert(reaper_semantic_gate_authorize(&gate, &request) == REAPER_SEMANTIC_GATE_OK);
    assert(gate.consumed_affine_capabilities == REAPER_SEM_CAP_FILESYSTEM_READ);
}

static void rejects_undeclared_and_ungranted_effects(void) {
    ReaperSemanticGate gate;
    ReaperSemanticGateConfig config = valid_config();
    ReaperSemanticGateRequest request = { REAPER_SEM_EFFECT_NETWORK, 0U, 0U, 0U };
    assert(reaper_semantic_gate_init(&gate, &config) == REAPER_SEMANTIC_GATE_OK);
    assert(reaper_semantic_gate_authorize(&gate, &request) == REAPER_SEMANTIC_GATE_EFFECT_UNDECLARED);
    config.declared_effects |= REAPER_SEM_EFFECT_NETWORK;
    assert(reaper_semantic_gate_init(&gate, &config) == REAPER_SEMANTIC_GATE_OK);
    assert(reaper_semantic_gate_authorize(&gate, &request) == REAPER_SEMANTIC_GATE_EFFECT_DENIED);
}

static void rejects_missing_capabilities_and_proofs(void) {
    ReaperSemanticGate gate;
    ReaperSemanticGateConfig config = valid_config();
    ReaperSemanticGateRequest request = { 0U, REAPER_SEM_CAP_PROCESS_SPAWN, 0U, 0U };
    assert(reaper_semantic_gate_init(&gate, &config) == REAPER_SEMANTIC_GATE_OK);
    assert(reaper_semantic_gate_authorize(&gate, &request) == REAPER_SEMANTIC_GATE_CAPABILITY_DENIED);
    request.required_capabilities = 0U;
    request.required_proofs = REAPER_SEM_PROOF_CAPABILITY;
    config.verified_proofs &= ~REAPER_SEM_PROOF_CAPABILITY;
    assert(reaper_semantic_gate_init(&gate, &config) == REAPER_SEMANTIC_GATE_OK);
    assert(reaper_semantic_gate_authorize(&gate, &request) == REAPER_SEMANTIC_GATE_PROOF_MISSING);
}

static void affine_tokens_are_consumed_once_and_only_after_admission(void) {
    ReaperSemanticGate gate;
    ReaperSemanticGateConfig config = valid_config();
    ReaperSemanticGateRequest request = {
        0U, REAPER_SEM_CAP_FILESYSTEM_READ, 0U, REAPER_SEM_CAP_FILESYSTEM_READ
    };
    request.required_proofs = REAPER_SEM_PROOF_CAPABILITY;
    config.verified_proofs &= ~REAPER_SEM_PROOF_CAPABILITY;
    assert(reaper_semantic_gate_init(&gate, &config) == REAPER_SEMANTIC_GATE_OK);
    assert(reaper_semantic_gate_authorize(&gate, &request) == REAPER_SEMANTIC_GATE_PROOF_MISSING);
    assert(gate.consumed_affine_capabilities == 0U);
    request.required_proofs = 0U;
    assert(reaper_semantic_gate_authorize(&gate, &request) == REAPER_SEMANTIC_GATE_OK);
    assert(reaper_semantic_gate_authorize(&gate, &request) == REAPER_SEMANTIC_GATE_AFFINE_REUSED);
}

static void rejects_invalid_masks_and_bad_state(void) {
    ReaperSemanticGate gate;
    ReaperSemanticGateConfig config = valid_config();
    ReaperSemanticGateRequest request = { 0U, 0U, 0U, 0U };
    config.affine_capabilities = REAPER_SEM_CAP_PROCESS_SPAWN;
    assert(reaper_semantic_gate_init(&gate, &config) == REAPER_SEMANTIC_GATE_INVALID_MASK);
    assert(reaper_semantic_gate_authorize(&gate, &request) == REAPER_SEMANTIC_GATE_INVALID_STATE);
    config = valid_config();
    config.declared_effects |= UINT64_C(1) << 63;
    assert(reaper_semantic_gate_init(&gate, &config) == REAPER_SEMANTIC_GATE_INVALID_MASK);
    assert(reaper_semantic_gate_init(NULL, &config) == REAPER_SEMANTIC_GATE_INVALID_ARGUMENT);
    assert(reaper_semantic_gate_authorize(&gate, NULL) == REAPER_SEMANTIC_GATE_INVALID_ARGUMENT);
}

int main(void) {
    accepts_verified_effect_and_capability_request();
    rejects_undeclared_and_ungranted_effects();
    rejects_missing_capabilities_and_proofs();
    affine_tokens_are_consumed_once_and_only_after_admission();
    rejects_invalid_masks_and_bad_state();
    puts("Reaper semantic security gate tests: 5 groups passed");
    return 0;
}
