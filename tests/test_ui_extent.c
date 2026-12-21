#include "reaper/ui_extent.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>

int main(void) {
    ReaperUiDimension dimension = {120.0, 240.0, 480.0};
    ReaperUiOverflow overflow = {0, 0};
    ReaperUiTargetSize target = {0.0, 0.0};
    ReaperUiBreakpoint breakpoint = REAPER_UI_BREAKPOINT_NARROW;
    ReaperUiRect rect = {10.0, 20.0, 80.0, 40.0};
    ReaperUiRect fitted = {-1.0, -1.0, -1.0, -1.0};
    ReaperUiRect unchanged;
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

    assert(reaper_ui_resolve_target_size(28.0, 32.0, REAPER_UI_MINIMUM_TARGET_EDGE, &target));
    assert(target.width == 44.0 && target.height == 44.0);
    assert(reaper_ui_resolve_target_size(48.0, 52.0, REAPER_UI_MINIMUM_TARGET_EDGE, &target));
    assert(target.width == 48.0 && target.height == 52.0);
    target.width = 17.0;
    target.height = 19.0;
    assert(!reaper_ui_resolve_target_size(NAN, 32.0, 44.0, &target));
    assert(target.width == 17.0 && target.height == 19.0);
    assert(!reaper_ui_resolve_target_size(28.0, 32.0, 300.0, &target));

    assert(reaper_ui_extent_overflow(800.0, 600.0, 900.0, 400.0, &overflow));
    assert(overflow.horizontal == 1 && overflow.vertical == 0);
    assert(!reaper_ui_extent_overflow(0.0, 600.0, 900.0, 400.0, &overflow));

    assert(reaper_ui_aspect_fit(1920.0, 1080.0, 16.0, 9.0, 640.0, 360.0, &fitted));
    assert(fabs(fitted.x) < 0.000001 && fabs(fitted.y) < 0.000001);
    assert(fabs(fitted.width - 1920.0) < 0.000001);
    assert(fabs(fitted.height - 1080.0) < 0.000001);

    assert(reaper_ui_aspect_fit(1440.0, 1080.0, 16.0, 9.0, 640.0, 360.0, &fitted));
    assert(fabs(fitted.x) < 0.000001 && fabs(fitted.y - 135.0) < 0.000001);
    assert(fabs(fitted.width - 1440.0) < 0.000001);
    assert(fabs(fitted.height - 810.0) < 0.000001);

    assert(reaper_ui_aspect_fit(1080.0, 1920.0, 16.0, 9.0, 640.0, 360.0, &fitted));
    assert(fabs(fitted.x) < 0.000001 && fabs(fitted.y - 656.25) < 0.000001);
    assert(fabs(fitted.width - 1080.0) < 0.000001);
    assert(fabs(fitted.height - 607.5) < 0.000001);

    unchanged = fitted;
    assert(!reaper_ui_aspect_fit(1440.0, 1080.0, 16.0, 9.0, 1600.0, 360.0, &fitted));
    assert(fitted.x == unchanged.x && fitted.y == unchanged.y);
    assert(fitted.width == unchanged.width && fitted.height == unchanged.height);
    assert(!reaper_ui_aspect_fit(1440.0, 1080.0, 16.0, 0.0, 0.0, 0.0, &fitted));
    assert(!reaper_ui_aspect_fit(NAN, 1080.0, 16.0, 9.0, 0.0, 0.0, &fitted));
    assert(!reaper_ui_aspect_fit(1440.0, 1080.0, 16.0, 9.0, 0.0, NAN, &fitted));

    assert(reaper_ui_rect_contains(&rect, 10.0, 20.0, &flag) && flag == 1);
    assert(reaper_ui_rect_contains(&rect, 90.0, 60.0, &flag) && flag == 0);
    assert(reaper_ui_rect_contains(&rect, 89.999, 59.999, &flag) && flag == 1);


    {
        ReaperUiRect work_area = {-1920.0, 0.0, 1920.0, 1080.0};
        ReaperUiRect popup = {0.0, 0.0, 0.0, 0.0};
        assert(reaper_ui_place_popup(&work_area, -1800.0, 100.0,
                                     560.0, 390.0, 12.0, 1, 0, &popup));
        assert(popup.x == -1788.0 && popup.y == 112.0);
        assert(popup.width == 560.0 && popup.height == 390.0);
        assert(reaper_ui_place_popup(&work_area, -10.0, 1050.0,
                                     560.0, 390.0, 12.0, 1, 0, &popup));
        assert(popup.x == -582.0 && popup.y == 648.0);
        assert(reaper_ui_place_popup(&work_area, -960.0, 540.0,
                                     3000.0, 2000.0, 12.0, 1, 1, &popup));
        assert(popup.x == -1920.0 && popup.y == 0.0);
        assert(popup.width == 1920.0 && popup.height == 1080.0);
        {
            ReaperUiRect unchanged = {1.0, 2.0, 3.0, 4.0};
            assert(!reaper_ui_place_popup(&work_area, 0.0, 0.0,
                                          NAN, 20.0, 0.0, 1, 0, &unchanged));
            assert(unchanged.x == 1.0 && unchanged.y == 2.0);
        }
    }

    assert(reaper_ui_intervals_overlap(0.0, 10.0, 10.0, 20.0, 0, &flag) && flag == 0);
    assert(reaper_ui_intervals_overlap(0.0, 10.0, 10.0, 20.0, 1, &flag) && flag == 1);
    assert(!reaper_ui_intervals_overlap(5.0, 1.0, 0.0, 2.0, 1, &flag));

    assert(reaper_ui_motion_duration(240u, 1, 0, &duration) && duration == 0u);
    assert(reaper_ui_motion_duration(240u, 0, 1, &duration) && duration == 80u);
    assert(reaper_ui_motion_duration(60u, 0, 0, &duration) && duration == 60u);

    assert(reaper_ui_accessible_target_extent(32.0, 1.0, 44.0, &resolved));
    assert(resolved == 44.0);
    assert(reaper_ui_accessible_target_extent(40.0, 2.0, 44.0, &resolved));
    assert(resolved == 40.0);
    assert(reaper_ui_accessible_target_extent(32.0, 0.5, 44.0, &resolved));
    assert(resolved == 88.0);
    resolved = -1.0;
    assert(!reaper_ui_accessible_target_extent(32.0, 0.0, 44.0, &resolved));
    assert(resolved == -1.0);
    assert(!reaper_ui_accessible_target_extent(NAN, 1.0, 44.0, &resolved));
    assert(resolved == -1.0);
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
        ReaperUiShellLayout shell = {0.0, 0.0, 0.0, REAPER_UI_BREAKPOINT_NARROW, 0, 0, 999u};
        assert(reaper_ui_resolve_shell_layout(760.0, 720.0, 1, 0, &shell));
        assert(shell.breakpoint == REAPER_UI_BREAKPOINT_NARROW);
        assert(shell.compact_navigation == 1 && shell.sidebar_width == 0.0);
        assert(shell.inspector_visible == 0 && shell.inspector_width == 0.0);
        assert(shell.motion_duration_ms == 80u && shell.content_width == 760.0);

        assert(reaper_ui_resolve_shell_layout(1024.0, 768.0, 1, 0, &shell));
        assert(shell.breakpoint == REAPER_UI_BREAKPOINT_MEDIUM);
        assert(shell.sidebar_width == 208.0 && shell.inspector_visible == 0);
        assert(shell.content_width == 816.0);

        assert(reaper_ui_resolve_shell_layout(1600.0, 900.0, 1, 0, &shell));
        assert(shell.breakpoint == REAPER_UI_BREAKPOINT_WIDE);
        assert(shell.sidebar_width == 240.0 && shell.inspector_width == 300.0);
        assert(shell.inspector_visible == 1 && shell.content_width == 1060.0);

        assert(reaper_ui_resolve_shell_layout(1600.0, 900.0, 0, 1, &shell));
        assert(shell.inspector_visible == 0 && shell.inspector_width == 0.0);
        assert(shell.motion_duration_ms == 0u);

        {
            const ReaperUiShellLayout previous = shell;
            assert(!reaper_ui_resolve_shell_layout(319.0, 900.0, 0, 0, &shell));
            assert(shell.content_width == previous.content_width);
            assert(!reaper_ui_resolve_shell_layout(1600.0, 900.0, 2, 0, &shell));
            assert(shell.content_width == previous.content_width);
            assert(!reaper_ui_resolve_shell_layout(1600.0, 900.0, 0, 0, NULL));
        }
    }

    puts("Reaper UI extent tests passed.");
    return 0;
}
