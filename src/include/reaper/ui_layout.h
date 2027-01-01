#ifndef REAPER_UI_LAYOUT_H
#define REAPER_UI_LAYOUT_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_UI_FLEX_MAX_ITEMS 128u
#define REAPER_UI_FLEX_MAX_EXTENT 1000000.0

typedef struct {
    double minimum;
    double preferred;
    double maximum;
    double grow;
    double shrink;
} ReaperUiFlexItem;

typedef struct {
    double position;
    double size;
} ReaperUiFlexSlot;

/*
 * Resolve an axis-neutral flex row or column into ordered slots.
 * The host maps position/size to X/width or Y/height.
 *
 * Returns 1 on success and 0 on invalid input. Output buffers are not
 * modified when validation fails. Unsatisfied minimums are reported through
 * overflow rather than clipped.
 */
int reaper_ui_flex_plan(
    const ReaperUiFlexItem *items,
    size_t item_count,
    double available_extent,
    double gap,
    ReaperUiFlexSlot *slots,
    int *overflow
);

#ifdef __cplusplus
}
#endif

#endif
