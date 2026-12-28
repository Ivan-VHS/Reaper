#include "reaper/neko.h"
#include <stdint.h>
#include <string.h>

static int is_ascii_alpha(unsigned char value)
{
    return (value >= (unsigned char)'A' && value <= (unsigned char)'Z') ||
           (value >= (unsigned char)'a' && value <= (unsigned char)'z');
}
static unsigned char ascii_lower(unsigned char value)
{
    if (value >= (unsigned char)'A' && value <= (unsigned char)'Z')
        return (unsigned char)(value + ((unsigned char)'a' - (unsigned char)'A'));
    return value;
}
static const char *path_basename(const char *path)
{
    const char *slash = strrchr(path, '/');
    const char *backslash = strrchr(path, '\\');
    const char *start = path;
    if (slash != NULL && slash + 1 > start) start = slash + 1;
    if (backslash != NULL && backslash + 1 > start) start = backslash + 1;
    return start;
}
static uint32_t extension_hash(const char *extension)
{
    uint32_t hash = UINT32_C(2166136261);
    const unsigned char *cursor = (const unsigned char *)extension;
    while (*cursor != 0u) {
        hash ^= (uint32_t)ascii_lower(*cursor);
        hash *= UINT32_C(16777619);
        ++cursor;
    }
    return hash;
}

