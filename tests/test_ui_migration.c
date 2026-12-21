#include "reaper/ui_migration.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

int main(void) {
    const uint64_t complete = REAPER_UI_MIGRATION_REQUIRED_EVIDENCE;
    const uint64_t one_gap = complete & ~REAPER_UI_MIGRATION_RENDERER_PARITY;
    uint64_t missing = 0u;
    int can_retire = -1;

    assert(reaper_ui_migration_missing_evidence(0u, &missing));
    assert(missing == complete);

    assert(reaper_ui_migration_can_retire_legacy(0u, &can_retire));
    assert(can_retire == 0);

    assert(reaper_ui_migration_missing_evidence(one_gap, &missing));
    assert(missing == REAPER_UI_MIGRATION_RENDERER_PARITY);
    assert(reaper_ui_migration_can_retire_legacy(one_gap, &can_retire));
    assert(can_retire == 0);

    assert(reaper_ui_migration_missing_evidence(complete, &missing));
    assert(missing == 0u);
    assert(reaper_ui_migration_can_retire_legacy(complete, &can_retire));
    assert(can_retire == 1);

    missing = UINT64_C(0x55);
    assert(!reaper_ui_migration_missing_evidence(complete | (UINT64_C(1) << 63), &missing));
    assert(missing == UINT64_C(0x55));

    can_retire = 73;
    assert(!reaper_ui_migration_can_retire_legacy(complete | (UINT64_C(1) << 63), &can_retire));
    assert(can_retire == 73);
    assert(!reaper_ui_migration_missing_evidence(complete, 0));
    assert(!reaper_ui_migration_can_retire_legacy(complete, 0));

    puts("Reaper UI migration evidence tests passed.");
    return 0;
}
