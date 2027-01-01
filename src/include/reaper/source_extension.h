#ifndef REAPER_SOURCE_EXTENSION_H
#define REAPER_SOURCE_EXTENSION_H

#include <stddef.h>

#define REAPER_SOURCE_EXTENSION_MAX_CODE_LENGTH 64u
#define REAPER_SOURCE_EXTENSION_PAIR_LENGTH 2u

typedef enum {
    REAPER_SOURCE_EXTENSION_OK = 0,
    REAPER_SOURCE_EXTENSION_INVALID_ARGUMENT,
    REAPER_SOURCE_EXTENSION_INVALID_PAIR,
    REAPER_SOURCE_EXTENSION_INVALID_FILENAME,
    REAPER_SOURCE_EXTENSION_NOT_FOUND,
    REAPER_SOURCE_EXTENSION_OUTPUT_TOO_SMALL
} ReaperSourceExtensionStatus;

/* Normalize exactly one ASCII two-letter role pair to lowercase. */
ReaperSourceExtensionStatus reaper_source_extension_pair_normalize(
    const char *input,
    char *output,
    size_t output_capacity
);

/* Compose two role pairs in order (for example, "ne" + "ka" -> "neka"). */
ReaperSourceExtensionStatus reaper_source_extension_compose(
    const char *first,
    const char *second,
    char *output,
    size_t output_capacity
);

/* Extract an even-length role-code chain from <base>.<chain>.rpr. */
ReaperSourceExtensionStatus reaper_source_extension_extract(
    const char *filename,
    char *output,
    size_t output_capacity,
    size_t *output_length
);

const char *reaper_source_extension_status_name(ReaperSourceExtensionStatus status);

#endif
