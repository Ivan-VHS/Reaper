#ifndef REAPER_IDE_SOURCE_H
#define REAPER_IDE_SOURCE_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    REAPER_IDE_SOURCE_OK = 0,
    REAPER_IDE_SOURCE_INVALID_ARGUMENT,
    REAPER_IDE_SOURCE_INVALID_UTF8,
    REAPER_IDE_SOURCE_OUT_OF_RANGE,
    REAPER_IDE_SOURCE_NO_MEMORY
} ReaperIdeSourceStatus;

typedef struct {
    const char *text;
    size_t byte_length;
    size_t *line_starts;
    size_t *line_ends;
    size_t line_count;
} ReaperIdeSourceIndex;

typedef struct {
    size_t line;
    size_t character;
} ReaperIdeSourcePosition;

/* The caller retains text for the lifetime of the index. Initialize with {0}. */
ReaperIdeSourceStatus reaper_ide_source_index_init(
    ReaperIdeSourceIndex *index, const char *text, size_t byte_length);
void reaper_ide_source_index_dispose(ReaperIdeSourceIndex *index);
ReaperIdeSourceStatus reaper_ide_source_byte_to_position(
    const ReaperIdeSourceIndex *index, size_t byte_offset,
    ReaperIdeSourcePosition *position);
ReaperIdeSourceStatus reaper_ide_source_position_to_byte(
    const ReaperIdeSourceIndex *index, ReaperIdeSourcePosition position,
    size_t *byte_offset);
const char *reaper_ide_source_status_name(ReaperIdeSourceStatus status);

#ifdef __cplusplus
}
#endif
#endif
