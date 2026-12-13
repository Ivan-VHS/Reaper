#ifndef REAPER_MIGRATION_SURFACE_H
#define REAPER_MIGRATION_SURFACE_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_MIGRATION_SURFACE_ABI_VERSION 1u

typedef enum {
    REAPER_MIGRATION_EXECUTABLE_SOURCE = 1,
    REAPER_MIGRATION_QUERY_SOURCE = 2,
    REAPER_MIGRATION_TARGET_ARTIFACT = 3,
    REAPER_MIGRATION_DOCUMENT_FORMAT = 4,
    REAPER_MIGRATION_STYLE_FORMAT = 5,
    REAPER_MIGRATION_DATA_FORMAT = 6,
    REAPER_MIGRATION_BUILD_DESCRIPTOR = 7,
    REAPER_MIGRATION_ESOTERIC_SOURCE = 8
} ReaperMigrationSurfaceKind;

typedef struct {
    const char *language_id;
    const char *display_name;
    ReaperMigrationSurfaceKind kind;
    const char *const *extensions;
    size_t extension_count;
    const char *const *filenames;
    size_t filename_count;
    int execution_enabled;
} ReaperMigrationSurface;

/* Read-only inventory: one descriptor per registered source surface. */
size_t reaper_migration_surface_count(void);
const ReaperMigrationSurface *reaper_migration_surface_at(size_t index);

/*
 * Return the number of language descriptors matching a path. A .h header
 * intentionally matches both C and C++; callers must resolve that ambiguity
 * from project metadata or an explicit language hint. The function never
 * opens a file, invokes a toolchain, or enables execution.
 *
 * If matches is non-NULL, at most capacity descriptor pointers are written.
 * The returned count is the total number of matches, even when capacity is
 * smaller than that count.
 */
size_t reaper_migration_surface_lookup_path(
    const char *path,
    const ReaperMigrationSurface **matches,
    size_t capacity
);

#ifdef __cplusplus
}
#endif

#endif
