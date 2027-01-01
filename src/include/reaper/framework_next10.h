#ifndef REAPER_FRAMEWORK_NEXT10_H
#define REAPER_FRAMEWORK_NEXT10_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    const char *id;
    const char *name;
    const char *domain;
    const char *source_path;
    const char *responsibility;
} ReaperNext10FrameworkSpec;

/* Immutable metadata only; Reaper source modules own framework behavior. */
size_t reaper_next10_framework_count(void);
const ReaperNext10FrameworkSpec *reaper_next10_framework_at(size_t index);
const ReaperNext10FrameworkSpec *reaper_next10_framework_find(const char *name_or_id);
int reaper_next10_framework_catalog_validate(void);

#ifdef __cplusplus
}
#endif

#endif
