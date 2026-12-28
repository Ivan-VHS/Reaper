#include "reaper/neko_addon.h"

#include <stddef.h>
#include <string.h>

static int valid_id(const char *value)
{
    size_t length = 0u;

    if (value == NULL || value[0] < 'a' || value[0] > 'z') {
        return 0;
    }
    while (value[length] != '\0') {
        const char character = value[length];
        if (!((character >= 'a' && character <= 'z') ||
              (character >= '0' && character <= '9') ||
              character == '_')) {
            return 0;
        }
        ++length;
        if (length > REAPER_NEKO_ADDON_ID_MAX_LENGTH) {
            return 0;
        }
    }
    return length > 0u;
}

static int is_known_category(const char *category)
{
    return category != NULL &&
        (strcmp(category, "core-runtime") == 0 ||
         strcmp(category, "language-adapter") == 0 ||
         strcmp(category, "runtime-domain") == 0);
}

ReaperNekoAddonStatus reaper_neko_addon_descriptor_validate(
    const ReaperNekoAddonDescriptor *descriptor)
{
    const char *expected_readiness;

    if (descriptor == NULL || descriptor->id == NULL ||
        descriptor->category == NULL || descriptor->readiness == NULL) {
        return REAPER_NEKO_ADDON_INVALID_ARGUMENT;
    }
    if (descriptor->api_version != REAPER_NEKO_ADDON_API_VERSION) {
        return REAPER_NEKO_ADDON_UNSUPPORTED_API_VERSION;
    }
    if (!valid_id(descriptor->id)) {
        return REAPER_NEKO_ADDON_INVALID_ID;
    }
    if (!is_known_category(descriptor->category)) {
        return REAPER_NEKO_ADDON_INVALID_CATEGORY;
    }

    expected_readiness = strcmp(descriptor->category, "language-adapter") == 0
        ? "catalog-only"
        : "not-an-executable-surface";
    if (strcmp(descriptor->readiness, expected_readiness) != 0) {
        return REAPER_NEKO_ADDON_INVALID_READINESS;
    }
    return REAPER_NEKO_ADDON_OK;
}

const char *reaper_neko_addon_status_name(ReaperNekoAddonStatus status)
{
    switch (status) {
    case REAPER_NEKO_ADDON_OK: return "ok";
    case REAPER_NEKO_ADDON_INVALID_ARGUMENT: return "invalid-argument";
    case REAPER_NEKO_ADDON_INVALID_ID: return "invalid-id";
    case REAPER_NEKO_ADDON_UNSUPPORTED_API_VERSION: return "unsupported-api-version";
    case REAPER_NEKO_ADDON_INVALID_CATEGORY: return "invalid-category";
    case REAPER_NEKO_ADDON_INVALID_READINESS: return "invalid-readiness";
    }
    return "unknown-status";
}
