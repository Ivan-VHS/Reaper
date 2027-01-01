#ifndef REAPER_FEDERATION_GATE_H
#define REAPER_FEDERATION_GATE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_FEDERATION_DIGEST_HEX_LENGTH 64u
#define REAPER_FEDERATION_PATH_MAX 512u

#define REAPER_FEDERATION_EVIDENCE_SCHEMA_VALIDATED (1u << 0)
#define REAPER_FEDERATION_EVIDENCE_ADAPTER_AVAILABLE (1u << 1)
#define REAPER_FEDERATION_EVIDENCE_CONFORMANCE_PASSED (1u << 2)
#define REAPER_FEDERATION_EVIDENCE_SANDBOX_CONFIRMED (1u << 3)
#define REAPER_FEDERATION_EVIDENCE_RUNTIME_SMOKE_PASSED (1u << 4)
#define REAPER_FEDERATION_EVIDENCE_EXPLICIT_CONSENT (1u << 5)
#define REAPER_FEDERATION_EVIDENCE_REQUIRED \
    (REAPER_FEDERATION_EVIDENCE_SCHEMA_VALIDATED | \
     REAPER_FEDERATION_EVIDENCE_ADAPTER_AVAILABLE | \
     REAPER_FEDERATION_EVIDENCE_CONFORMANCE_PASSED | \
     REAPER_FEDERATION_EVIDENCE_SANDBOX_CONFIRMED | \
     REAPER_FEDERATION_EVIDENCE_RUNTIME_SMOKE_PASSED | \
     REAPER_FEDERATION_EVIDENCE_EXPLICIT_CONSENT)
#define REAPER_FEDERATION_EVIDENCE_KNOWN REAPER_FEDERATION_EVIDENCE_REQUIRED

#define REAPER_FEDERATION_EFFECT_FILE_READ (1u << 0)
#define REAPER_FEDERATION_EFFECT_FILE_WRITE (1u << 1)
#define REAPER_FEDERATION_EFFECT_PROCESS_SPAWN (1u << 2)
#define REAPER_FEDERATION_EFFECT_NETWORK (1u << 3)
#define REAPER_FEDERATION_EFFECT_HARDWARE_READ (1u << 4)
#define REAPER_FEDERATION_EFFECT_HARDWARE_WRITE (1u << 5)
#define REAPER_FEDERATION_EFFECT_AUDIO_RENDER (1u << 6)
#define REAPER_FEDERATION_EFFECT_DEVICE_INSPECT (1u << 7)
#define REAPER_FEDERATION_EFFECT_KERNEL_PRIVILEGE (1u << 8)
#define REAPER_FEDERATION_EFFECT_MERGE_REQUEST (1u << 9)
#define REAPER_FEDERATION_EFFECT_KNOWN ((1u << 10) - 1u)

typedef enum {
    REAPER_FEDERATION_OK = 0,
    REAPER_FEDERATION_INVALID_ARGUMENT,
    REAPER_FEDERATION_INVALID_REPOSITORY,
    REAPER_FEDERATION_INVALID_SOURCE_PATH,
    REAPER_FEDERATION_INVALID_DIGEST,
    REAPER_FEDERATION_VERSION_MISMATCH,
    REAPER_FEDERATION_EVIDENCE_INCOMPLETE,
    REAPER_FEDERATION_EFFECT_NOT_GRANTED
} ReaperFederationStatus;

typedef struct {
    const char *repository;
    const char *source_path;
    const char *contract_sha256;
    uint32_t contract_version;
    uint32_t adapter_version;
    uint32_t evidence_flags;
    uint32_t requested_effects;
    uint32_t granted_effects;
    uint8_t adapter_declared;
} ReaperFederationCandidate;

typedef struct {
    ReaperFederationStatus status;
    uint32_t missing_evidence;
    uint32_t missing_effects;
    uint8_t execution_admitted;
} ReaperFederationDecision;

/* Pure metadata evaluation only: this API never loads or executes an adapter. */
ReaperFederationStatus reaper_federation_evaluate(
    const ReaperFederationCandidate *candidate,
    ReaperFederationDecision *decision
);
const char *reaper_federation_status_name(ReaperFederationStatus status);

#ifdef __cplusplus
}
#endif
#endif
