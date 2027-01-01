#ifndef REAPER_REPO_FABRIC_H
#define REAPER_REPO_FABRIC_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_REPO_DIGEST_HEX_CAPACITY 65u

typedef enum ReaperRepoFabricStatus {
    REAPER_REPO_FABRIC_OK = 0,
    REAPER_REPO_FABRIC_INVALID_ARGUMENT = -1,
    REAPER_REPO_FABRIC_DIGEST_MISMATCH = -2,
    REAPER_REPO_FABRIC_PROVIDER_UNAVAILABLE = -3,
    REAPER_REPO_FABRIC_SIGNATURE_INVALID = -4
} ReaperRepoFabricStatus;

typedef int (*ReaperRepoSignatureVerifier)(
    void *context,
    const char *key_id,
    const void *payload,
    size_t payload_length,
    const uint8_t *signature,
    size_t signature_length
);

/* Domain-separated REAPER-CAS-V1 identifier over an immutable byte sequence. */
ReaperRepoFabricStatus reaper_repo_object_id(
    const void *payload,
    size_t payload_length,
    char out_id[REAPER_REPO_DIGEST_HEX_CAPACITY]
);

/* Checks the payload digest, then delegates authenticity to a real trusted provider. */
ReaperRepoFabricStatus reaper_repo_attestation_verify(
    const char *key_id,
    const void *payload,
    size_t payload_length,
    const char expected_sha256[REAPER_REPO_DIGEST_HEX_CAPACITY],
    const uint8_t *signature,
    size_t signature_length,
    ReaperRepoSignatureVerifier verifier,
    void *verifier_context
);

#ifdef __cplusplus
}
#endif
#endif
