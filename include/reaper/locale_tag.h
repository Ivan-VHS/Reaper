#ifndef REAPER_NATIVE_LOCALE_TAG_H
#define REAPER_NATIVE_LOCALE_TAG_H

#include <stddef.h>

#define REAPER_LOCALE_TAG_MAX_BYTES 255u

typedef enum {
    REAPER_LOCALE_TAG_OK = 0,
    REAPER_LOCALE_TAG_INVALID_ARGUMENT,
    REAPER_LOCALE_TAG_EMPTY,
    REAPER_LOCALE_TAG_TOO_LONG,
    REAPER_LOCALE_TAG_MALFORMED,
    REAPER_LOCALE_TAG_DUPLICATE_SUBTAG
} ReaperLocaleTagStatus;

typedef struct {
    char value[REAPER_LOCALE_TAG_MAX_BYTES + 1u];
    size_t length;
} ReaperLocaleTag;

/* Syntax validation and casing normalization only; no IANA registry lookup. */
ReaperLocaleTagStatus reaper_locale_tag_parse(const char *input, ReaperLocaleTag *out);
const char *reaper_locale_tag_status_name(ReaperLocaleTagStatus status);

#endif
