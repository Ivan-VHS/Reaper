#include "reaper/ui_migration.h"

int reaper_ui_migration_missing_evidence(uint64_t evidence, uint64_t *missing) {
    if (missing == 0 || (evidence & ~REAPER_UI_MIGRATION_REQUIRED_EVIDENCE) != 0u) {
        return 0;
    }

    *missing = REAPER_UI_MIGRATION_REQUIRED_EVIDENCE & ~evidence;
    return 1;
}

int reaper_ui_migration_can_retire_legacy(uint64_t evidence, int *can_retire) {
    uint64_t missing;

    if (can_retire == 0 || !reaper_ui_migration_missing_evidence(evidence, &missing)) {
        return 0;
    }

    *can_retire = missing == 0u;
    return 1;
}

int reaper_ui_migration_can_retire_batch(
    const uint64_t *surface_evidence,
    size_t surface_count,
    uint64_t *missing_by_surface,
    size_t missing_capacity,
    int *can_retire
) {
    uint64_t calculated[REAPER_UI_MIGRATION_MAX_SURFACES];
    size_t index;
    int all_ready = 1;

    if (surface_evidence == 0 || missing_by_surface == 0 || can_retire == 0 ||
        surface_count == 0u ||
        surface_count > REAPER_UI_MIGRATION_MAX_SURFACES ||
        missing_capacity < surface_count) {
        return 0;
    }

    /* Validate the complete input before touching caller-owned outputs. */
    for (index = 0u; index < surface_count; ++index) {
        if ((surface_evidence[index] & ~REAPER_UI_MIGRATION_REQUIRED_EVIDENCE) != 0u) {
            return 0;
        }
    }

    for (index = 0u; index < surface_count; ++index) {
        calculated[index] =
            REAPER_UI_MIGRATION_REQUIRED_EVIDENCE & ~surface_evidence[index];
        if (calculated[index] != 0u) {
            all_ready = 0;
        }
    }

    for (index = 0u; index < surface_count; ++index) {
        missing_by_surface[index] = calculated[index];
    }
    *can_retire = all_ready;
    return 1;
}
