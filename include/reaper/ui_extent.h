#ifndef REAPER_UI_EXTENT_H
#define REAPER_UI_EXTENT_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Split a shell panel from its content area without violating minimum widths.
 * Return 1 on success and 0 on invalid or infeasible geometry. Outputs are
 * left untouched on failure. collapsed must be 0 or 1. */
int reaper_ui_split_plan(double available_width, double requested_panel_width,
                         double minimum_panel_width, double maximum_panel_width,
                         double minimum_content_width, double gap, int collapsed,
                         double *panel_width, double *content_width);


#define REAPER_UI_GEOMETRY_MAX 1000000.0
#define REAPER_UI_MOTION_ECO_CAP_MS 80u

typedef struct {
    double minimum;
    double preferred;
    double maximum;
} ReaperUiDimension;

typedef struct {
    double x;
    double y;
    double width;
    double height;
} ReaperUiRect;

typedef struct {
    double width;
    double height;
} ReaperUiTargetSize;

#define REAPER_UI_MINIMUM_TARGET_EDGE 44.0


typedef struct {
    int horizontal;
    int vertical;
} ReaperUiOverflow;

typedef enum {
    REAPER_UI_BREAKPOINT_NARROW = 0,
    REAPER_UI_BREAKPOINT_MEDIUM = 1,
    REAPER_UI_BREAKPOINT_WIDE = 2
} ReaperUiBreakpoint;


/* Responsive shell geometry. Optional panes collapse before the primary surface is clipped. */
typedef struct {
    ReaperUiRect navigation_rail;
    ReaperUiRect workspace_sidebar;
    ReaperUiRect command_header;
    ReaperUiRect primary;
    ReaperUiRect inspector;
    ReaperUiRect bottom_drawer;
    ReaperUiRect status_bar;
    ReaperUiBreakpoint breakpoint;
    int sidebar_collapsed;
    int inspector_collapsed;
    int bottom_drawer_collapsed;
} ReaperUiShellLayout;

/* Return 1 on success and 0 for invalid input. Outputs are written only on success. */
int reaper_ui_resolve_dimension(const ReaperUiDimension *dimension, double available, double *resolved);
int reaper_ui_clamp_range(double minimum, double maximum, double value, double step, double *resolved);
int reaper_ui_scale_value(double value, double factor, double minimum, double maximum, double *resolved);
int reaper_ui_extent_overflow(double viewport_width, double viewport_height, double content_width, double content_height, ReaperUiOverflow *overflow);

/* Center an aspect-constrained surface inside a viewport; preserve output on failure. */
int reaper_ui_aspect_fit(double viewport_width, double viewport_height,
                         double aspect_width, double aspect_height,
                         double minimum_width, double minimum_height,
                         ReaperUiRect *fitted);

/* Rectangles use a half-open right/bottom edge: [x, x + width) x [y, y + height). */
int reaper_ui_rect_contains(const ReaperUiRect *rect, double x, double y, int *contains);

/* Place a popup inside a monitor work area. Coordinates may be negative for
 * monitors left of or above the primary display. prefer_below and
 * center_horizontally must be 0 or 1. Output is written only on success. */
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
);

/* include_touching must be 0 (strict overlap) or 1 (touching intervals overlap). */
int reaper_ui_intervals_overlap(double first_start, double first_end, double second_start, double second_end, int include_touching, int *overlaps);

/* Reduced motion wins over eco visuals; eco visuals cap retained motion at 80 ms. */
int reaper_ui_motion_duration(unsigned int requested_ms, int reduce_motion, int eco_visuals, unsigned int *effective_ms);
/* Resolve a logical hit target large enough to meet a physical-pixel minimum. */
int reaper_ui_accessible_target_extent(double preferred_logical, double display_scale, double minimum_physical_px, double *resolved_logical);
int reaper_ui_breakpoint_for_width(double viewport_width, ReaperUiBreakpoint *breakpoint);

/* Compute a responsive shell layout without clipping the primary surface. */
int reaper_ui_shell_layout(double viewport_width, double viewport_height,
                           int request_sidebar, int request_inspector,
                           int request_bottom_drawer, double drawer_preferred_height,
                           ReaperUiShellLayout *layout);

/* Plan a stable, row-major grid. Without wrapping, columns equals item_count. */
int reaper_ui_grid_plan(size_t item_count, double minimum_item_width, double gap, double available_width, int allow_wrap, size_t *columns, size_t *rows, int *horizontal_overflow);

/* Snap to the nearest grid coordinate. Half-step ties move toward +infinity. */
int reaper_ui_snap_coordinate(double value, double origin, double grid_step, double *snapped);

/* WCAG 2.x contrast ratio for strict #RRGGBB sRGB colors (range 1:1 to 21:1). */
int reaper_ui_contrast_ratio(const char *foreground_hex, const char *background_hex, double *ratio);
int reaper_ui_contrast_meets(const char *foreground_hex, const char *background_hex, double minimum_ratio, int *meets);

/* The caller chooses the applicable minimum target dimensions. */
int reaper_ui_target_size_meets_minimum(double width, double height, double minimum_width, double minimum_height, int *meets);

#ifdef __cplusplus
}
#endif
#endif
