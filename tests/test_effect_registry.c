#include "reaper/effect_registry.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void source_effect_names_are_canonical_and_bounded(void) {
    ReaperSourceEffect effect = REAPER_SOURCE_EFFECT_INVALID;

    assert(reaper_source_effect_parse("console", &effect));
    assert(effect == REAPER_SOURCE_EFFECT_CONSOLE);
    assert(strcmp(reaper_source_effect_name(effect), "console") == 0);

    assert(reaper_source_effect_parse("synchronize", &effect));
    assert(effect == REAPER_SOURCE_EFFECT_SYNCHRONIZE);

    assert(!reaper_source_effect_parse("filesystem.read", &effect));
    assert(effect == REAPER_SOURCE_EFFECT_INVALID);
    assert(!reaper_source_effect_parse(NULL, &effect));
    assert(!reaper_source_effect_parse("console", NULL));
    assert(reaper_source_effect_name(REAPER_SOURCE_EFFECT_INVALID) == NULL);
    assert(reaper_source_effect_name(REAPER_SOURCE_EFFECT_COUNT) == NULL);

    assert(reaper_source_effect_set_valid(REAPER_SOURCE_EFFECT_ALL_MASK));
    assert(!reaper_source_effect_set_valid(
        REAPER_SOURCE_EFFECT_ALL_MASK | (UINT32_C(1) << 10)
    ));
}

static void builtin_effect_requirements_match_semantic_core_v1(void) {
    uint32_t effects = 0u;

    assert(reaper_source_builtin_requirements("file_open", &effects));
    assert(effects == (
        REAPER_SOURCE_EFFECT_BIT(REAPER_SOURCE_EFFECT_FILESYSTEM) |
        REAPER_SOURCE_EFFECT_BIT(REAPER_SOURCE_EFFECT_ALLOCATE)
    ));

    assert(reaper_source_builtin_requirements("ffi_open", &effects));
    assert(effects == REAPER_SOURCE_EFFECT_BIT(REAPER_SOURCE_EFFECT_NATIVE));

    assert(reaper_source_builtin_requirements("consent_revoke", &effects));
    assert(effects == REAPER_SOURCE_EFFECT_BIT(REAPER_SOURCE_EFFECT_SYNCHRONIZE));

    assert(reaper_source_builtin_requirements("maza_refresh", &effects));
    assert(effects == (
        REAPER_SOURCE_EFFECT_BIT(REAPER_SOURCE_EFFECT_FILESYSTEM) |
        REAPER_SOURCE_EFFECT_BIT(REAPER_SOURCE_EFFECT_SYNCHRONIZE)
    ));

    assert(!reaper_source_builtin_requirements("resource_stats", &effects));
    assert(effects == 0u);
    assert(!reaper_source_builtin_requirements("unknown_host_call", &effects));
    assert(!reaper_source_builtin_requirements("say", NULL));
}

int main(void) {
    source_effect_names_are_canonical_and_bounded();
    builtin_effect_requirements_match_semantic_core_v1();
    puts("REAPER_SOURCE_EFFECT_REGISTRY_OK");
    return 0;
}
