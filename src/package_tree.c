#include "reaper/package_tree.h"
#include "reaper/sha256.h"

#include <stdint.h>
#include <string.h>

static int update_u64_be(ReaperSha256Context *context, uint64_t value) {
    uint8_t encoded[8];
    size_t index;
    for (index = 0U; index < 8U; ++index) {
        encoded[7U - index] = (uint8_t)(value >> (index * 8U));
    }
    return reaper_sha256_update(context, encoded, sizeof encoded);
}

static int decode_sha256(const char *text, uint8_t output[32]) {
    size_t index;
    if (text == NULL || output == NULL || strlen(text) != 64U) {
        return 0;
    }
    for (index = 0U; index < 32U; ++index) {
        const unsigned char high = (unsigned char)text[index * 2U];
        const unsigned char low = (unsigned char)text[index * 2U + 1U];
        unsigned high_value;
        unsigned low_value;
        if (high >= (unsigned char)'0' && high <= (unsigned char)'9') {
            high_value = (unsigned)(high - (unsigned char)'0');
        } else if (high >= (unsigned char)'a' && high <= (unsigned char)'f') {
            high_value = (unsigned)(high - (unsigned char)'a') + 10U;
        } else {
            return 0;
        }
        if (low >= (unsigned char)'0' && low <= (unsigned char)'9') {
            low_value = (unsigned)(low - (unsigned char)'0');
        } else if (low >= (unsigned char)'a' && low <= (unsigned char)'f') {
            low_value = (unsigned)(low - (unsigned char)'a') + 10U;
        } else {
            return 0;
        }
        output[index] = (uint8_t)((high_value << 4U) | low_value);
    }
    return text[64] == '\0';
}

int reaper_package_path_is_safe(const char *path) {
    size_t length;
    size_t segment_start = 0U;
    size_t index;
    if (path == NULL) {
        return 0;
    }
    length = strlen(path);
    if (length == 0U || length > REAPER_PACKAGE_TREE_MAX_PATH_BYTES ||
        path[0] == '/' || path[length - 1U] == '/') {
        return 0;
    }
    for (index = 0U; index <= length; ++index) {
        const unsigned char ch = (unsigned char)path[index];
        if (index < length) {
            if (ch < 0x21U || ch > 0x7EU || ch == (unsigned char)'\\' ||
                ch == (unsigned char)':') {
                return 0;
            }
            if (ch != (unsigned char)'/') {
                continue;
            }
        }
        if (index == segment_start ||
            (index - segment_start == 1U && path[segment_start] == '.') ||
            (index - segment_start == 2U && path[segment_start] == '.' &&
             path[segment_start + 1U] == '.')) {
            return 0;
        }
        if ((segment_start == 0U) &&
            ((index == 4U && memcmp(path, ".git", 4U) == 0) ||
             (index == 7U && memcmp(path, ".reaper", 7U) == 0) ||
             (index == 11U && memcmp(path, "__pycache__", 11U) == 0))) {
            return 0;
        }
        segment_start = index + 1U;
    }
    if (strcmp(path, "reaper.lock.json") == 0) {
        return 0;
    }
    return 1;
}

ReaperPackageTreeStatus reaper_package_tree_sha256(
    const ReaperPackageFileDigest *files,
    size_t file_count,
    char output_hex[65]
) {
    static const char domain[] = "REAPER-PACKAGE-TREE-V1";
    ReaperSha256Context context;
    uint8_t decoded[32];
    uint8_t digest[32];
    size_t index;

    if (output_hex == NULL || (file_count > 0U && files == NULL)) {
        return REAPER_PACKAGE_TREE_E_ARGUMENT;
    }
    output_hex[0] = '\0';
    if (file_count > REAPER_PACKAGE_TREE_MAX_FILES) {
        return REAPER_PACKAGE_TREE_E_LIMIT;
    }

    reaper_sha256_init(&context);
    if (!reaper_sha256_update(&context, domain, sizeof domain) ||
        !update_u64_be(&context, (uint64_t)file_count)) {
        return REAPER_PACKAGE_TREE_E_HASH;
    }

    for (index = 0U; index < file_count; ++index) {
        size_t path_length;
        if (!reaper_package_path_is_safe(files[index].path)) {
            return REAPER_PACKAGE_TREE_E_PATH;
        }
        if (index > 0U && strcmp(files[index - 1U].path, files[index].path) >= 0) {
            return REAPER_PACKAGE_TREE_E_ORDER;
        }
        if (!decode_sha256(files[index].sha256_hex, decoded)) {
            return REAPER_PACKAGE_TREE_E_DIGEST;
        }
        path_length = strlen(files[index].path);
        if (!update_u64_be(&context, (uint64_t)path_length) ||
            !reaper_sha256_update(&context, files[index].path, path_length) ||
            !reaper_sha256_update(&context, decoded, sizeof decoded)) {
            return REAPER_PACKAGE_TREE_E_HASH;
        }
    }

    reaper_sha256_final(&context, digest);
    reaper_sha256_hex(digest, output_hex);
    return REAPER_PACKAGE_TREE_OK;
}
