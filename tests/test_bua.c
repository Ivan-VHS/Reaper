#include "reaper/bua_core.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void catalog_has_one_canonical_surface(void) {
    assert(reaper_bua_abi_version() == REAPER_BUA_ABI_VERSION);
    assert(reaper_bua_domain_count() == REAPER_BUA_DOMAIN_COUNT);
    assert(reaper_bua_legacy_binding_count() == REAPER_BUA_LEGACY_BINDING_COUNT);
    assert(reaper_bua_catalog_validate() == 1);
    assert(reaper_bua_domain_at(REAPER_BUA_DOMAIN_COUNT) == NULL);
    assert(reaper_bua_legacy_binding_at(REAPER_BUA_LEGACY_BINDING_COUNT) == NULL);
}

static void domain_lookup_is_case_insensitive(void) {
    const ReaperBUADomain *by_id = reaper_bua_domain_find("LANGUAGE");
    const ReaperBUADomain *by_name = reaper_bua_domain_find("Language Core");

    assert(by_id != NULL);
    assert(by_name == by_id);
    assert(strcmp(by_id->contract, "reaper.bua.language.v1") == 0);
    assert(reaper_bua_domain_find(NULL) == NULL);
    assert(reaper_bua_domain_find("") == NULL);
    assert(reaper_bua_domain_find("not-a-domain") == NULL);
}

static void every_legacy_entry_routes_to_a_canonical_domain(void) {
    for (size_t i = 0U; i < reaper_bua_legacy_binding_count(); ++i) {
        const ReaperBUALegacyBinding *binding = reaper_bua_legacy_binding_at(i);
        const ReaperBUADomain *domain;

        assert(binding != NULL);
        domain = reaper_bua_domain_find(binding->domain_id);
        assert(domain != NULL);
        assert(binding->state == REAPER_BUA_LEGACY_INVENTORY_ONLY);
        assert(strcmp(reaper_bua_legacy_state_name(binding->state),
                      "inventory-only") == 0);
    }
}

static void legacy_lookup_resolves_identifier_and_display_name(void) {
    const ReaperBUALegacyBinding *by_id =
        reaper_bua_legacy_binding_find("PORTABLE-BORTABLE");
    const ReaperBUALegacyBinding *by_name =
        reaper_bua_legacy_binding_find("Portable Bortable");

    assert(by_id != NULL);
    assert(by_name == by_id);
    assert(strcmp(by_id->domain_id, "interop") == 0);
    assert(reaper_bua_legacy_binding_find(NULL) == NULL);
    assert(reaper_bua_legacy_binding_find("") == NULL);
    assert(reaper_bua_legacy_binding_find("missing") == NULL);
}

int main(void) {
    catalog_has_one_canonical_surface();
    domain_lookup_is_case_insensitive();
    every_legacy_entry_routes_to_a_canonical_domain();
    legacy_lookup_resolves_identifier_and_display_name();
    puts("BUA native tests: 4 groups passed");
    return 0;
}
