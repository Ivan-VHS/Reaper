#include "reaper/bootstrap_evidence.h"
#include "reaper/sha256.h"
#include <stdio.h>
#include <string.h>
#define BOOTSTRAP_IO_CHUNK 65536u

static int valid_sha256_hex(const char *value) {
    size_t index;
    if (value == NULL || strlen(value) != 64u) return 0;
    for (index = 0u; index < 64u; ++index) {
        const char c = value[index];
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return 0;
    }
    return 1;
}

int reaper_bootstrap_sha256_file(const char *path, char digest_hex[65], uint64_t *file_bytes) {
    FILE *file;
    ReaperSha256Context context;
    uint8_t buffer[BOOTSTRAP_IO_CHUNK], digest[32];
    uint64_t total = 0u;
    size_t amount;
    int failed;
    if (path == NULL || path[0] == '\0' || digest_hex == NULL) return 0;
    file = fopen(path, "rb");
    if (file == NULL) return 0;
    reaper_sha256_init(&context);
    while ((amount = fread(buffer, 1u, sizeof(buffer), file)) > 0u) {
        if (amount > UINT64_MAX - total || !reaper_sha256_update(&context, buffer, amount)) {
            (void)fclose(file);
            return 0;
        }
        total += (uint64_t)amount;
    }
    failed = ferror(file) != 0;
    if (fclose(file) != 0) failed = 1;
    if (failed) return 0;
    reaper_sha256_final(&context, digest);
    reaper_sha256_hex(digest, digest_hex);
    if (file_bytes != NULL) *file_bytes = total;
    return 1;
}

int reaper_bootstrap_compare_files(
    const char *left_path, const char *right_path, ReaperBootstrapCompareResult *result
) {
    FILE *left, *right;
    ReaperSha256Context left_hash, right_hash;
    uint8_t left_buffer[BOOTSTRAP_IO_CHUNK], right_buffer[BOOTSTRAP_IO_CHUNK];
    uint8_t left_digest[32], right_digest[32];
    uint64_t offset = 0u;
    int mismatch = 0, failed = 0;
    if (left_path == NULL || right_path == NULL || result == NULL) return 0;
    memset(result, 0, sizeof(*result));
    result->first_mismatch_offset = UINT64_MAX;
    left = fopen(left_path, "rb");
    if (left == NULL) return 0;
    right = fopen(right_path, "rb");
    if (right == NULL) { (void)fclose(left); return 0; }
    reaper_sha256_init(&left_hash);
    reaper_sha256_init(&right_hash);
    for (;;) {
        const size_t left_count = fread(left_buffer, 1u, sizeof(left_buffer), left);
        const size_t right_count = fread(right_buffer, 1u, sizeof(right_buffer), right);
        const size_t common = left_count < right_count ? left_count : right_count;
        size_t index;
        if ((left_count > 0u && !reaper_sha256_update(&left_hash, left_buffer, left_count)) ||
            (right_count > 0u && !reaper_sha256_update(&right_hash, right_buffer, right_count))) {
            failed = 1;
            break;
        }
        if (left_count > UINT64_MAX - result->left_bytes ||
            right_count > UINT64_MAX - result->right_bytes) {
            failed = 1;
            break;
        }
        result->left_bytes += (uint64_t)left_count;
        result->right_bytes += (uint64_t)right_count;
        for (index = 0u; index < common; ++index) {
            if (left_buffer[index] != right_buffer[index]) {
                if (!mismatch) result->first_mismatch_offset = offset + (uint64_t)index;
                mismatch = 1;
            }
        }
        if (left_count != right_count) {
            if (!mismatch) result->first_mismatch_offset = offset + (uint64_t)common;
            mismatch = 1;
        }
        offset += (uint64_t)common;
        if (ferror(left) != 0 || ferror(right) != 0) { failed = 1; break; }
        if (left_count == 0u && right_count == 0u) break;
    }
    if (fclose(left) != 0) failed = 1;
    if (fclose(right) != 0) failed = 1;
    if (failed) return 0;
    reaper_sha256_final(&left_hash, left_digest);
    reaper_sha256_final(&right_hash, right_digest);
    reaper_sha256_hex(left_digest, result->left_sha256);
    reaper_sha256_hex(right_digest, result->right_sha256);
    result->identical = mismatch == 0 && result->left_bytes == result->right_bytes;
    return 1;
}

int reaper_bootstrap_verify_seed_file(
    const char *seed_path, const char *expected_sha256, char actual_sha256[65], uint64_t *file_bytes
) {
    uint64_t ignored_bytes = 0u;
    char actual[65];
    if (!valid_sha256_hex(expected_sha256) ||
        !reaper_bootstrap_sha256_file(seed_path, actual, file_bytes != NULL ? file_bytes : &ignored_bytes)) return 0;
    if (actual_sha256 != NULL) memcpy(actual_sha256, actual, sizeof(actual));
    return memcmp(actual, expected_sha256, 65u) == 0;
}
