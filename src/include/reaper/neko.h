#ifndef REAPER_NEKO_H
#define REAPER_NEKO_H
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
#define REAPER_NEKO_PAIR_LENGTH 2u
#define REAPER_NEKO_MAX_CODE_LENGTH 64u
typedef enum {
    REAPER_NEKO_OK = 0,
    REAPER_NEKO_INVALID_ARGUMENT,
    REAPER_NEKO_INVALID_PAIR,
    REAPER_NEKO_INVALID_CODE_CHAIN,
    REAPER_NEKO_INVALID_FILENAME,
    REAPER_NEKO_CODE_NOT_FOUND,
    REAPER_NEKO_OUTPUT_TOO_SMALL,
    REAPER_NEKO_CODE_TOO_LONG
} ReaperNekoStatus;
ReaperNekoStatus reaper_neko_pair_normalize(const char *input, char *output, size_t output_capacity);
ReaperNekoStatus reaper_neko_code_chain_validate(const char *code, size_t *code_length);
ReaperNekoStatus reaper_neko_compose_codes(const char *first_code, const char *second_code, char *output, size_t output_capacity, size_t *output_length);
ReaperNekoStatus reaper_neko_extension_pair(const char *path, char *output, size_t output_capacity);
ReaperNekoStatus reaper_neko_compose_file_extension(const char *first_path, const char *second_path, char *output, size_t output_capacity);
ReaperNekoStatus reaper_neko_extract_rpr_code(const char *filename, char *output, size_t output_capacity, size_t *output_length);
const char *reaper_neko_status_name(ReaperNekoStatus status);
#ifdef __cplusplus
}
#endif
#endif
