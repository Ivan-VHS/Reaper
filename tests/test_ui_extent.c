#include "reaper/ui_extent.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>

int main(void) {
    ReaperUiDimension dimension = {120.0, 240.0, 480.0};
    ReaperUiOverflow overflow = {0, 0};
    ReaperUiBreakpoint breakpoint = REAPER_UI_BREAKPOINT_NARROW;
    ReaperUiRect rect = {10.0, 20.0, 80.0, 40.0};
    double resolved = -1.0;
    unsigned int duration = 999u;
    size_t columns = 0u;
    size_t rows = 0u;
    int flag = 0;

    assert(reaper_ui_resolve_dimension(&dimension, 180.0, &resolved) && resolved == 180.0);
    assert(reaper_ui_resolve_dimension(&dimension, 80.0, &resolved) && resolved == 120.0);
    dimension.minimum = 500.0;
    assert(!reaper_ui_resolve_dimension(&dimension, 800.0, &resolved));
    dimension.minimum = 120.0;

    assert(reaper_ui_clamp_range(0.0, 10.0, 8.6, 0.5, &resolved));
    assert(fabs(resolved - 8.5) < 0.000001);
    assert(reaper_ui_clamp_range(0.0, 10.0, 99.0, 1.0, &resolved) && resolved == 10.0);
    assert(!reaper_ui_clamp_range(0.0, 10.0, 2.0, 0.0, &resolved));
    assert(!reaper_ui_clamp_range(0.0, 10.0, NAN, 1.0, &resolved));

    assert(reaper_ui_scale_value(100.0, 1.5, 50.0, 120.0, &resolved) && resolved == 120.0);
    assert(!reaper_ui_scale_value(10.0, NAN, 0.0, 20.0, &resolved));

    assert(reaper_ui_extent_overflow(800.0, 600.0, 900.0, 400.0, &overflow));
    assert(overflow.horizontal == 1 && overflow.vertical == 0);
    assert(!reaper_ui_extent_overflow(0.0, 600.0, 900.0, 400.0, &overflow));

    assert(reaper_ui_rect_contains(&rect, 10.0, 20.0, &flag) && flag == 1);
    assert(reaper_ui_rect_contains(&rect, 90.0, 60.0, &flag) && flag == 0);
    assert(reaper_ui_rect_contains(&rect, 89.999, 59.999, &flag) && flag == 1);

    assert(reaper_ui_intervals_overlap(0.0, 10.0, 10.0, 20.0, 0, &flag) && flag == 0);
    assert(reaper_ui_intervals_overlap(0.0, 10.0, 10.0, 20.0, 1, &flag) && flag == 1);
    assert(!reaper_ui_intervals_overlap(5.0, 1.0, 0.0, 2.0, 1, &flag));

    assert(reaper_ui_motion_duration(240u, 1, 0, &duration) && duration == 0u);
    assert(reaper_ui_motion_duration(240u, 0, 1, &duration) && duration == 80u);
    assert(reaper_ui_motion_duration(60u, 0, 0, &duration) && duration == 60u);
    assert(!reaper_ui_motion_duration(60001u, 0, 0, &duration));

    assert(reaper_ui_breakpoint_for_width(820.0, &breakpoint) && breakpoint == REAPER_UI_BREAKPOINT_NARROW);
    assert(reaper_ui_breakpoint_for_width(821.0, &breakpoint) && breakpoint == REAPER_UI_BREAKPOINT_MEDIUM);
    assert(reaper_ui_breakpoint_for_width(1281.0, &breakpoint) && breakpoint == REAPER_UI_BREAKPOINT_WIDE);

    assert(reaper_ui_grid_plan(7u, 100.0, 12.0, 224.0, 1, &columns, &rows, &flag));
    assert(columns == 2u && rows == 4u && flag == 0);
    assert(reaper_ui_grid_plan(3u, 80.0, 8.0, 300.0, 0, &columns, &rows, &flag));
    assert(columns == 3u && rows == 1u && flag == 0);
    assert(reaper_ui_grid_plan(2u, 100.0, 8.0, 80.0, 1, &columns, &rows, &flag));
    assert(columns == 1u && rows == 2u && flag == 1);
    assert(!reaper_ui_grid_plan(0u, 80.0, 8.0, 300.0, 1, &columns, &rows, &flag));


    {
        ReaperUiShellLayout layout = {0};
        ReaperUiShellLayout unchanged = {0};
        assert(reaper_ui_shell_layout(1440.0, 900.0, 1, 1, 1, 180.0, &layout));
        assert(layout.breakpoint == REAPER_UI_BREAKPOINT_WIDE);
        assert(layout.navigation_rail.width == 64.0);
        assert(layout.workspace_sidebar.width == 240.0);
        assert(layout.inspector.width == 296.0);
        assert(layout.primary.width >= 320.0);
        assert(layout.bottom_drawer.height == 180.0);
        assert(layout.sidebar_collapsed == 0 && layout.inspector_collapsed == 0);
        assert(layout.bottom_drawer_collapsed == 0);

        assert(reaper_ui_shell_layout(1100.0, 760.0, 1, 1, 1, 200.0, &layout));
        assert(layout.breakpoint == REAPER_UI_BREAKPOINT_MEDIUM);
        assert(layout.navigation_rail.width == 56.0);
        assert(layout.workspace_sidebar.width == 216.0);
        assert(layout.inspector_collapsed == 1);
        assert(layout.primary.width >= 280.0);

        assert(reaper_ui_shell_layout(900.0, 760.0, 1, 1, 1, 200.0, &layout));
        assert(layout.workspace_sidebar.width == 0.0);
        assert(layout.sidebar_collapsed == 1);
        assert(layout.inspector_collapsed == 1);
        assert(layout.primary.width == 844.0);

        assert(reaper_ui_shell_layout(800.0, 480.0, 1, 1, 1, 180.0, &layout));
        assert(layout.breakpoint == REAPER_UI_BREAKPOINT_NARROW);
        assert(layout.navigation_rail.width == 0.0);
        assert(layout.workspace_sidebar.width == 0.0);
        assert(layout.inspector.width == 0.0);
        assert(layout.bottom_drawer_collapsed == 1);
        assert(layout.primary.width == 800.0);

        unchanged.primary.width = 123.0;
        assert(!reaper_ui_shell_layout(319.0, 480.0, 1, 1, 1, 180.0, &unchanged));
        assert(unchanged.primary.width == 123.0);
        assert(!reaper_ui_shell_layout(800.0, 480.0, 2, 1, 1, 180.0, &unchanged));
        assert(!reaper_ui_shell_layout(800.0, 480.0, 1, 1, 1, NAN, &unchanged));
        assert(!reaper_ui_shell_layout(800.0, 480.0, 1, 1, 1, 180.0, NULL));
    }

    puts("Reaper UI extent tests passed.");
    return 0;
}
