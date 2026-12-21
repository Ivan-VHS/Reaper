#include "reaper/ui_extent.h"

#include <math.h>
#include <string.h>

static int finite_between(double value, double minimum, double maximum) {
    return isfinite(value) && value >= minimum && value <= maximum;
}

static double clamp_double(double value, double minimum, double maximum) {
    if (value < minimum) return minimum;
    if (value > maximum) return maximum;
    return value;
}

int reaper_ui_resolve_dimension(const ReaperUiDimension *dimension, double available, double *resolved) {
    double result;
    if (dimension == NULL || resolved == NULL) return 0;
    if (!finite_between(available, 0.0, REAPER_UI_GEOMETRY_MAX)) return 0;
    if (!finite_between(dimension->minimum, 0.0, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(dimension->preferred, 0.0, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(dimension->maximum, 0.0, REAPER_UI_GEOMETRY_MAX) ||
        dimension->minimum > dimension->maximum) return 0;

    result = clamp_double(dimension->preferred, dimension->minimum, dimension->maximum);
    /* Preserve the declared minimum; callers query overflow instead of clipping it. */
    if (available < dimension->minimum) result = dimension->minimum;
    else if (result > available) result = available;
    *resolved = result;
    return 1;
}

int reaper_ui_clamp_range(double minimum, double maximum, double value, double step, double *resolved) {
    double bounded;
    double steps;
    double snapped;
    if (resolved == NULL || !finite_between(minimum, -REAPER_UI_GEOMETRY_MAX, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(maximum, -REAPER_UI_GEOMETRY_MAX, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(value, -REAPER_UI_GEOMETRY_MAX, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(step, 0.000001, REAPER_UI_GEOMETRY_MAX) || minimum > maximum) return 0;

    bounded = clamp_double(value, minimum, maximum);
    steps = (bounded - minimum) / step;
    if (!isfinite(steps)) return 0;
    snapped = minimum + floor(steps + 0.5) * step;
    if (!isfinite(snapped)) return 0;
    *resolved = clamp_double(snapped, minimum, maximum);
    return 1;
}

int reaper_ui_scale_value(double value, double factor, double minimum, double maximum, double *resolved) {
    double scaled;
    if (resolved == NULL || !finite_between(value, -REAPER_UI_GEOMETRY_MAX, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(factor, 0.000001, 64.0) ||
        !finite_between(minimum, -REAPER_UI_GEOMETRY_MAX, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(maximum, -REAPER_UI_GEOMETRY_MAX, REAPER_UI_GEOMETRY_MAX) || minimum > maximum) return 0;
    scaled = value * factor;
    if (!isfinite(scaled)) return 0;
    *resolved = clamp_double(scaled, minimum, maximum);
    return 1;
}

int reaper_ui_resolve_target_size(double requested_width, double requested_height, double minimum_edge, ReaperUiTargetSize *resolved) {
    ReaperUiTargetSize result;
    if (resolved == NULL ||
        !finite_between(requested_width, 0.0, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(requested_height, 0.0, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(minimum_edge, 1.0, 256.0)) return 0;

    result.width = requested_width < minimum_edge ? minimum_edge : requested_width;
    result.height = requested_height < minimum_edge ? minimum_edge : requested_height;
    *resolved = result;
    return 1;
}

int reaper_ui_extent_overflow(double viewport_width, double viewport_height, double content_width, double content_height, ReaperUiOverflow *overflow) {
    if (overflow == NULL || !finite_between(viewport_width, 0.000001, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(viewport_height, 0.000001, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(content_width, 0.0, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(content_height, 0.0, REAPER_UI_GEOMETRY_MAX)) return 0;
    overflow->horizontal = content_width > viewport_width;
    overflow->vertical = content_height > viewport_height;
    return 1;
}

int reaper_ui_aspect_fit(double viewport_width, double viewport_height,
                         double aspect_width, double aspect_height,
                         double minimum_width, double minimum_height,
                         ReaperUiRect *fitted) {
    double scale;
    double width;
    double height;
    ReaperUiRect result;

    if (fitted == NULL ||
        !finite_between(viewport_width, 0.000001, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(viewport_height, 0.000001, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(aspect_width, 0.000001, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(aspect_height, 0.000001, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(minimum_width, 0.0, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(minimum_height, 0.0, REAPER_UI_GEOMETRY_MAX)) return 0;

    scale = fmin(viewport_width / aspect_width, viewport_height / aspect_height);
    if (!isfinite(scale) || scale <= 0.0) return 0;

    width = aspect_width * scale;
    height = aspect_height * scale;
    if (!isfinite(width) || !isfinite(height) ||
        width < minimum_width || height < minimum_height) return 0;

    result.x = (viewport_width - width) * 0.5;
    result.y = (viewport_height - height) * 0.5;
    result.width = width;
    result.height = height;
    *fitted = result;
    return 1;
}

int reaper_ui_rect_contains(const ReaperUiRect *rect, double x, double y, int *contains) {
    double right;
    double bottom;
    if (rect == NULL || contains == NULL ||
        !finite_between(rect->x, -REAPER_UI_GEOMETRY_MAX, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(rect->y, -REAPER_UI_GEOMETRY_MAX, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(rect->width, 0.0, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(rect->height, 0.0, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(x, -REAPER_UI_GEOMETRY_MAX, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(y, -REAPER_UI_GEOMETRY_MAX, REAPER_UI_GEOMETRY_MAX)) return 0;
    right = rect->x + rect->width;
    bottom = rect->y + rect->height;
    if (!isfinite(right) || !isfinite(bottom)) return 0;
    *contains = x >= rect->x && x < right && y >= rect->y && y < bottom;
    return 1;
}


int reaper_ui_place_popup(
    const ReaperUiRect *work_area,
    double anchor_x,
    double anchor_y,
    double requested_width,
    double requested_height,
    double gap,
    int prefer_below,
    int center_horizontally,
    ReaperUiRect *placed
) {
    double width;
    double height;
    double x;
    double y;
    double right;
    double bottom;
    if (work_area == NULL || placed == NULL ||
        !finite_between(work_area->x, -REAPER_UI_GEOMETRY_MAX, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(work_area->y, -REAPER_UI_GEOMETRY_MAX, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(work_area->width, 0.000001, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(work_area->height, 0.000001, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(anchor_x, -REAPER_UI_GEOMETRY_MAX, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(anchor_y, -REAPER_UI_GEOMETRY_MAX, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(requested_width, 0.000001, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(requested_height, 0.000001, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(gap, 0.0, REAPER_UI_GEOMETRY_MAX) ||
        (prefer_below != 0 && prefer_below != 1) ||
        (center_horizontally != 0 && center_horizontally != 1)) return 0;

    right = work_area->x + work_area->width;
    bottom = work_area->y + work_area->height;
    if (!isfinite(right) || !isfinite(bottom)) return 0;

    width = fmin(requested_width, work_area->width);
    height = fmin(requested_height, work_area->height);
    x = center_horizontally ? anchor_x - width / 2.0 : anchor_x + gap;
    y = prefer_below ? anchor_y + gap : anchor_y - gap - height;

    if (prefer_below && y + height > bottom) y = anchor_y - gap - height;
    else if (!prefer_below && y < work_area->y) y = anchor_y + gap;

    if (x + width > right && !center_horizontally) x = anchor_x - gap - width;
    x = clamp_double(x, work_area->x, right - width);
    y = clamp_double(y, work_area->y, bottom - height);

    placed->x = x;
    placed->y = y;
    placed->width = width;
    placed->height = height;
    return 1;
}

int reaper_ui_intervals_overlap(double first_start, double first_end, double second_start, double second_end, int include_touching, int *overlaps) {
    if (overlaps == NULL ||
        !finite_between(first_start, -REAPER_UI_GEOMETRY_MAX, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(first_end, -REAPER_UI_GEOMETRY_MAX, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(second_start, -REAPER_UI_GEOMETRY_MAX, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(second_end, -REAPER_UI_GEOMETRY_MAX, REAPER_UI_GEOMETRY_MAX) ||
        first_start > first_end || second_start > second_end ||
        (include_touching != 0 && include_touching != 1)) return 0;
    if (include_touching) *overlaps = first_start <= second_end && second_start <= first_end;
    else *overlaps = first_start < second_end && second_start < first_end;
    return 1;
}

int reaper_ui_motion_duration(unsigned int requested_ms, int reduce_motion, int eco_visuals, unsigned int *effective_ms) {
    unsigned int result;
    if (effective_ms == NULL || requested_ms > 60000u ||
        (reduce_motion != 0 && reduce_motion != 1) ||
        (eco_visuals != 0 && eco_visuals != 1)) return 0;
    result = requested_ms;
    if (reduce_motion) result = 0u;
    else if (eco_visuals && result > REAPER_UI_MOTION_ECO_CAP_MS) result = REAPER_UI_MOTION_ECO_CAP_MS;
    *effective_ms = result;
    return 1;
}


int reaper_ui_split_plan(double available_width, double requested_panel_width,
                         double minimum_panel_width, double maximum_panel_width,
                         double minimum_content_width, double gap, int collapsed,
                         double *panel_width, double *content_width) {
    double maximum_available_panel;
    double effective_maximum;
    double resolved_panel;
    double resolved_content;

    if (panel_width == NULL || content_width == NULL ||
        !finite_between(available_width, 0.0, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(requested_panel_width, 0.0, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(minimum_panel_width, 0.0, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(maximum_panel_width, 0.0, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(minimum_content_width, 0.0, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(gap, 0.0, 256.0) ||
        minimum_panel_width > maximum_panel_width ||
        (collapsed != 0 && collapsed != 1)) {
        return 0;
    }

    if (collapsed) {
        if (available_width < minimum_content_width) return 0;
        *panel_width = 0.0;
        *content_width = available_width;
        return 1;
    }

    maximum_available_panel = available_width - gap - minimum_content_width;
    if (!isfinite(maximum_available_panel) ||
        maximum_available_panel < minimum_panel_width) {
        return 0;
    }

    effective_maximum = maximum_panel_width;
    if (maximum_available_panel < effective_maximum) {
        effective_maximum = maximum_available_panel;
    }

    resolved_panel = clamp_double(requested_panel_width,
                                  minimum_panel_width,
                                  effective_maximum);
    resolved_content = available_width - gap - resolved_panel;
    if (!isfinite(resolved_content) || resolved_content < minimum_content_width) {
        return 0;
    }

    *panel_width = resolved_panel;
    *content_width = resolved_content;
    return 1;
}

int reaper_ui_breakpoint_for_width(double viewport_width, ReaperUiBreakpoint *breakpoint) {
    if (breakpoint == NULL || !finite_between(viewport_width, 0.0, REAPER_UI_GEOMETRY_MAX)) return 0;
    if (viewport_width <= 820.0) *breakpoint = REAPER_UI_BREAKPOINT_NARROW;
    else if (viewport_width <= 1280.0) *breakpoint = REAPER_UI_BREAKPOINT_MEDIUM;
    else *breakpoint = REAPER_UI_BREAKPOINT_WIDE;
    return 1;
}

int reaper_ui_grid_plan(size_t item_count, double minimum_item_width, double gap, double available_width, int allow_wrap, size_t *columns, size_t *rows, int *horizontal_overflow) {
    size_t column_count = 1u;
    size_t row_count = 0u;
    size_t index;
    if (columns == NULL || rows == NULL || horizontal_overflow == NULL ||
        item_count == 0u || item_count > 128u ||
        !finite_between(minimum_item_width, 1.0, 4096.0) ||
        !finite_between(gap, 0.0, 256.0) ||
        !finite_between(available_width, 1.0, REAPER_UI_GEOMETRY_MAX) ||
        (allow_wrap != 0 && allow_wrap != 1)) return 0;

    if (!allow_wrap) column_count = item_count;
    else {
        for (index = 1u; index <= item_count; ++index) {
            const double required = (double)index * minimum_item_width + (double)(index - 1u) * gap;
            if (required <= available_width) column_count = index;
        }
    }
    for (index = 0u; index < item_count; ++index) {
        if (index % column_count == 0u) ++row_count;
    }
    *columns = column_count;
    *rows = row_count;
    if (allow_wrap) *horizontal_overflow = minimum_item_width > available_width;
    else *horizontal_overflow = (double)item_count * minimum_item_width + (double)(item_count - 1u) * gap > available_width;
    return 1;
}


static ReaperUiRect ui_shell_rect(double x, double y, double width, double height) {
    ReaperUiRect rect;
    rect.x = x;
    rect.y = y;
    rect.width = width;
    rect.height = height;
    return rect;
}

int reaper_ui_shell_layout(double viewport_width, double viewport_height,
                           int request_sidebar, int request_inspector,
                           int request_bottom_drawer, double drawer_preferred_height,
                           ReaperUiShellLayout *layout) {
    ReaperUiShellLayout result = {0};
    ReaperUiBreakpoint breakpoint;
    double rail_width = 0.0;
    double sidebar_width = 0.0;
    double inspector_width = 0.0;
    double content_x;
    double content_width;
    double header_height = 56.0;
    double status_height = 28.0;
    double content_height;
    double drawer_height = 0.0;
    double primary_width;

    if (layout == NULL ||
        !finite_between(viewport_width, 320.0, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(viewport_height, 240.0, REAPER_UI_GEOMETRY_MAX) ||
        !finite_between(drawer_preferred_height, 0.0, REAPER_UI_GEOMETRY_MAX) ||
        (request_sidebar != 0 && request_sidebar != 1) ||
        (request_inspector != 0 && request_inspector != 1) ||
        (request_bottom_drawer != 0 && request_bottom_drawer != 1)) {
        return 0;
    }
    if (!reaper_ui_breakpoint_for_width(viewport_width, &breakpoint)) return 0;

    if (breakpoint == REAPER_UI_BREAKPOINT_WIDE) {
        rail_width = 64.0;
        if (request_sidebar) sidebar_width = 240.0;
        if (request_inspector) inspector_width = 296.0;
    } else if (breakpoint == REAPER_UI_BREAKPOINT_MEDIUM) {
        rail_width = 56.0;
        if (request_sidebar && viewport_width >= 1024.0) sidebar_width = 216.0;
        /* The inspector becomes a sheet at medium widths. */
    }

    content_x = rail_width + sidebar_width;
    content_width = viewport_width - content_x;
    if (content_width < 320.0) {
        sidebar_width = 0.0;
        content_x = rail_width;
        content_width = viewport_width - content_x;
    }
    if (inspector_width > 0.0 && content_width - inspector_width < 320.0) {
        inspector_width = 0.0;
    }
    primary_width = content_width - inspector_width;
    content_height = viewport_height - header_height - status_height;

    if (request_bottom_drawer && viewport_height >= 520.0) {
        const double maximum_drawer = viewport_height * 0.35;
        drawer_height = drawer_preferred_height;
        if (drawer_height < 96.0) drawer_height = 96.0;
        if (drawer_height > maximum_drawer) drawer_height = maximum_drawer;
        if (content_height - drawer_height < 240.0) drawer_height = 0.0;
    }

    result.navigation_rail = ui_shell_rect(0.0, 0.0, rail_width, viewport_height);
    result.workspace_sidebar = ui_shell_rect(rail_width, 0.0, sidebar_width, viewport_height);
    result.command_header = ui_shell_rect(content_x, 0.0, content_width, header_height);
    result.primary = ui_shell_rect(content_x, header_height, primary_width,
                                   content_height - drawer_height);
    result.inspector = ui_shell_rect(content_x + primary_width, header_height,
                                     inspector_width, content_height - drawer_height);
    result.bottom_drawer = ui_shell_rect(content_x, viewport_height - status_height - drawer_height,
                                         content_width, drawer_height);
    result.status_bar = ui_shell_rect(content_x, viewport_height - status_height,
                                      content_width, status_height);
    result.breakpoint = breakpoint;
    result.sidebar_collapsed = sidebar_width == 0.0;
    result.inspector_collapsed = inspector_width == 0.0;
    result.bottom_drawer_collapsed = drawer_height == 0.0;
    *layout = result;
    return 1;
}
