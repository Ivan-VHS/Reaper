#ifndef REAPER_EFFECT_REGISTRY_H
#define REAPER_EFFECT_REGISTRY_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_SOURCE_EFFECT_REGISTRY_VERSION 1u

/*
 * Coarse source-language effects from reaper.semantic-core/v1.
 *
 * These requirements describe what a function may need. They are not
 * capability tokens, OS permissions, or proof that a host operation is safe.
 */
typedef enum {
    REAPER_SOURCE_EFFECT_INVALID = 0,
    REAPER_SOURCE_EFFECT_CONSOLE,
    REAPER_SOURCE_EFFECT_FILESYSTEM,
    REAPER_SOURCE_EFFECT_NETWORK,
    REAPER_SOURCE_EFFECT_CLOCK,
    REAPER_SOURCE_EFFECT_NATIVE,
    REAPER_SOURCE_EFFECT_PROCESS,
    REAPER_SOURCE_EFFECT_DEVICE,
    REAPER_SOURCE_EFFECT_UNSAFE,
    REAPER_SOURCE_EFFECT_ALLOCATE,
    REAPER_SOURCE_EFFECT_SYNCHRONIZE,
    REAPER_SOURCE_EFFECT_COUNT
} ReaperSourceEffect;

#define REAPER_SOURCE_EFFECT_BIT(effect) \
    (UINT32_C(1) << ((uint32_t)(effect) - UINT32_C(1)))

#define REAPER_SOURCE_EFFECT_ALL_MASK \
    ((UINT32_C(1) << ((uint32_t)REAPER_SOURCE_EFFECT_COUNT - UINT32_C(1))) - UINT32_C(1))

/* Return 1 for a recognized effect name and 0 for invalid input. */
int reaper_source_effect_parse(const char *name, ReaperSourceEffect *effect);

/* Return the canonical v1 name, or NULL for an invalid enum value. */
const char *reaper_source_effect_name(ReaperSourceEffect effect);

/* Check that a bitset contains only the ten canonical v1 source effects. */
int reaper_source_effect_set_valid(uint32_t effect_mask);

/*
 * Return 1 when a builtin has an explicit v1 effect requirement and write its
 * bitset to effect_mask. Return 0 for a null/unknown/unlisted builtin. A return
 * value of 0 does not classify an arbitrary host function as pure.
 */
int reaper_source_builtin_requirements(
    const char *builtin_name,
    uint32_t *effect_mask
);

#ifdef __cplusplus
}
#endif

#endif
