#include "reaper/federation_gate.h"

#include <stddef.h>

#define REAPER_OWNER_MAX 39u
#define REAPER_REPOSITORY_MAX 100u
#define REAPER_FEDERATION_NAME_MAX (REAPER_OWNER_MAX + 1u + REAPER_REPOSITORY_MAX)

static size_t bounded_length(const char *text, size_t maximum) {
    size_t length = 0u;
    if (text == NULL) return maximum + 1u;
    while (length <= maximum && text[length] != '\0') ++length;
    return length;
}

static int is_ascii_alnum(unsigned char value) {
    return (value >= (unsigned char)'a' && value <= (unsigned char)'z') ||
           (value >= (unsigned char)'A' && value <= (unsigned char)'Z') ||
           (value >= (unsigned char)'0' && value <= (unsigned char)'9');
}

static int is_name_character(unsigned char value) {
    return is_ascii_alnum(value) || value == (unsigned char)'-' ||
           value == (unsigned char)'_' || value == (unsigned char)'.';
}

static int valid_repository(const char *repository) {
    size_t length, index, separator = 0u;
    if (repository == NULL) return 0;
    length = bounded_length(repository, REAPER_FEDERATION_NAME_MAX);
    if (length < 3u || length > REAPER_FEDERATION_NAME_MAX) return 0;
    for (index = 0u; index < length; ++index) {
        const unsigned char value = (unsigned char)repository[index];
        if (value == (unsigned char)'/') {
            if (separator != 0u || index == 0u || index + 1u == length ||
                index > REAPER_OWNER_MAX || length - index - 1u > REAPER_REPOSITORY_MAX)
                return 0;
            separator = index + 1u;
        } else if (!is_name_character(value)) {
            return 0;
        }
    }
    if (separator == 0u) return 0;
    if ((separator - 1u == 1u && repository[0] == '.') ||
        (separator - 1u == 2u && repository[0] == '.' && repository[1] == '.') ||
        (length - separator == 1u && repository[separator] == '.') ||
        (length - separator == 2u && repository[separator] == '.' && repository[separator + 1u] == '.'))
        return 0;
    return 1;
}

static int valid_source_path(const char *path) {
    size_t length, index, component_length = 0u;
    if (path == NULL) return 0;
    length = bounded_length(path, REAPER_FEDERATION_PATH_MAX - 1u);
    if (length == 0u || length >= REAPER_FEDERATION_PATH_MAX) return 0;
    if (path[0] == '/' || path[0] == '\\') return 0;
    for (index = 0u; index <= length; ++index) {
        const unsigned char value = (unsigned char)path[index];
        if (value == (unsigned char)'/' || value == (unsigned char)'\0') {
            if (component_length == 0u) return 0;
            if ((component_length == 1u && path[index - 1u] == '.') ||
                (component_length == 2u && path[index - 1u] == '.' && path[index - 2u] == '.'))
                return 0;
            component_length = 0u;
        } else {
            if (value < 0x20u || value == 0x7fu || value == (unsigned char)'\\' ||
                value == (unsigned char)':')
                return 0;
            ++component_length;
        }
    }
    return 1;
}

static int valid_digest(const char *digest) {
    size_t index;
    if (digest == NULL || bounded_length(digest, REAPER_FEDERATION_DIGEST_HEX_LENGTH) !=
                              REAPER_FEDERATION_DIGEST_HEX_LENGTH)
        return 0;
    for (index = 0u; index < REAPER_FEDERATION_DIGEST_HEX_LENGTH; ++index) {
        const unsigned char value = (unsigned char)digest[index];
        if (!((value >= (unsigned char)'0' && value <= (unsigned char)'9') ||
              (value >= (unsigned char)'a' && value <= (unsigned char)'f') ||
              (value >= (unsigned char)'A' && value <= (unsigned char)'F')))
            return 0;
    }
    return 1;
}

static void clear_decision(ReaperFederationDecision *decision) {
    decision->status = REAPER_FEDERATION_INVALID_ARGUMENT;
    decision->missing_evidence = REAPER_FEDERATION_EVIDENCE_REQUIRED;
    decision->missing_effects = 0u;
    decision->execution_admitted = 0u;
}

ReaperFederationStatus reaper_federation_evaluate(
    const ReaperFederationCandidate *candidate,
    ReaperFederationDecision *decision
) {
    uint32_t missing_evidence, missing_effects;

    if (decision == NULL) return REAPER_FEDERATION_INVALID_ARGUMENT;
    clear_decision(decision);
    if (candidate == NULL || candidate->contract_version == 0u ||
        candidate->adapter_declared > 1u ||
        (candidate->evidence_flags & ~REAPER_FEDERATION_EVIDENCE_KNOWN) != 0u ||
        (candidate->requested_effects & ~REAPER_FEDERATION_EFFECT_KNOWN) != 0u ||
        (candidate->granted_effects & ~REAPER_FEDERATION_EFFECT_KNOWN) != 0u)
        return decision->status;

    if (!valid_repository(candidate->repository)) {
        decision->status = REAPER_FEDERATION_INVALID_REPOSITORY;
        return decision->status;
    }
    if (!valid_source_path(candidate->source_path)) {
        decision->status = REAPER_FEDERATION_INVALID_SOURCE_PATH;
        return decision->status;
    }
    if (!valid_digest(candidate->contract_sha256)) {
        decision->status = REAPER_FEDERATION_INVALID_DIGEST;
        return decision->status;
    }
    if (candidate->adapter_declared != 0u &&
        (candidate->adapter_version == 0u ||
         candidate->adapter_version != candidate->contract_version)) {
        decision->status = REAPER_FEDERATION_VERSION_MISMATCH;
        return decision->status;
    }

    missing_evidence = REAPER_FEDERATION_EVIDENCE_REQUIRED & ~candidate->evidence_flags;
    missing_effects = candidate->requested_effects & ~candidate->granted_effects;
    decision->missing_evidence = missing_evidence;
    decision->missing_effects = missing_effects;
    if (missing_evidence != 0u) {
        decision->status = REAPER_FEDERATION_EVIDENCE_INCOMPLETE;
        return decision->status;
    }
    if (missing_effects != 0u) {
        decision->status = REAPER_FEDERATION_EFFECT_NOT_GRANTED;
        return decision->status;
    }

    decision->status = REAPER_FEDERATION_OK;
    decision->missing_evidence = 0u;
    decision->missing_effects = 0u;
    decision->execution_admitted = 1u;
    return decision->status;
}

const char *reaper_federation_status_name(ReaperFederationStatus status) {
    switch (status) {
        case REAPER_FEDERATION_OK: return "ok";
        case REAPER_FEDERATION_INVALID_ARGUMENT: return "invalid-argument";
        case REAPER_FEDERATION_INVALID_REPOSITORY: return "invalid-repository";
        case REAPER_FEDERATION_INVALID_SOURCE_PATH: return "invalid-source-path";
        case REAPER_FEDERATION_INVALID_DIGEST: return "invalid-digest";
        case REAPER_FEDERATION_VERSION_MISMATCH: return "version-mismatch";
        case REAPER_FEDERATION_EVIDENCE_INCOMPLETE: return "evidence-incomplete";
        case REAPER_FEDERATION_EFFECT_NOT_GRANTED: return "effect-not-granted";
        default: return "unknown-status";
    }
}
