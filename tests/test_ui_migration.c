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

    {
        const uint64_t batch_evidence[3] = {complete, one_gap, complete};
        uint64_t batch_missing[3] = {UINT64_C(11), UINT64_C(22), UINT64_C(33)};
        int batch_can_retire = -1;

        assert(reaper_ui_migration_can_retire_batch(
            batch_evidence, 3u, batch_missing, 3u, &batch_can_retire));
        assert(batch_missing[0] == 0u);
        assert(batch_missing[1] == REAPER_UI_MIGRATION_RENDERER_PARITY);
        assert(batch_missing[2] == 0u);
        assert(batch_can_retire == 0);
    }

    {
        uint64_t inout[2] = {complete, one_gap};
        int batch_can_retire = -1;

        assert(reaper_ui_migration_can_retire_batch(
            inout, 2u, inout, 2u, &batch_can_retire));
        assert(inout[0] == 0u);
        assert(inout[1] == REAPER_UI_MIGRATION_RENDERER_PARITY);
        assert(batch_can_retire == 0);
    }

    {
        const uint64_t invalid_batch[2] = {
            complete, complete | (UINT64_C(1) << 63)
        };
        uint64_t untouched[2] = {UINT64_C(101), UINT64_C(202)};
        int untouched_status = 17;

        assert(!reaper_ui_migration_can_retire_batch(
            invalid_batch, 2u, untouched, 2u, &untouched_status));
        assert(untouched[0] == UINT64_C(101));
        assert(untouched[1] == UINT64_C(202));
        assert(untouched_status == 17);
    }

    {
        const uint64_t one_surface[1] = {complete};
        uint64_t untouched = UINT64_C(303);
        int untouched_status = 19;

        assert(!reaper_ui_migration_can_retire_batch(
            one_surface, 1u, &untouched, 0u, &untouched_status));
        assert(untouched == UINT64_C(303));
        assert(untouched_status == 19);
        assert(!reaper_ui_migration_can_retire_batch(
            one_surface, 0u, &untouched, 1u, &untouched_status));
        assert(!reaper_ui_migration_can_retire_batch(
            one_surface, REAPER_UI_MIGRATION_MAX_SURFACES + 1u,
            &untouched, REAPER_UI_MIGRATION_MAX_SURFACES + 1u,
            &untouched_status));
        assert(!reaper_ui_migration_can_retire_batch(
            0, 1u, &untouched, 1u, &untouched_status));
        assert(!reaper_ui_migration_can_retire_batch(
            one_surface, 1u, &untouched, 1u, 0));
    }

    puts("Reaper UI migration evidence tests passed.");
    return 0;
}
