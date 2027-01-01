#ifndef REAPER_BUA_H
#define REAPER_BUA_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * BUA (Base Unified Architecture) is the canonical public map of Reaper's
 * language and runtime foundations. It does not grant host capabilities and
 * it does not execute legacy framework callbacks.
 *
 * The v1 registry is allocation-free and immutable. It gives applications,
 * tools and migration code one stable way to discover the canonical domains
 * and the legacy framework names routed into those domains.
 */

#define REAPER_BUA_ABI_VERSION UINT32_C(1)
#define REAPER_BUA_DOMAIN_COUNT UINT32_C(12)
#define REAPER_BUA_LEGACY_BINDING_COUNT UINT32_C(30)

typedef struct {
    const char *id;
    const char *name;
    const char *contract;
    const char *responsibility;
} ReaperBUADomain;

typedef enum {
    REAPER_BUA_LEGACY_INVENTORY_ONLY = 1
} ReaperBUALegacyState;

typedef struct {
    const char *id;
    const char *name;
    const char *domain_id;
    const char *source_registry;
    ReaperBUALegacyState state;
} ReaperBUALegacyBinding;

uint32_t reaper_bua_abi_version(void);

size_t reaper_bua_domain_count(void);
const ReaperBUADomain *reaper_bua_domain_at(size_t index);
const ReaperBUADomain *reaper_bua_domain_find(const char *id_or_name);

size_t reaper_bua_legacy_binding_count(void);
const ReaperBUALegacyBinding *reaper_bua_legacy_binding_at(size_t index);
const ReaperBUALegacyBinding *reaper_bua_legacy_binding_find(
    const char *id_or_name
);

/* Returns 1 only when every identifier is unique and every route is valid. */
int reaper_bua_catalog_validate(void);

const char *reaper_bua_legacy_state_name(ReaperBUALegacyState state);

#ifdef __cplusplus
}
#endif

#endif
