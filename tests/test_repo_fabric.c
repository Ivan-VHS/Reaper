#include "reaper/repo_fabric.h"
#include "reaper/sha256.h"

#include <assert.h>
#include <string.h>

static int accept_test_signature(
    void *context,
    const char *key_id,
    const void *payload,
    size_t payload_length,
    const uint8_t *signature,
    size_t signature_length
) {
    (void)context;
    return strcmp(key_id, "release-key") == 0 &&
        payload != NULL && payload_length == 3u &&
        memcmp(payload, "abc", 3u) == 0 &&
        signature != NULL && signature_length == 6u &&
        memcmp(signature, "signed", 6u) == 0;
}

static int reject_test_signature(
    void *context,
    const char *key_id,
    const void *payload,
    size_t payload_length,
    const uint8_t *signature,
    size_t signature_length
) {
    (void)context; (void)key_id; (void)payload;
    (void)payload_length; (void)signature; (void)signature_length;
    return 0;
}

int main(void) {
    const uint8_t signature[] = {'s','i','g','n','e','d'};
    char raw_digest[65];
    char object_id[REAPER_REPO_DIGEST_HEX_CAPACITY];
    char repeated_id[REAPER_REPO_DIGEST_HEX_CAPACITY];
    char invalid_digest[REAPER_REPO_DIGEST_HEX_CAPACITY] = "short";

    assert(reaper_sha256_buffer("abc", 3u, raw_digest));
    assert(reaper_repo_object_id("abc", 3u, object_id) == REAPER_REPO_FABRIC_OK);
    assert(reaper_repo_object_id("abc", 3u, repeated_id) == REAPER_REPO_FABRIC_OK);
    assert(strcmp(object_id, repeated_id) == 0);
    assert(strcmp(object_id, raw_digest) != 0);

    assert(reaper_repo_attestation_verify("release-key", "abc", 3u,
        raw_digest, signature, sizeof signature, accept_test_signature, NULL) ==
        REAPER_REPO_FABRIC_OK);
    assert(reaper_repo_attestation_verify("release-key", "changed", 7u,
        raw_digest, signature, sizeof signature, accept_test_signature, NULL) ==
        REAPER_REPO_FABRIC_DIGEST_MISMATCH);
    assert(reaper_repo_attestation_verify("release-key", "abc", 3u,
        raw_digest, signature, sizeof signature, reject_test_signature, NULL) ==
        REAPER_REPO_FABRIC_SIGNATURE_INVALID);
    assert(reaper_repo_attestation_verify("release-key", "abc", 3u,
        raw_digest, signature, sizeof signature, NULL, NULL) ==
        REAPER_REPO_FABRIC_PROVIDER_UNAVAILABLE);
    assert(reaper_repo_attestation_verify("", "abc", 3u,
        raw_digest, signature, sizeof signature, accept_test_signature, NULL) ==
        REAPER_REPO_FABRIC_INVALID_ARGUMENT);
    assert(reaper_repo_attestation_verify("release-key", "abc", 3u,
        invalid_digest, signature, sizeof signature, accept_test_signature, NULL) ==
        REAPER_REPO_FABRIC_INVALID_ARGUMENT);
    return 0;
}
