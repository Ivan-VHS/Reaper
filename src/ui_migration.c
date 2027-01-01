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
