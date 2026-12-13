#include "reaper/repo_fabric.h"
#include "reaper/sha256.h"

#include <string.h>

static int decode_digest(
    const char text[REAPER_REPO_DIGEST_HEX_CAPACITY],
    uint8_t digest[32]
) {
    size_t index;
    if (text == NULL || digest == NULL) return 0;
    for (index = 0u; index < REAPER_REPO_DIGEST_HEX_CAPACITY; ++index) {
        if (text[index] == '\\0') {
            if (index != REAPER_REPO_DIGEST_HEX_CAPACITY - 1u) return 0;
            break;
        }
    }
    if (index != REAPER_REPO_DIGEST_HEX_CAPACITY - 1u) return 0;
    for (index = 0u; index < 32u; ++index) {
        const unsigned char high = (unsigned char)text[index * 2u];
        const unsigned char low = (unsigned char)text[index * 2u + 1u];
        unsigned high_value;
        unsigned low_value;

        if (high >= '0' && high <= '9') high_value = (unsigned)(high - '0');
        else if (high >= 'a' && high <= 'f') high_value = (unsigned)(high - 'a' + 10u);
        else if (high >= 'A' && high <= 'F') high_value = (unsigned)(high - 'A' + 10u);
        else return 0;

        if (low >= '0' && low <= '9') low_value = (unsigned)(low - '0');
        else if (low >= 'a' && low <= 'f') low_value = (unsigned)(low - 'a' + 10u);
        else if (low >= 'A' && low <= 'F') low_value = (unsigned)(low - 'A' + 10u);
        else return 0;

        digest[index] = (uint8_t)((high_value << 4u) | low_value);
    }
    return text[64] == '\0';
}

static int digest_equal(const uint8_t *left, const uint8_t *right, size_t length) {
    unsigned difference = 0u;
    size_t index;
    for (index = 0u; index < length; ++index)
        difference |= (unsigned)(left[index] ^ right[index]);
    return difference == 0u;
}

ReaperRepoFabricStatus reaper_repo_object_id(
    const void *payload,
    size_t payload_length,
    char out_id[REAPER_REPO_DIGEST_HEX_CAPACITY]
) {
    static const unsigned char domain[] = "REAPER-CAS-V1";
    unsigned char encoded_length[8];
    unsigned char digest[32];
    ReaperSha256Context context;
    uint64_t length_value;
    size_t index;

    if (out_id == NULL || (payload_length > 0u && payload == NULL) ||
        (uintmax_t)payload_length > (uintmax_t)(UINT64_MAX / UINT64_C(8)))
        return REAPER_REPO_FABRIC_INVALID_ARGUMENT;

    length_value = (uint64_t)payload_length;
    for (index = 0u; index < sizeof encoded_length; ++index)
        encoded_length[7u - index] = (unsigned char)(length_value >> (index * 8u));

    reaper_sha256_init(&context);
    if (!reaper_sha256_update(&context, domain, sizeof domain) ||
        !reaper_sha256_update(&context, encoded_length, sizeof encoded_length) ||
        !reaper_sha256_update(&context, payload, payload_length)) {
        memset(&context, 0, sizeof context);
        return REAPER_REPO_FABRIC_INVALID_ARGUMENT;
    }
    reaper_sha256_final(&context, digest);
    reaper_sha256_hex(digest, out_id);
    memset(digest, 0, sizeof digest);
    return REAPER_REPO_FABRIC_OK;
}

ReaperRepoFabricStatus reaper_repo_attestation_verify(
    const char *key_id,
    const void *payload,
    size_t payload_length,
    const char expected_sha256[REAPER_REPO_DIGEST_HEX_CAPACITY],
    const uint8_t *signature,
    size_t signature_length,
    ReaperRepoSignatureVerifier verifier,
    void *verifier_context
) {
    uint8_t expected[32];
    uint8_t actual[32];
    char actual_hex[REAPER_REPO_DIGEST_HEX_CAPACITY];

    if (key_id == NULL || key_id[0] == '\0' || expected_sha256 == NULL ||
        (payload_length > 0u && payload == NULL) ||
        signature == NULL || signature_length == 0u)
        return REAPER_REPO_FABRIC_INVALID_ARGUMENT;

    if (verifier == NULL) return REAPER_REPO_FABRIC_PROVIDER_UNAVAILABLE;
    if (!decode_digest(expected_sha256, expected) ||
        !reaper_sha256_buffer(payload, payload_length, actual_hex) ||
        !decode_digest(actual_hex, actual))
        return REAPER_REPO_FABRIC_INVALID_ARGUMENT;

    if (!digest_equal(expected, actual, sizeof expected)) {
        memset(expected, 0, sizeof expected);
        memset(actual, 0, sizeof actual);
        memset(actual_hex, 0, sizeof actual_hex);
        return REAPER_REPO_FABRIC_DIGEST_MISMATCH;
    }
    memset(expected, 0, sizeof expected);
    memset(actual, 0, sizeof actual);
    memset(actual_hex, 0, sizeof actual_hex);

    if (verifier(verifier_context, key_id, payload, payload_length,
                 signature, signature_length) == 0)
        return REAPER_REPO_FABRIC_SIGNATURE_INVALID;

    return REAPER_REPO_FABRIC_OK;
}