ReaperNekoStatus reaper_neko_pair_normalize(const char *input, char *output, size_t output_capacity)
{
    if (output != NULL && output_capacity > 0u) output[0] = '\0';
    if (input == NULL || output == NULL) return REAPER_NEKO_INVALID_ARGUMENT;
    if (output_capacity < REAPER_NEKO_PAIR_LENGTH + 1u) return REAPER_NEKO_OUTPUT_TOO_SMALL;
    if (strlen(input) != REAPER_NEKO_PAIR_LENGTH ||
        !is_ascii_alpha((unsigned char)input[0]) ||
        !is_ascii_alpha((unsigned char)input[1])) return REAPER_NEKO_INVALID_PAIR;
    output[0] = (char)ascii_lower((unsigned char)input[0]);
    output[1] = (char)ascii_lower((unsigned char)input[1]);
    output[2] = '\0';
    return REAPER_NEKO_OK;
}
ReaperNekoStatus reaper_neko_code_chain_validate(const char *code, size_t *code_length)
{
    size_t length, i;
    if (code_length != NULL) *code_length = 0u;
    if (code == NULL) return REAPER_NEKO_INVALID_ARGUMENT;
    length = strlen(code);
    if (length < REAPER_NEKO_PAIR_LENGTH || (length % REAPER_NEKO_PAIR_LENGTH) != 0u)
        return REAPER_NEKO_INVALID_CODE_CHAIN;
    if (length > REAPER_NEKO_MAX_CODE_LENGTH) return REAPER_NEKO_CODE_TOO_LONG;
    for (i = 0u; i < length; ++i)
        if (!is_ascii_alpha((unsigned char)code[i])) return REAPER_NEKO_INVALID_CODE_CHAIN;
    if (code_length != NULL) *code_length = length;
    return REAPER_NEKO_OK;
}
ReaperNekoStatus reaper_neko_compose_codes(const char *first_code, const char *second_code,
    char *output, size_t output_capacity, size_t *output_length)
{
    size_t first_length = 0u, second_length = 0u, i;
    ReaperNekoStatus status;
    if (output_length != NULL) *output_length = 0u;
    if (output != NULL && output_capacity > 0u) output[0] = '\0';
    if (first_code == NULL || second_code == NULL || output == NULL)
        return REAPER_NEKO_INVALID_ARGUMENT;
    status = reaper_neko_code_chain_validate(first_code, &first_length);
    if (status != REAPER_NEKO_OK) return status;
    status = reaper_neko_code_chain_validate(second_code, &second_length);
    if (status != REAPER_NEKO_OK) return status;
    if (first_length > REAPER_NEKO_MAX_CODE_LENGTH - second_length) return REAPER_NEKO_CODE_TOO_LONG;
    if (output_capacity <= first_length + second_length) return REAPER_NEKO_OUTPUT_TOO_SMALL;
    for (i = 0u; i < first_length; ++i) output[i] = (char)ascii_lower((unsigned char)first_code[i]);
    for (i = 0u; i < second_length; ++i)
        output[first_length + i] = (char)ascii_lower((unsigned char)second_code[i]);
    output[first_length + second_length] = '\0';
    if (output_length != NULL) *output_length = first_length + second_length;
    return REAPER_NEKO_OK;
}
ReaperNekoStatus reaper_neko_extension_pair(const char *path, char *output, size_t output_capacity)
{
    const char *name, *dot, *extension = "";
    size_t letter_count = 0u;
    char letters[REAPER_NEKO_PAIR_LENGTH];
    uint32_t hash;
    if (output != NULL && output_capacity > 0u) output[0] = '\0';
    if (path == NULL || output == NULL) return REAPER_NEKO_INVALID_ARGUMENT;
    if (output_capacity < REAPER_NEKO_PAIR_LENGTH + 1u) return REAPER_NEKO_OUTPUT_TOO_SMALL;
    name = path_basename(path);
    dot = strrchr(name, '.');
    if (dot != NULL && dot > name && dot[1] != '\0') extension = dot + 1;
    hash = extension_hash(extension);
    while (*extension != '\0') {
        const unsigned char value = (unsigned char)*extension;
        if (is_ascii_alpha(value) && letter_count < REAPER_NEKO_PAIR_LENGTH)
            letters[letter_count++] = (char)ascii_lower(value);
        ++extension;
    }
    if (letter_count == REAPER_NEKO_PAIR_LENGTH) {
        output[0] = letters[0];
        output[1] = letters[1];
    } else if (letter_count == 1u) {
        output[0] = letters[0];
        output[1] = (char)('a' + (hash % UINT32_C(26)));
    } else {
        output[0] = (char)('a' + (hash % UINT32_C(26)));
        output[1] = (char)('a' + ((hash / UINT32_C(26)) % UINT32_C(26)));
    }
    output[2] = '\0';
    return REAPER_NEKO_OK;
}
ReaperNekoStatus reaper_neko_compose_file_extension(const char *first_path, const char *second_path,
    char *output, size_t output_capacity)
{
    char first_pair[3], second_pair[3];
    size_t output_length = 0u;
    ReaperNekoStatus status;
    if (output != NULL && output_capacity > 0u) output[0] = '\0';
    if (first_path == NULL || second_path == NULL || output == NULL) return REAPER_NEKO_INVALID_ARGUMENT;
    status = reaper_neko_extension_pair(first_path, first_pair, sizeof first_pair);
    if (status != REAPER_NEKO_OK) return status;
    status = reaper_neko_extension_pair(second_path, second_pair, sizeof second_pair);
    if (status != REAPER_NEKO_OK) return status;
    return reaper_neko_compose_codes(first_pair, second_pair, output, output_capacity, &output_length);
}
ReaperNekoStatus reaper_neko_extract_rpr_code(const char *filename, char *output,
    size_t output_capacity, size_t *output_length)
{
    const char *name, *suffix, *dot;
    size_t length, i;
    if (output_length != NULL) *output_length = 0u;
    if (output != NULL && output_capacity > 0u) output[0] = '\0';
    if (filename == NULL || output == NULL || output_length == NULL || output_capacity == 0u)
        return REAPER_NEKO_INVALID_ARGUMENT;
    name = path_basename(filename);
    length = strlen(name);
    if (length < 5u) return REAPER_NEKO_INVALID_FILENAME;
    suffix = name + length - 4u;
    if (suffix[0] != '.' ||
        ascii_lower((unsigned char)suffix[1]) != (unsigned char)'r' ||
        ascii_lower((unsigned char)suffix[2]) != (unsigned char)'p' ||
        ascii_lower((unsigned char)suffix[3]) != (unsigned char)'r')
        return REAPER_NEKO_INVALID_FILENAME;
    dot = suffix;
    while (dot > name && dot[-1] != '.') --dot;
    if (dot == name || dot[-1] != '.') return REAPER_NEKO_CODE_NOT_FOUND;
    --dot;
    length = (size_t)(suffix - (dot + 1));
    if (length < REAPER_NEKO_PAIR_LENGTH || (length % REAPER_NEKO_PAIR_LENGTH) != 0u)
        return REAPER_NEKO_CODE_NOT_FOUND;
    if (length > REAPER_NEKO_MAX_CODE_LENGTH) return REAPER_NEKO_CODE_TOO_LONG;
    if (output_capacity <= length) return REAPER_NEKO_OUTPUT_TOO_SMALL;
    for (i = 0u; i < length; ++i) {
        const unsigned char value = (unsigned char)dot[1u + i];
        if (!is_ascii_alpha(value)) return REAPER_NEKO_CODE_NOT_FOUND;
        output[i] = (char)ascii_lower(value);
    }
    output[length] = '\0';
    *output_length = length;
    return REAPER_NEKO_OK;
}
const char *reaper_neko_status_name(ReaperNekoStatus status)
{
    switch (status) {
    case REAPER_NEKO_OK: return "ok";
    case REAPER_NEKO_INVALID_ARGUMENT: return "invalid_argument";
    case REAPER_NEKO_INVALID_PAIR: return "invalid_pair";
    case REAPER_NEKO_INVALID_CODE_CHAIN: return "invalid_code_chain";
    case REAPER_NEKO_INVALID_FILENAME: return "invalid_filename";
    case REAPER_NEKO_CODE_NOT_FOUND: return "code_not_found";
    case REAPER_NEKO_OUTPUT_TOO_SMALL: return "output_too_small";
    case REAPER_NEKO_CODE_TOO_LONG: return "code_too_long";
    }
    return "unknown_status";
}
