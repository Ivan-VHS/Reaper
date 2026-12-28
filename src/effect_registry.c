#include "reaper/effect_registry.h"

#include <stddef.h>
#include <string.h>

typedef struct {
    const char *name;
    ReaperSourceEffect effect;
} EffectName;

static const EffectName EFFECT_NAMES[] = {
    { "console", REAPER_SOURCE_EFFECT_CONSOLE },
    { "filesystem", REAPER_SOURCE_EFFECT_FILESYSTEM },
    { "network", REAPER_SOURCE_EFFECT_NETWORK },
    { "clock", REAPER_SOURCE_EFFECT_CLOCK },
    { "native", REAPER_SOURCE_EFFECT_NATIVE },
    { "process", REAPER_SOURCE_EFFECT_PROCESS },
    { "device", REAPER_SOURCE_EFFECT_DEVICE },
    { "unsafe", REAPER_SOURCE_EFFECT_UNSAFE },
    { "allocate", REAPER_SOURCE_EFFECT_ALLOCATE },
    { "synchronize", REAPER_SOURCE_EFFECT_SYNCHRONIZE }
};

typedef struct {
    const char *name;
    uint32_t effects;
} BuiltinRequirement;

#define EFFECT_BIT(effect) REAPER_SOURCE_EFFECT_BIT(effect)

static const BuiltinRequirement BUILTIN_REQUIREMENTS[] = {
    { "say", EFFECT_BIT(REAPER_SOURCE_EFFECT_CONSOLE) },
    { "ask", EFFECT_BIT(REAPER_SOURCE_EFFECT_CONSOLE) },
    { "file_open", EFFECT_BIT(REAPER_SOURCE_EFFECT_FILESYSTEM) |
                   EFFECT_BIT(REAPER_SOURCE_EFFECT_ALLOCATE) },
    { "file_read", EFFECT_BIT(REAPER_SOURCE_EFFECT_FILESYSTEM) },
    { "file_write", EFFECT_BIT(REAPER_SOURCE_EFFECT_FILESYSTEM) },
    { "file_close", EFFECT_BIT(REAPER_SOURCE_EFFECT_FILESYSTEM) },
    { "with_file", EFFECT_BIT(REAPER_SOURCE_EFFECT_FILESYSTEM) |
                   EFFECT_BIT(REAPER_SOURCE_EFFECT_ALLOCATE) },
    { "read_json", EFFECT_BIT(REAPER_SOURCE_EFFECT_FILESYSTEM) },
    { "write_json", EFFECT_BIT(REAPER_SOURCE_EFFECT_FILESYSTEM) },
    { "app_run", EFFECT_BIT(REAPER_SOURCE_EFFECT_PROCESS) },
    { "ffi_open", EFFECT_BIT(REAPER_SOURCE_EFFECT_NATIVE) },
    { "ffi_bind", EFFECT_BIT(REAPER_SOURCE_EFFECT_NATIVE) },
    { "ffi_close", EFFECT_BIT(REAPER_SOURCE_EFFECT_NATIVE) },
    { "pytyliki_open", EFFECT_BIT(REAPER_SOURCE_EFFECT_NATIVE) },
    { "region_begin", EFFECT_BIT(REAPER_SOURCE_EFFECT_ALLOCATE) },
    { "region_end", EFFECT_BIT(REAPER_SOURCE_EFFECT_ALLOCATE) },
    { "heap_collect", EFFECT_BIT(REAPER_SOURCE_EFFECT_ALLOCATE) },
    { "consent_revoke", EFFECT_BIT(REAPER_SOURCE_EFFECT_SYNCHRONIZE) },
    { "maza_refresh", EFFECT_BIT(REAPER_SOURCE_EFFECT_FILESYSTEM) |
                      EFFECT_BIT(REAPER_SOURCE_EFFECT_SYNCHRONIZE) },
    { "maza_detach", EFFECT_BIT(REAPER_SOURCE_EFFECT_SYNCHRONIZE) }
};

int reaper_source_effect_parse(const char *name, ReaperSourceEffect *effect) {
    if (name == NULL || effect == NULL) {
        return 0;
    }

    for (size_t index = 0u;
         index < sizeof EFFECT_NAMES / sizeof EFFECT_NAMES[0];
         ++index) {
        if (strcmp(name, EFFECT_NAMES[index].name) == 0) {
            *effect = EFFECT_NAMES[index].effect;
            return 1;
        }
    }

    *effect = REAPER_SOURCE_EFFECT_INVALID;
    return 0;
}

const char *reaper_source_effect_name(ReaperSourceEffect effect) {
    if (effect <= REAPER_SOURCE_EFFECT_INVALID ||
        effect >= REAPER_SOURCE_EFFECT_COUNT) {
        return NULL;
    }

    for (size_t index = 0u;
         index < sizeof EFFECT_NAMES / sizeof EFFECT_NAMES[0];
         ++index) {
        if (EFFECT_NAMES[index].effect == effect) {
            return EFFECT_NAMES[index].name;
        }
    }

    return NULL;
}

int reaper_source_effect_set_valid(uint32_t effect_mask) {
    return (effect_mask & ~((uint32_t)REAPER_SOURCE_EFFECT_ALL_MASK)) == 0u;
}

int reaper_source_builtin_requirements(
    const char *builtin_name,
    uint32_t *effect_mask
) {
    if (builtin_name == NULL || effect_mask == NULL) {
        return 0;
    }

    for (size_t index = 0u;
         index < sizeof BUILTIN_REQUIREMENTS / sizeof BUILTIN_REQUIREMENTS[0];
         ++index) {
        if (strcmp(builtin_name, BUILTIN_REQUIREMENTS[index].name) == 0) {
            *effect_mask = BUILTIN_REQUIREMENTS[index].effects;
            return 1;
        }
    }

    *effect_mask = 0u;
    return 0;
}
