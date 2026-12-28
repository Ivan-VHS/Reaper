#ifndef REAPER_UI_MIGRATION_H
#define REAPER_UI_MIGRATION_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Evidence required before a legacy UI source or renderer may be retired.
 * This mask intentionally has more than four independent gates; a parser
 * compiling a screen is not evidence of behavioural or platform parity.
 */
#define REAPER_UI_MIGRATION_SOURCE_INVENTORY       (UINT64_C(1) << 0)
#define REAPER_UI_MIGRATION_INTERNAL_PARSE         (UINT64_C(1) << 1)
#define REAPER_UI_MIGRATION_SEMANTIC_PARITY        (UINT64_C(1) << 2)
#define REAPER_UI_MIGRATION_TYPED_IR               (UINT64_C(1) << 3)
#define REAPER_UI_MIGRATION_RENDERER_PARITY        (UINT64_C(1) << 4)
#define REAPER_UI_MIGRATION_INTERACTION_PARITY     (UINT64_C(1) << 5)
#define REAPER_UI_MIGRATION_ACCESSIBILITY_PARITY   (UINT64_C(1) << 6)
#define REAPER_UI_MIGRATION_RESOURCE_POLICY        (UINT64_C(1) << 7)
#define REAPER_UI_MIGRATION_DIFFERENTIAL_TESTS     (UINT64_C(1) << 8)
#define REAPER_UI_MIGRATION_TARGET_BUILD           (UINT64_C(1) << 9)
#define REAPER_UI_MIGRATION_ROLLBACK_VALIDATED     (UINT64_C(1) << 10)

#define REAPER_UI_MIGRATION_REQUIRED_EVIDENCE ( \
    REAPER_UI_MIGRATION_SOURCE_INVENTORY | \
    REAPER_UI_MIGRATION_INTERNAL_PARSE | \
    REAPER_UI_MIGRATION_SEMANTIC_PARITY | \
    REAPER_UI_MIGRATION_TYPED_IR | \
    REAPER_UI_MIGRATION_RENDERER_PARITY | \
    REAPER_UI_MIGRATION_INTERACTION_PARITY | \
    REAPER_UI_MIGRATION_ACCESSIBILITY_PARITY | \
    REAPER_UI_MIGRATION_RESOURCE_POLICY | \
    REAPER_UI_MIGRATION_DIFFERENTIAL_TESTS | \
    REAPER_UI_MIGRATION_TARGET_BUILD | \
    REAPER_UI_MIGRATION_ROLLBACK_VALIDATED)

/*
 * Return 1 when the evidence mask is valid and write the missing evidence.
 * Return 0 for a null output pointer or any unknown evidence bit; on failure
 * the caller's output is left unchanged.
 */
int reaper_ui_migration_missing_evidence(uint64_t evidence, uint64_t *missing);

/*
 * Return 1 for valid input and write whether the legacy surface can be retired.
 * Retirement is allowed only when every required evidence bit is present.
 */
int reaper_ui_migration_can_retire_legacy(uint64_t evidence, int *can_retire);


/* Maximum independently qualified surfaces in one atomic retirement batch. */
#define REAPER_UI_MIGRATION_MAX_SURFACES 256u

/*
 * The batch can retire only when every surface has all required evidence.
 * All masks are validated before output is written. Input/output arrays may
 * alias because per-surface results are staged before they are copied.
 */
int reaper_ui_migration_can_retire_batch(
    const uint64_t *surface_evidence,
    size_t surface_count,
    uint64_t *missing_by_surface,
    size_t missing_capacity,
    int *can_retire
);

#ifdef __cplusplus
}
#endif

#endif
