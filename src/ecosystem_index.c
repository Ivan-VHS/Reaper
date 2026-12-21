#include "reaper/ecosystem_index.h"

#include <ctype.h>
#include <string.h>

#define REAPER_ECOSYSTEM_MAX_PATH 4096U
#define REAPER_ECOSYSTEM_MAX_EXTENSION 32U

static int is_hex_ascii(char value) {
    const unsigned char byte = (unsigned char)value;
    return (byte >= (unsigned char)'0' && byte <= (unsigned char)'9') ||
           (byte >= (unsigned char)'a' && byte <= (unsigned char)'f') ||
           (byte >= (unsigned char)'A' && byte <= (unsigned char)'F');
}

int reaper_ecosystem_valid_relative_path(const char *path) {
    size_t length;
    size_t segment_start = 0U;

    if (path == NULL || path[0] == '\0' || path[0] == '/' || path[0] == '\\') {
        return 0;
    }
    length = strlen(path);
    if (length > REAPER_ECOSYSTEM_MAX_PATH || path[length - 1U] == '/') {
        return 0;
    }

    for (size_t index = 0U; index <= length; ++index) {
        const unsigned char byte = (unsigned char)path[index];
        if (byte == (unsigned char)'\\' ||
            (byte != '\0' && (byte < 0x20U || byte == 0x7fU))) {
            return 0;
        }
        if (byte == (unsigned char)'/' || byte == '\0') {
            const size_t segment_length = index - segment_start;
            if (segment_length == 0U ||
                (segment_length == 1U && path[segment_start] == '.') ||
                (segment_length == 2U && path[segment_start] == '.' &&
                 path[segment_start + 1U] == '.')) {
                return 0;
            }
            segment_start = index + 1U;
        }
    }
    return 1;
}

int reaper_ecosystem_valid_git_blob_sha1(const char *sha1) {
    if (sha1 == NULL || strlen(sha1) != 40U) {
        return 0;
    }
    for (size_t index = 0U; index < 40U; ++index) {
        if (!is_hex_ascii(sha1[index])) {
            return 0;
        }
    }
    return 1;
}

int reaper_ecosystem_extension(const char *path, char *output, size_t capacity) {
    const char *basename;
    const char *dot;
    size_t length;

    if (!reaper_ecosystem_valid_relative_path(path) || output == NULL || capacity == 0U) {
        return 0;
    }
    basename = strrchr(path, '/');
    basename = basename == NULL ? path : basename + 1;
    dot = strrchr(basename, '.');
    if (dot == NULL || dot == basename || dot[1] == '\0') {
        if (capacity < 5U) {
            return 0;
        }
        memcpy(output, "none", 5U);
        return 1;
    }

    ++dot;
    length = strlen(dot);
    if (length > REAPER_ECOSYSTEM_MAX_EXTENSION || length + 1U > capacity) {
        return 0;
    }
    for (size_t index = 0U; index < length; ++index) {
        const unsigned char byte = (unsigned char)dot[index];
        if (!(isalnum(byte) || byte == (unsigned char)'_' || byte == (unsigned char)'-')) {
            return 0;
        }
        output[index] = (char)tolower(byte);
    }
    output[length] = '\0';
    return 1;
}