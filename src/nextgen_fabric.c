#include "reaper/nextgen_fabric.h"

#include <stddef.h>

static size_t frontier_text_length(const char *value, size_t capacity) {
    size_t length = 0U;
    if (value == NULL) return capacity;
    while (length < capacity && value[length] != '\0') ++length;
    return length;
}

static int frontier_text_valid(const char *value, size_t capacity) {
    const size_t length = frontier_text_length(value, capacity);
    if (length == 0U || length == capacity) return 0;
    for (size_t index = 0U; index < length; ++index) {
        const unsigned char ch = (unsigned char)value[index];
        if (ch < 0x20U || ch > 0x7eU) return 0;
    }
    return 1;
}

static int frontier_identifier_valid(const char *value, size_t capacity) {
    const size_t length = frontier_text_length(value, capacity);
    if (length == 0U || length == capacity) return 0;
    for (size_t index = 0U; index < length; ++index) {
        const unsigned char ch = (unsigned char)value[index];
        const int letter = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
        const int digit = ch >= '0' && ch <= '9';
        const int punctuation = ch == '.' || ch == '_' || ch == '-';
        if (!(letter || digit || punctuation)) return 0;
        if (index == 0U && !letter) return 0;
    }
    return 1;
}

static int frontier_sha256_valid(const char *digest) {
    if (frontier_text_length(digest, REAPER_FRONTIER_SHA256_HEX_LENGTH + 1U) !=
        REAPER_FRONTIER_SHA256_HEX_LENGTH) {
        return 0;
    }
    for (size_t index = 0U; index < REAPER_FRONTIER_SHA256_HEX_LENGTH; ++index) {
        const unsigned char ch = (unsigned char)digest[index];
        const int decimal = ch >= '0' && ch <= '9';
        const int lower_hex = ch >= 'a' && ch <= 'f';
        const int upper_hex = ch >= 'A' && ch <= 'F';
        if (!(decimal || lower_hex || upper_hex)) return 0;
    }
    return 1;
}

const char *reaper_frontier_domain_name(ReaperFrontierDomain domain) {
    switch (domain) {
        case REAPER_FRONTIER_DOMAIN_SEMANTICS: return "semantics";
        case REAPER_FRONTIER_DOMAIN_STREAMING: return "streaming";
        case REAPER_FRONTIER_DOMAIN_NEURAL: return "neural";
        case REAPER_FRONTIER_DOMAIN_TENSOR: return "tensor";
        case REAPER_FRONTIER_DOMAIN_CRYPTO: return "crypto";
        case REAPER_FRONTIER_DOMAIN_PROOF: return "proof";
        case REAPER_FRONTIER_DOMAIN_HARDWARE: return "hardware";
        case REAPER_FRONTIER_DOMAIN_MEMORY: return "memory";
        case REAPER_FRONTIER_DOMAIN_MACHINE_CODE: return "machine-code";
        case REAPER_FRONTIER_DOMAIN_VERIFICATION: return "verification";
        case REAPER_FRONTIER_DOMAIN_SECURITY: return "security";
        case REAPER_FRONTIER_DOMAIN_DELIVERY: return "delivery";
    }
    return "unknown";
}

const char *reaper_frontier_stage_name(ReaperFrontierStage stage) {
    switch (stage) {
        case REAPER_FRONTIER_STAGE_SPECIFIED: return "specified";
        case REAPER_FRONTIER_STAGE_PARSED: return "parsed";
        case REAPER_FRONTIER_STAGE_TYPED: return "typed";
        case REAPER_FRONTIER_STAGE_VERIFIED: return "verified";
        case REAPER_FRONTIER_STAGE_LOWERED: return "lowered";
        case REAPER_FRONTIER_STAGE_EXECUTED: return "executed";
    }
    return "unknown";
}

ReaperSemanticStatus reaper_frontier_profile_validate(
    const ReaperFrontierProfile *profile
) {
    if (profile == NULL ||
        !frontier_identifier_valid(profile->profile_id, 96U) ||
        !frontier_text_valid(profile->display_name, 128U) ||
        profile->domain < REAPER_FRONTIER_DOMAIN_SEMANTICS ||
        profile->domain > REAPER_FRONTIER_DOMAIN_DELIVERY ||
        profile->stage < REAPER_FRONTIER_STAGE_SPECIFIED ||
        profile->stage > REAPER_FRONTIER_STAGE_EXECUTED ||
        profile->claims_hardware_execution > 1U ||
        profile->claims_speedup > 1U) {
        return REAPER_SEMANTIC_INVALID_ARGUMENT;
    }

    if (((profile->required_effects | profile->granted_effects) &
         ~REAPER_FRONTIER_EFFECT_KNOWN_MASK) != 0U ||
        ((profile->required_target_features | profile->available_target_features) &
         ~REAPER_FRONTIER_TARGET_KNOWN_MASK) != 0U) {
        return REAPER_SEMANTIC_INVALID_ARGUMENT;
    }

    if ((profile->required_effects & profile->granted_effects) !=
        profile->required_effects) {
        return REAPER_SEMANTIC_PERMISSION_DENIED;
    }

    if ((profile->required_target_features & profile->available_target_features) !=
        profile->required_target_features) {
        return REAPER_SEMANTIC_TARGET_UNSUPPORTED;
    }

    const int has_target = frontier_identifier_valid(profile->target_profile_id, 96U);
    if ((profile->required_target_features != 0U && !has_target) ||
        (profile->stage >= REAPER_FRONTIER_STAGE_LOWERED && !has_target)) {
        return REAPER_SEMANTIC_INVALID_CONTRACT;
    }

    if (profile->stage >= REAPER_FRONTIER_STAGE_VERIFIED) {
        if (!frontier_identifier_valid(profile->verifier_id, 96U) ||
            !frontier_sha256_valid(profile->evidence_sha256)) {
            return REAPER_SEMANTIC_EVIDENCE_REQUIRED;
        }
    } else if (profile->evidence_sha256 != NULL &&
               profile->evidence_sha256[0] != '\0' &&
               !frontier_sha256_valid(profile->evidence_sha256)) {
        return REAPER_SEMANTIC_INVALID_CONTRACT;
    }

    if (profile->stage >= REAPER_FRONTIER_STAGE_EXECUTED &&
        !frontier_identifier_valid(profile->execution_receipt_id, 96U)) {
        return REAPER_SEMANTIC_EVIDENCE_REQUIRED;
    }

    if (profile->claims_hardware_execution != 0U &&
        (profile->stage != REAPER_FRONTIER_STAGE_EXECUTED || !has_target ||
         !frontier_identifier_valid(profile->execution_receipt_id, 96U))) {
        return REAPER_SEMANTIC_INVALID_CONTRACT;
    }

    if (profile->claims_speedup != 0U &&
        (profile->stage != REAPER_FRONTIER_STAGE_EXECUTED ||
         !frontier_identifier_valid(profile->benchmark_id, 96U) ||
         !frontier_identifier_valid(profile->baseline_id, 96U))) {
        return REAPER_SEMANTIC_INVALID_CONTRACT;
    }

    return REAPER_SEMANTIC_OK;
}
