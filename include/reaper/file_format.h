#ifndef REAPER_FILE_FORMAT_H
#define REAPER_FILE_FORMAT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_FILE_FORMAT_ABI_VERSION 1U
#define REAPER_FILE_FORMAT_MAX_PATH_BYTES 4096U

typedef enum {
    REAPER_FILE_KIND_UNKNOWN = 0,
    REAPER_FILE_KIND_SOURCE,
    REAPER_FILE_KIND_HEADER,
    REAPER_FILE_KIND_MODULE_INTERFACE,
    REAPER_FILE_KIND_IMPLEMENTATION_FRAGMENT,
    REAPER_FILE_KIND_SCRIPT,
    REAPER_FILE_KIND_UI_COMPONENT,
    REAPER_FILE_KIND_MARKUP,
    REAPER_FILE_KIND_STYLE,
    REAPER_FILE_KIND_DATA,
    REAPER_FILE_KIND_DATA_STREAM,
    REAPER_FILE_KIND_SCHEMA,
    REAPER_FILE_KIND_CONFIGURATION,
    REAPER_FILE_KIND_BUILD,
    REAPER_FILE_KIND_INFRASTRUCTURE,
    REAPER_FILE_KIND_DOCUMENTATION,
    REAPER_FILE_KIND_TEST_FIXTURE,
    REAPER_FILE_KIND_GENERATED_SOURCE,
    REAPER_FILE_KIND_GENERATED_METADATA,
    REAPER_FILE_KIND_BINARY_ARTIFACT,
    REAPER_FILE_KIND_SECRET_MATERIAL
} ReaperFileKind;

typedef enum {
    REAPER_FILE_FORMAT_TEXT = UINT32_C(1) << 0,
    REAPER_FILE_FORMAT_GENERATED = UINT32_C(1) << 1,
    REAPER_FILE_FORMAT_BINARY = UINT32_C(1) << 2,
    REAPER_FILE_FORMAT_SECRET = UINT32_C(1) << 3,
    REAPER_FILE_FORMAT_CASE_SENSITIVE = UINT32_C(1) << 4,
    REAPER_FILE_FORMAT_EXACT_NAME = UINT32_C(1) << 5,
    REAPER_FILE_FORMAT_PREFIX_NAME = UINT32_C(1) << 6
} ReaperFileFormatFlags;

typedef struct {
    const char *extension_or_name;
    const char *format_id;
    const char *family;
    const char *backend;
    ReaperFileKind kind;
    uint32_t flags;
} ReaperFileFormatInfo;

/* Immutable metadata only: lookup never opens, reads, writes or executes a file. */
size_t reaper_file_format_count(void);
const ReaperFileFormatInfo *reaper_file_format_at(size_t index);
const ReaperFileFormatInfo *reaper_file_format_find_suffix(const char *suffix);
const ReaperFileFormatInfo *reaper_file_format_for_path(const char *path);
int reaper_file_path_is_test(const char *path);
int reaper_file_format_has_flag(
    const ReaperFileFormatInfo *format, ReaperFileFormatFlags flag
);
const char *reaper_file_kind_name(ReaperFileKind kind);

#ifdef __cplusplus
}
#endif

#endif
