#include "reaper/neko_addon.h"

#include <assert.h>
#include <stdio.h>

static void test_valid_catalog_descriptors(void)
{
    const ReaperNekoAddonDescriptor core = {
        "flow", "core-runtime", "not-an-executable-surface",
        REAPER_NEKO_ADDON_API_VERSION
    };
    const ReaperNekoAddonDescriptor adapter = {
        "python_adapter", "language-adapter", "catalog-only",
        REAPER_NEKO_ADDON_API_VERSION
    };
    assert(reaper_neko_addon_descriptor_validate(&core) == REAPER_NEKO_ADDON_OK);
    assert(reaper_neko_addon_descriptor_validate(&adapter) == REAPER_NEKO_ADDON_OK);
}

static void test_invalid_descriptors_are_rejected(void)
{
    const ReaperNekoAddonDescriptor bad_id = {
        "Flow", "core-runtime", "not-an-executable-surface",
        REAPER_NEKO_ADDON_API_VERSION
    };
    const ReaperNekoAddonDescriptor bad_version = {
        "flow", "core-runtime", "not-an-executable-surface", 2u
    };
    const ReaperNekoAddonDescriptor bad_category = {
        "flow", "unknown", "not-an-executable-surface",
        REAPER_NEKO_ADDON_API_VERSION
    };
    const ReaperNekoAddonDescriptor promoted_adapter = {
        "python_adapter", "language-adapter", "executable",
        REAPER_NEKO_ADDON_API_VERSION
    };
    const ReaperNekoAddonDescriptor bad_readiness = {
        "flow", "core-runtime", "catalog-only",
        REAPER_NEKO_ADDON_API_VERSION
    };

    assert(reaper_neko_addon_descriptor_validate(&bad_id) == REAPER_NEKO_ADDON_INVALID_ID);
    assert(reaper_neko_addon_descriptor_validate(&bad_version) == REAPER_NEKO_ADDON_UNSUPPORTED_API_VERSION);
    assert(reaper_neko_addon_descriptor_validate(&bad_category) == REAPER_NEKO_ADDON_INVALID_CATEGORY);
    assert(reaper_neko_addon_descriptor_validate(&promoted_adapter) == REAPER_NEKO_ADDON_INVALID_READINESS);
    assert(reaper_neko_addon_descriptor_validate(&bad_readiness) == REAPER_NEKO_ADDON_INVALID_READINESS);
    assert(reaper_neko_addon_descriptor_validate(NULL) == REAPER_NEKO_ADDON_INVALID_ARGUMENT);
}

int main(void)
{
    test_valid_catalog_descriptors();
    test_invalid_descriptors_are_rejected();
    puts("native NEKO add-on descriptor tests passed");
    return 0;
}
