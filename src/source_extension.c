#include "reaper/source_extension.h"
#include "reaper/neko.h"

static ReaperSourceExtensionStatus map_status(ReaperNekoStatus status)
{
    switch (status) {
    case REAPER_NEKO_OK: return REAPER_SOURCE_EXTENSION_OK;
    case REAPER_NEKO_INVALID_ARGUMENT: return REAPER_SOURCE_EXTENSION_INVALID_ARGUMENT;
    case REAPER_NEKO_INVALID_PAIR: return REAPER_SOURCE_EXTENSION_INVALID_PAIR;
    case REAPER_NEKO_INVALID_CODE_CHAIN: return REAPER_SOURCE_EXTENSION_NOT_FOUND;
    case REAPER_NEKO_INVALID_FILENAME: return REAPER_SOURCE_EXTENSION_INVALID_FILENAME;
    case REAPER_NEKO_CODE_NOT_FOUND: return REAPER_SOURCE_EXTENSION_NOT_FOUND;
    case REAPER_NEKO_OUTPUT_TOO_SMALL: return REAPER_SOURCE_EXTENSION_OUTPUT_TOO_SMALL;
    case REAPER_NEKO_CODE_TOO_LONG: return REAPER_SOURCE_EXTENSION_NOT_FOUND;
    }
    return REAPER_SOURCE_EXTENSION_INVALID_ARGUMENT;
}

ReaperSourceExtensionStatus reaper_source_extension_pair_normalize(
    const char *input, char *output, size_t output_capacity)
{
    return map_status(reaper_neko_pair_normalize(input, output, output_capacity));
}

ReaperSourceExtensionStatus reaper_source_extension_compose(
    const char *first, const char *second, char *output, size_t output_capacity)
{
    char first_pair[3];
    char second_pair[3];
    size_t output_length = 0u;
    ReaperNekoStatus status;

    if (output != NULL && output_capacity > 0u) output[0] = '\0';
    if (first == NULL || second == NULL || output == NULL)
        return REAPER_SOURCE_EXTENSION_INVALID_ARGUMENT;
    status = reaper_neko_pair_normalize(first, first_pair, sizeof first_pair);
    if (status != REAPER_NEKO_OK) return map_status(status);
    status = reaper_neko_pair_normalize(second, second_pair, sizeof second_pair);
    if (status != REAPER_NEKO_OK) return map_status(status);
    return map_status(reaper_neko_compose_codes(first_pair, second_pair,
        output, output_capacity, &output_length));
}

ReaperSourceExtensionStatus reaper_source_extension_extract(
    const char *filename, char *output, size_t output_capacity, size_t *output_length)
{
    return map_status(reaper_neko_extract_rpr_code(
        filename, output, output_capacity, output_length));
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
    }
    return "unknown_status";
}
