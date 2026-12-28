#include "reaper/semantic_gate.h"

#define REAPER_SEMANTIC_GATE_INITIALIZED UINT32_C(0x53454d31)

ReaperSemanticGateStatus reaper_semantic_gate_init(
    ReaperSemanticGate *gate,
    const ReaperSemanticGateConfig *config
) {
    if (gate == 0 || config == 0) {
        return REAPER_SEMANTIC_GATE_INVALID_ARGUMENT;
    }
    if ((config->declared_effects & ~REAPER_SEM_EFFECT_ALL) != 0U ||
        (config->granted_effects & ~REAPER_SEM_EFFECT_ALL) != 0U ||
        (config->granted_capabilities & ~REAPER_SEM_CAP_ALL) != 0U ||
        (config->affine_capabilities & ~REAPER_SEM_CAP_ALL) != 0U ||
        (config->verified_proofs & ~REAPER_SEM_PROOF_ALL) != 0U ||
        (config->affine_capabilities & ~config->granted_capabilities) != 0U) {
        return REAPER_SEMANTIC_GATE_INVALID_MASK;
    }

    gate->config = *config;
    gate->consumed_affine_capabilities = 0U;
    gate->initialized = REAPER_SEMANTIC_GATE_INITIALIZED;
    return REAPER_SEMANTIC_GATE_OK;
}

ReaperSemanticGateStatus reaper_semantic_gate_authorize(
    ReaperSemanticGate *gate,
    const ReaperSemanticGateRequest *request
) {
    if (gate == 0 || request == 0) {
        return REAPER_SEMANTIC_GATE_INVALID_ARGUMENT;
    }
    if (gate->initialized != REAPER_SEMANTIC_GATE_INITIALIZED) {
        return REAPER_SEMANTIC_GATE_INVALID_STATE;
    }
    if ((request->required_effects & ~REAPER_SEM_EFFECT_ALL) != 0U ||
        (request->required_capabilities & ~REAPER_SEM_CAP_ALL) != 0U ||
        (request->required_proofs & ~REAPER_SEM_PROOF_ALL) != 0U ||
        (request->affine_capability_uses & ~REAPER_SEM_CAP_ALL) != 0U ||
        (request->affine_capability_uses & ~request->required_capabilities) != 0U) {
        return REAPER_SEMANTIC_GATE_INVALID_MASK;
    }
    if ((request->required_effects & ~gate->config.declared_effects) != 0U) {
        return REAPER_SEMANTIC_GATE_EFFECT_UNDECLARED;
    }
    if ((request->required_effects & ~gate->config.granted_effects) != 0U) {
        return REAPER_SEMANTIC_GATE_EFFECT_DENIED;
    }
    if ((request->required_capabilities & ~gate->config.granted_capabilities) != 0U) {
        return REAPER_SEMANTIC_GATE_CAPABILITY_DENIED;
    }
    if ((request->required_proofs & ~gate->config.verified_proofs) != 0U) {
        return REAPER_SEMANTIC_GATE_PROOF_MISSING;
    }
    if ((request->affine_capability_uses & ~gate->config.affine_capabilities) != 0U) {
        return REAPER_SEMANTIC_GATE_CAPABILITY_DENIED;
    }
    if ((request->affine_capability_uses & gate->consumed_affine_capabilities) != 0U) {
        return REAPER_SEMANTIC_GATE_AFFINE_REUSED;
    }

    /* Commit affine consumption only after every admission check succeeds. */
    gate->consumed_affine_capabilities |= request->affine_capability_uses;
    return REAPER_SEMANTIC_GATE_OK;
}
