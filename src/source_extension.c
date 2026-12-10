#include "reaper/source_extension.h"

#include <stdbool.h>
#include <string.h>

static bool is_ascii_alpha(unsigned char value)
{
    return (value >= (unsigned char)'A' && value <= (unsigned char)'Z') ||
           (value >= (unsigned char)'a' && value <= (unsigned char)'z');
}

static unsigned char ascii_lower(unsigned char value)
{
    if (value >= (unsigned char)'A' && value <= (unsigned char)'Z') {
        return (unsigned char)(value + ((unsigned char)'a' - (unsigned char)'A'));
    }
    return value;
}

static bool has_rpr_suffix(const char *filename, const char **suffix_start)
{
    size_t length;
    const char *suffix;
    if (filename == NULL) return false;
    length = strlen(filename);
    if (length < 4u) return false;
    suffix = filename + length - 4u;
    if (ascii_lower((unsigned char)suffix[0]) != (unsigned char)'.' ||
        ascii_lower((unsigned char)suffix[1]) != (unsigned char)'r' ||
        ascii_lower((unsigned char)suffix[2]) != (unsigned char)'p' ||
        ascii_lower((unsigned char)suffix[3]) != (unsigned char)'r') {
        return false;
    }
    *suffix_start = suffix;
    return true;
}

static const char *filename_start(const char *filename)
{
    const char *slash = strrchr(filename, '/');
    const char *backslash = strrchr(filename, '\\');
    const char *start = filename;
    if (slash != NULL && slash + 1 > start) start = slash + 1;
    if (backslash != NULL && backslash + 1 > start) start = backslash + 1;
    return start;
}

ReaperSourceExtensionStatus reaper_source_extension_pair_normalize(
    const char *input,
    char *output,
    size_t output_capacity
)
{
    if (output != NULL && output_capacity > 0u) output[0] = '\0';
    if (input == NULL || output == NULL) return REAPER_SOURCE_EXTENSION_INVALID_ARGUMENT;
    if (output_capacity < REAPER_SOURCE_EXTENSION_PAIR_LENGTH + 1u) {
        if (output_capacity > 0u) output[0] = '\0';
        return REAPER_SOURCE_EXTENSION_OUTPUT_TOO_SMALL;
    }
    if (strlen(input) != REAPER_SOURCE_EXTENSION_PAIR_LENGTH ||
        !is_ascii_alpha((unsigned char)input[0]) ||
        !is_ascii_alpha((unsigned char)input[1])) {
        output[0] = '\0';
        return REAPER_SOURCE_EXTENSION_INVALID_PAIR;
    }
    output[0] = (char)ascii_lower((unsigned char)input[0]);
    output[1] = (char)ascii_lower((unsigned char)input[1]);
    output[2] = '\0';
    return REAPER_SOURCE_EXTENSION_OK;
}

ReaperSourceExtensionStatus reaper_source_extension_compose(
    const char *first,
    const char *second,
    char *output,
    size_t output_capacity
)
{
    char first_pair[REAPER_SOURCE_EXTENSION_PAIR_LENGTH + 1u];
    char second_pair[REAPER_SOURCE_EXTENSION_PAIR_LENGTH + 1u];
    ReaperSourceExtensionStatus status;
    if (output == NULL) return REAPER_SOURCE_EXTENSION_INVALID_ARGUMENT;
    if (output_capacity < 5u) {
        if (output_capacity > 0u) output[0] = '\0';
        return REAPER_SOURCE_EXTENSION_OUTPUT_TOO_SMALL;
    }
    status = reaper_source_extension_pair_normalize(first, first_pair, sizeof first_pair);
    if (status != REAPER_SOURCE_EXTENSION_OK) {
        output[0] = '\0';
        return status;
    }
    status = reaper_source_extension_pair_normalize(second, second_pair, sizeof second_pair);
    if (status != REAPER_SOURCE_EXTENSION_OK) {
        output[0] = '\0';
        return status;
    }
    memcpy(output, first_pair, REAPER_SOURCE_EXTENSION_PAIR_LENGTH);
    memcpy(output + REAPER_SOURCE_EXTENSION_PAIR_LENGTH, second_pair,
           REAPER_SOURCE_EXTENSION_PAIR_LENGTH);
    output[4] = '\0';
    return REAPER_SOURCE_EXTENSION_OK;
}

ReaperSourceExtensionStatus reaper_source_extension_extract(
    const char *filename,
    char *output,
    size_t output_capacity,
    size_t *output_length
)
{
    const char *suffix;
    const char *start;
    const char *role_dot = NULL;
    size_t role_length;
    size_t i;

    if (output_length != NULL) *output_length = 0u;
    if (output != NULL && output_capacity > 0u) output[0] = '\0';
    if (filename == NULL || output == NULL || output_length == NULL || output_capacity == 0u) {
        return REAPER_SOURCE_EXTENSION_INVALID_ARGUMENT;
    }
    if (!has_rpr_suffix(filename, &suffix)) {
        return REAPER_SOURCE_EXTENSION_INVALID_FILENAME;
    }
    start = filename_start(filename);
    for (i = (size_t)(suffix - start); i > 0u; --i) {
        if (start[i - 1u] == '.') {
            role_dot = start + i - 1u;
            break;
        }
    }
    if (role_dot == NULL) return REAPER_SOURCE_EXTENSION_NOT_FOUND;
    role_length = (size_t)(suffix - (role_dot + 1));
    if (role_length < 2u || role_length > REAPER_SOURCE_EXTENSION_MAX_CODE_LENGTH ||
        role_length % 2u != 0u) {
        return REAPER_SOURCE_EXTENSION_NOT_FOUND;
    }
    if (output_capacity <= role_length) return REAPER_SOURCE_EXTENSION_OUTPUT_TOO_SMALL;
    for (i = 0u; i < role_length; ++i) {
        unsigned char value = (unsigned char)role_dot[1u + i];
        if (!is_ascii_alpha(value)) {
            output[0] = '\0';
            return REAPER_SOURCE_EXTENSION_NOT_FOUND;
        }
        output[i] = (char)ascii_lower(value);
    }
    output[role_length] = '\0';
    *output_length = role_length;
    return REAPER_SOURCE_EXTENSION_OK;
}

const char *reaper_source_extension_status_name(ReaperSourceExtensionStatus status)
{
    switch (status) {
    case REAPER_SOURCE_EXTENSION_OK: return "ok";
    case REAPER_SOURCE_EXTENSION_INVALID_ARGUMENT: return "invalid_argument";
    case REAPER_SOURCE_EXTENSION_INVALID_PAIR: return "invalid_pair";
    case REAPER_SOURCE_EXTENSION_INVALID_FILENAME: return "invalid_filename";
    case REAPER_SOURCE_EXTENSION_NOT_FOUND: return "role_code_not_found";
    case REAPER_SOURCE_EXTENSION_OUTPUT_TOO_SMALL: return "output_too_small";
    default: return "unknown_status";
    }
}
