#include "reaper/ui_layout.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>

int main(void) {
    ReaperUiFlexItem grow_items[2] = {
        {40.0, 60.0, 120.0, 1.0, 1.0},
        {40.0, 60.0, 120.0, 1.0, 1.0}
    };
    ReaperUiFlexItem shrink_items[2] = {
        {40.0, 80.0, 120.0, 0.0, 1.0},
        {40.0, 80.0, 120.0, 0.0, 1.0}
    };
    ReaperUiFlexItem fixed_items[2] = {
        {40.0, 60.0, 60.0, 0.0, 0.0},
        {40.0, 60.0, 60.0, 0.0, 0.0}
    };
    ReaperUiFlexSlot slots[2] = {{-1.0, -1.0}, {-1.0, -1.0}};
    int overflow = 7;
    ReaperUiFlexItem invalid[1] = {{50.0, 40.0, 60.0, 1.0, 1.0}};

    assert(reaper_ui_flex_plan(grow_items, 2u, 200.0, 10.0, slots, &overflow));
    assert(overflow == 0);
    assert(fabs(slots[0].size - 95.0) < 0.000001);
    assert(fabs(slots[1].position - 105.0) < 0.000001);
    assert(fabs(slots[1].size - 95.0) < 0.000001);

    assert(reaper_ui_flex_plan(shrink_items, 2u, 130.0, 10.0, slots, &overflow));
    assert(overflow == 0);
    assert(fabs(slots[0].size - 60.0) < 0.000001);
    assert(fabs(slots[1].size - 60.0) < 0.000001);

    assert(reaper_ui_flex_plan(shrink_items, 2u, 70.0, 10.0, slots, &overflow));
    assert(overflow == 1);
    assert(fabs(slots[0].size - 40.0) < 0.000001);
    assert(fabs(slots[1].position - 50.0) < 0.000001);

    assert(reaper_ui_flex_plan(fixed_items, 2u, 240.0, 10.0, slots, &overflow));
    assert(overflow == 0);
    assert(slots[0].size == 60.0 && slots[1].size == 60.0);

    slots[0].position = 123.0;
    assert(!reaper_ui_flex_plan(invalid, 1u, 100.0, 0.0, slots, &overflow));
    assert(slots[0].position == 123.0);
    assert(!reaper_ui_flex_plan(grow_items, 129u, 100.0, 0.0, slots, &overflow));
    assert(!reaper_ui_flex_plan(grow_items, 2u, NAN, 0.0, slots, &overflow));
    assert(!reaper_ui_flex_plan(grow_items, 2u, 100.0, -1.0, slots, &overflow));

    puts("Reaper UI layout tests passed.");
    return 0;
}
