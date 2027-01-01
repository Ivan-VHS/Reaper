#ifndef REAPER_NEKO_ADDON_H
#define REAPER_NEKO_ADDON_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_NEKO_ADDON_API_VERSION 1u
#define REAPER_NEKO_ADDON_ID_MAX_LENGTH 32u

typedef enum {
    REAPER_NEKO_ADDON_OK = 0,
    REAPER_NEKO_ADDON_INVALID_ARGUMENT,
    REAPER_NEKO_ADDON_INVALID_ID,
    REAPER_NEKO_ADDON_UNSUPPORTED_API_VERSION,
    REAPER_NEKO_ADDON_INVALID_CATEGORY,
    REAPER_NEKO_ADDON_INVALID_READINESS
} ReaperNekoAddonStatus;

typedef struct {
    const char *id;
    const char *category;
    const char *readiness;
    uint32_t api_version;
} ReaperNekoAddonDescriptor;

/* Validate metadata only; this does not load or execute foreign adapters. */
ReaperNekoAddonStatus reaper_neko_addon_descriptor_validate(
    const ReaperNekoAddonDescriptor *descriptor
);
const char *reaper_neko_addon_status_name(ReaperNekoAddonStatus status);

#ifdef __cplusplus
}
#endif

#endif
