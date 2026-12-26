#include "reaper/ui_compositor.h"

#include <math.h>
#include <stdint.h>
#include <string.h>

#define REAPER_UI_SUBPIXEL_GRID 4u
#define REAPER_UI_BLUR_MAX_RADIUS 16u
#define REAPER_UI_TRANSFORM_EPSILON 1.0e-12

typedef enum {
    SHAPE_RECT = 0,
    SHAPE_ROUNDED_RECT,
    SHAPE_ELLIPSE,
    SHAPE_LINE
} ShapeKind;

static int valid_blend_mode(ReaperUiBlendMode mode) {
    return mode >= REAPER_UI_BLEND_NORMAL && mode <= REAPER_UI_BLEND_EXCLUSION;
}

static int valid_boolean(int value) {
    return value == 0 || value == 1;
}

static int valid_opacity(double opacity) {
    return isfinite(opacity) && opacity >= 0.0 && opacity <= 1.0;
}

static int valid_rect(const ReaperUiRect *rect) {
    return rect != NULL && isfinite(rect->x) && isfinite(rect->y) &&
           isfinite(rect->width) && isfinite(rect->height) &&
           rect->width >= 0.0 && rect->height >= 0.0;
}

static double clamp_unit(double value) {
    if (value < 0.0) return 0.0;
    if (value > 1.0) return 1.0;
    return value;
}

static uint8_t to_byte(double value) {
    double scaled = clamp_unit(value) * 255.0;
    if (scaled <= 0.0) return 0u;
    if (scaled >= 255.0) return 255u;
    return (uint8_t)(scaled + 0.5);
}

static ReaperUiPremultipliedPixel premultiply_color(
    ReaperUiColor color, double opacity, double coverage) {
    double alpha = ((double)color.a / 255.0) * opacity * coverage;
    ReaperUiPremultipliedPixel pixel;
    pixel.a = to_byte(alpha);
    pixel.r = to_byte(((double)color.r / 255.0) * alpha);
    pixel.g = to_byte(((double)color.g / 255.0) * alpha);
    pixel.b = to_byte(((double)color.b / 255.0) * alpha);
    return pixel;
}

static ReaperUiPremultipliedPixel *surface_pixel(
    ReaperUiSurface *surface, uint32_t x, uint32_t y) {
    return (ReaperUiPremultipliedPixel *)(
        (unsigned char *)surface->pixels + (size_t)y * surface->stride_bytes +
        (size_t)x * sizeof(ReaperUiPremultipliedPixel));
}

static const ReaperUiPremultipliedPixel *surface_pixel_const(
    const ReaperUiSurface *surface, uint32_t x, uint32_t y) {
    return (const ReaperUiPremultipliedPixel *)(
        (const unsigned char *)surface->pixels + (size_t)y * surface->stride_bytes +
        (size_t)x * sizeof(ReaperUiPremultipliedPixel));
}

static double blend_channel(double backdrop, double source, ReaperUiBlendMode mode) {
    switch (mode) {
        case REAPER_UI_BLEND_NORMAL: return source;
        case REAPER_UI_BLEND_MULTIPLY: return backdrop * source;
        case REAPER_UI_BLEND_SCREEN: return backdrop + source - backdrop * source;
        case REAPER_UI_BLEND_OVERLAY:
            return backdrop <= 0.5 ? 2.0 * backdrop * source
                                   : 1.0 - 2.0 * (1.0 - backdrop) * (1.0 - source);
        case REAPER_UI_BLEND_DARKEN: return fmin(backdrop, source);
        case REAPER_UI_BLEND_LIGHTEN: return fmax(backdrop, source);
        case REAPER_UI_BLEND_COLOR_DODGE:
            return source >= 1.0 ? 1.0 : fmin(1.0, backdrop / (1.0 - source));
        case REAPER_UI_BLEND_DIFFERENCE: return fabs(backdrop - source);
        case REAPER_UI_BLEND_EXCLUSION:
            return backdrop + source - 2.0 * backdrop * source;
        default: return source;
    }
}

ReaperUiResult reaper_ui_pixel_blend(
    ReaperUiPremultipliedPixel *destination,
    const ReaperUiPremultipliedPixel *source,
    ReaperUiBlendMode mode) {
    double source_alpha;
    double destination_alpha;
    double output_alpha;
    double source_channels[3];
    double destination_channels[3];
    double output_channels[3];
    double source_premultiplied[3];
    double destination_premultiplied[3];
    size_t channel;

    if (destination == NULL || source == NULL || !valid_blend_mode(mode))
        return REAPER_UI_INVALID_ARGUMENT;
    if (source->r > source->a || source->g > source->a || source->b > source->a ||
        destination->r > destination->a || destination->g > destination->a ||
        destination->b > destination->a)
        return REAPER_UI_INVALID_ARGUMENT;

    source_alpha = (double)source->a / 255.0;
    destination_alpha = (double)destination->a / 255.0;
    output_alpha = source_alpha + destination_alpha - source_alpha * destination_alpha;
    source_premultiplied[0] = (double)source->r / 255.0;
    source_premultiplied[1] = (double)source->g / 255.0;
    source_premultiplied[2] = (double)source->b / 255.0;
    destination_premultiplied[0] = (double)destination->r / 255.0;
    destination_premultiplied[1] = (double)destination->g / 255.0;
    destination_premultiplied[2] = (double)destination->b / 255.0;
    for (channel = 0u; channel < 3u; ++channel) {
        source_channels[channel] = source_alpha > 0.0
            ? source_premultiplied[channel] / source_alpha : 0.0;
        destination_channels[channel] = destination_alpha > 0.0
            ? destination_premultiplied[channel] / destination_alpha : 0.0;
        output_channels[channel] =
            (1.0 - source_alpha) * destination_premultiplied[channel] +
            (1.0 - destination_alpha) * source_premultiplied[channel] +
            source_alpha * destination_alpha *
                blend_channel(destination_channels[channel], source_channels[channel], mode);
        output_channels[channel] = fmin(output_alpha, fmax(0.0, output_channels[channel]));
    }

    destination->r = to_byte(output_channels[0]);
    destination->g = to_byte(output_channels[1]);
    destination->b = to_byte(output_channels[2]);
    destination->a = to_byte(output_alpha);
    return REAPER_UI_OK;
}

ReaperUiResult reaper_ui_surface_validate(
    const ReaperUiSurface *surface, size_t *out_required_bytes) {
    size_t row_bytes;
    size_t required_bytes;

    if (surface == NULL || surface->pixels == NULL || surface->width == 0u ||
        surface->height == 0u || surface->width > REAPER_UI_COMPOSITOR_MAX_DIMENSION ||
        surface->height > REAPER_UI_COMPOSITOR_MAX_DIMENSION ||
        (size_t)surface->width > SIZE_MAX / sizeof(ReaperUiPremultipliedPixel))
        return REAPER_UI_INVALID_ARGUMENT;

    row_bytes = (size_t)surface->width * sizeof(ReaperUiPremultipliedPixel);
    if (surface->stride_bytes < row_bytes ||
        surface->stride_bytes > SIZE_MAX / (size_t)surface->height)
        return REAPER_UI_INVALID_ARGUMENT;
    required_bytes = surface->stride_bytes * (size_t)surface->height;
    if (out_required_bytes != NULL) *out_required_bytes = required_bytes;
    return REAPER_UI_OK;
}

ReaperUiResult reaper_ui_surface_clear(ReaperUiSurface *surface, ReaperUiColor color) {
    uint32_t x;
    uint32_t y;
    size_t required_bytes;
    ReaperUiResult result = reaper_ui_surface_validate(surface, &required_bytes);
    (void)required_bytes;
    if (result != REAPER_UI_OK) return result;

    for (y = 0u; y < surface->height; ++y) {
        for (x = 0u; x < surface->width; ++x) {
            *surface_pixel(surface, x, y) = premultiply_color(color, 1.0, 1.0);
        }
    }
    return REAPER_UI_OK;
}

static int intersect_rectangles(
    const ReaperUiRect *first, const ReaperUiRect *second, ReaperUiRect *out) {
    double left;
    double top;
    double right;
    double bottom;
    if (!valid_rect(first) || !valid_rect(second) || out == NULL) return 0;
    left = fmax(first->x, second->x);
    top = fmax(first->y, second->y);
    right = fmin(first->x + first->width, second->x + second->width);
    bottom = fmin(first->y + first->height, second->y + second->height);
    if (right <= left || bottom <= top) return 0;
    out->x = left;
    out->y = top;
    out->width = right - left;
    out->height = bottom - top;
    return 1;
}

static int pixel_range(
    const ReaperUiSurface *surface, const ReaperUiRect *bounds,
    const ReaperUiRect *clip, uint32_t *left, uint32_t *top,
    uint32_t *right, uint32_t *bottom) {
    ReaperUiRect effective;
    ReaperUiRect surface_bounds;
    double right_edge;
    double bottom_edge;

    if (!valid_rect(bounds) || surface == NULL || left == NULL || top == NULL ||
        right == NULL || bottom == NULL) return 0;
    surface_bounds.x = 0.0;
    surface_bounds.y = 0.0;
    surface_bounds.width = (double)surface->width;
    surface_bounds.height = (double)surface->height;
    if (!intersect_rectangles(bounds, &surface_bounds, &effective)) return 0;
    if (clip != NULL) {
        ReaperUiRect clipped;
        if (!intersect_rectangles(&effective, clip, &clipped)) return 0;
        effective = clipped;
    }

    right_edge = effective.x + effective.width;
    bottom_edge = effective.y + effective.height;
    *left = (uint32_t)fmax(0.0, floor(effective.x));
    *top = (uint32_t)fmax(0.0, floor(effective.y));
    *right = (uint32_t)fmin((double)surface->width, ceil(right_edge));
    *bottom = (uint32_t)fmin((double)surface->height, ceil(bottom_edge));
    return *right > *left && *bottom > *top;
}

static int sample_inside(
    ShapeKind shape, const ReaperUiRect *bounds, double radius,
    const ReaperUiRect *line, double line_width, double x, double y) {
    if (shape == SHAPE_RECT) {
        return x >= bounds->x && x < bounds->x + bounds->width &&
               y >= bounds->y && y < bounds->y + bounds->height;
    }
    if (shape == SHAPE_ROUNDED_RECT) {
        double corner_x;
        double corner_y;
        double dx;
        double dy;
        double clamped_radius = fmin(radius, fmin(bounds->width, bounds->height) * 0.5);
        if (x < bounds->x || x >= bounds->x + bounds->width ||
            y < bounds->y || y >= bounds->y + bounds->height) return 0;
        corner_x = x < bounds->x + clamped_radius
            ? bounds->x + clamped_radius
            : (x > bounds->x + bounds->width - clamped_radius
                ? bounds->x + bounds->width - clamped_radius : x);
        corner_y = y < bounds->y + clamped_radius
            ? bounds->y + clamped_radius
            : (y > bounds->y + bounds->height - clamped_radius
                ? bounds->y + bounds->height - clamped_radius : y);
        dx = x - corner_x;
        dy = y - corner_y;
        return dx * dx + dy * dy <= clamped_radius * clamped_radius;
    }
    if (shape == SHAPE_ELLIPSE) {
        double rx = bounds->width * 0.5;
        double ry = bounds->height * 0.5;
        double dx;
        double dy;
        if (rx <= 0.0 || ry <= 0.0) return 0;
        dx = (x - (bounds->x + rx)) / rx;
        dy = (y - (bounds->y + ry)) / ry;
        return dx * dx + dy * dy <= 1.0;
    }
    if (shape == SHAPE_LINE) {
        double vx = line->width;
        double vy = line->height;
        double length_squared = vx * vx + vy * vy;
        double t = 0.0;
        double nearest_x;
        double nearest_y;
        double dx;
        double dy;
        if (length_squared > 0.0) {
            t = ((x - line->x) * vx + (y - line->y) * vy) / length_squared;
            t = clamp_unit(t);
        }
        nearest_x = line->x + t * vx;
        nearest_y = line->y + t * vy;
        dx = x - nearest_x;
        dy = y - nearest_y;
        return dx * dx + dy * dy <= (line_width * 0.5) * (line_width * 0.5);
    }
    return 0;
}

static ReaperUiResult raster_shape(
    ReaperUiSurface *surface, const ReaperUiRect *bounds, const ReaperUiRect *clip,
    ShapeKind shape, double radius, double line_width,
    const ReaperUiRect *line_geometry, ReaperUiColor color,
    double opacity, ReaperUiBlendMode mode) {
    ReaperUiRect line = line_geometry != NULL ? *line_geometry : *bounds;
    uint32_t left;
    uint32_t top;
    uint32_t right;
    uint32_t bottom;
    uint32_t x;
    uint32_t y;
    ReaperUiResult result;
    if (!valid_opacity(opacity) || !valid_blend_mode(mode) ||
        !valid_rect(bounds) || (clip != NULL && !valid_rect(clip)) ||
        (line_geometry != NULL && !valid_rect(line_geometry)) ||
        !isfinite(radius) || radius < 0.0 ||
        !isfinite(line_width) || line_width <= 0.0)
        return REAPER_UI_INVALID_ARGUMENT;
    result = reaper_ui_surface_validate(surface, NULL);
    if (result != REAPER_UI_OK) return result;
    if (!pixel_range(surface, bounds, clip, &left, &top, &right, &bottom))
        return REAPER_UI_OK;

    for (y = top; y < bottom; ++y) {
        for (x = left; x < right; ++x) {
            unsigned int covered = 0u;
            unsigned int sample_y;
            ReaperUiPremultipliedPixel source;
            ReaperUiPremultipliedPixel *destination = surface_pixel(surface, x, y);
            for (sample_y = 0u; sample_y < REAPER_UI_SUBPIXEL_GRID; ++sample_y) {
                unsigned int sample_x;
                for (sample_x = 0u; sample_x < REAPER_UI_SUBPIXEL_GRID; ++sample_x) {
                    double sample_position_x = (double)x +
                        ((double)sample_x + 0.5) / (double)REAPER_UI_SUBPIXEL_GRID;
                    double sample_position_y = (double)y +
                        ((double)sample_y + 0.5) / (double)REAPER_UI_SUBPIXEL_GRID;
                    if (sample_inside(shape, bounds, radius, &line, line_width,
                                      sample_position_x, sample_position_y)) ++covered;
                }
            }
            if (covered == 0u) continue;
            source = premultiply_color(color, opacity,
                (double)covered / (double)(REAPER_UI_SUBPIXEL_GRID * REAPER_UI_SUBPIXEL_GRID));
            result = reaper_ui_pixel_blend(destination, &source, mode);
            if (result != REAPER_UI_OK) return result;
        }
    }
    return REAPER_UI_OK;
}

static ReaperUiResult raster_stroke_shape(
    ReaperUiSurface *surface, const ReaperUiRect *bounds, const ReaperUiRect *clip,
    ShapeKind shape, double radius, double stroke_width,
    ReaperUiColor color, double opacity, ReaperUiBlendMode mode) {
    ReaperUiRect inner;
    uint32_t left;
    uint32_t top;
    uint32_t right;
    uint32_t bottom;
    uint32_t x;
    uint32_t y;
    ReaperUiResult result;

    if ((shape != SHAPE_ROUNDED_RECT && shape != SHAPE_ELLIPSE) ||
        !valid_rect(bounds) || (clip != NULL && !valid_rect(clip)) ||
        !isfinite(radius) || radius < 0.0 ||
        !isfinite(stroke_width) || stroke_width <= 0.0 ||
        !valid_opacity(opacity) || !valid_blend_mode(mode))
        return REAPER_UI_INVALID_ARGUMENT;
    result = reaper_ui_surface_validate(surface, NULL);
    if (result != REAPER_UI_OK) return result;
    if (stroke_width * 2.0 >= bounds->width ||
        stroke_width * 2.0 >= bounds->height)
        return raster_shape(surface, bounds, clip, shape, radius, 1.0, NULL,
                            color, opacity, mode);

    inner.x = bounds->x + stroke_width;
    inner.y = bounds->y + stroke_width;
    inner.width = bounds->width - stroke_width * 2.0;
    inner.height = bounds->height - stroke_width * 2.0;
    if (!pixel_range(surface, bounds, clip, &left, &top, &right, &bottom))
        return REAPER_UI_OK;

    for (y = top; y < bottom; ++y) {
        for (x = left; x < right; ++x) {
            unsigned int covered = 0u;
            unsigned int sample_y;
            ReaperUiPremultipliedPixel source;
            ReaperUiPremultipliedPixel *destination = surface_pixel(surface, x, y);
            for (sample_y = 0u; sample_y < REAPER_UI_SUBPIXEL_GRID; ++sample_y) {
                unsigned int sample_x;
                for (sample_x = 0u; sample_x < REAPER_UI_SUBPIXEL_GRID; ++sample_x) {
                    double sample_position_x = (double)x +
                        ((double)sample_x + 0.5) / (double)REAPER_UI_SUBPIXEL_GRID;
                    double sample_position_y = (double)y +
                        ((double)sample_y + 0.5) / (double)REAPER_UI_SUBPIXEL_GRID;
                    int inside_outer = sample_inside(
                        shape, bounds, radius, bounds, stroke_width,
                        sample_position_x, sample_position_y);
                    int inside_inner = sample_inside(
                        shape, &inner, fmax(0.0, radius - stroke_width), &inner, stroke_width,
                        sample_position_x, sample_position_y);
                    if (inside_outer && !inside_inner) ++covered;
                }
            }
            if (covered == 0u) continue;
            source = premultiply_color(color, opacity,
                (double)covered / (double)(REAPER_UI_SUBPIXEL_GRID * REAPER_UI_SUBPIXEL_GRID));
            result = reaper_ui_pixel_blend(destination, &source, mode);
            if (result != REAPER_UI_OK) return result;
        }
    }
    return REAPER_UI_OK;
}

ReaperUiResult reaper_ui_surface_fill_rect(
    ReaperUiSurface *surface, const ReaperUiRect *bounds, const ReaperUiRect *clip,
    ReaperUiColor color, double opacity, ReaperUiBlendMode mode) {
    return raster_shape(surface, bounds, clip, SHAPE_RECT, 0.0, 1.0, NULL,
                        color, opacity, mode);
}

ReaperUiResult reaper_ui_surface_fill_rounded_rect(
    ReaperUiSurface *surface, const ReaperUiRect *bounds, const ReaperUiRect *clip,
    double radius, ReaperUiColor color, double opacity, ReaperUiBlendMode mode) {
    return raster_shape(surface, bounds, clip, SHAPE_ROUNDED_RECT, radius, 1.0, NULL,
                        color, opacity, mode);
}

ReaperUiResult reaper_ui_surface_fill_ellipse(
    ReaperUiSurface *surface, const ReaperUiRect *bounds, const ReaperUiRect *clip,
    ReaperUiColor color, double opacity, ReaperUiBlendMode mode) {
    return raster_shape(surface, bounds, clip, SHAPE_ELLIPSE, 0.0, 1.0, NULL,
                        color, opacity, mode);
}

ReaperUiResult reaper_ui_surface_draw_line(
    ReaperUiSurface *surface, const ReaperUiRect *line, const ReaperUiRect *clip,
    ReaperUiColor color, double width, double opacity, ReaperUiBlendMode mode) {
    double margin;
    ReaperUiRect bounds;
    if (!valid_rect(line) || !isfinite(width) || width <= 0.0)
        return REAPER_UI_INVALID_ARGUMENT;
    margin = width * 0.5 + 1.0;
    bounds.x = fmin(line->x, line->x + line->width) - margin;
    bounds.y = fmin(line->y, line->y + line->height) - margin;
    bounds.width = fabs(line->width) + margin * 2.0;
    bounds.height = fabs(line->height) + margin * 2.0;
    return raster_shape(surface, &bounds, clip, SHAPE_LINE, 0.0, width, line,
                        color, opacity, mode);
}

static uint8_t gradient_color_channel(ReaperUiColor color, size_t channel) {
    switch (channel) {
        case 0u: return color.r;
        case 1u: return color.g;
        case 2u: return color.b;
        default: return color.a;
    }
}

static double gradient_channel(
    const ReaperUiGradientStop *stops, size_t left, size_t right,
    double position, size_t channel) {
    double interval = stops[right].offset - stops[left].offset;
    double amount = interval > 0.0
        ? (position - stops[left].offset) / interval : 0.0;
    double first = (double)gradient_color_channel(stops[left].color, channel);
    double second = (double)gradient_color_channel(stops[right].color, channel);
    return first + (second - first) * amount;
}

ReaperUiResult reaper_ui_surface_fill_linear_gradient(
    ReaperUiSurface *surface, const ReaperUiRect *bounds, const ReaperUiRect *clip,
    double x0, double y0, double x1, double y1,
    const ReaperUiGradientStop *stops, size_t stop_count,
    double opacity, ReaperUiBlendMode mode) {
    uint32_t left;
    uint32_t top;
    uint32_t right;
    uint32_t bottom;
    uint32_t x;
    uint32_t y;
    double dx;
    double dy;
    double length_squared;
    size_t index;
    ReaperUiResult result;

    if (!valid_rect(bounds) || (clip != NULL && !valid_rect(clip)) ||
        !isfinite(x0) || !isfinite(y0) ||
        !isfinite(x1) || !isfinite(y1) || stops == NULL ||
        stop_count < 2u || stop_count > REAPER_UI_COMPOSITOR_MAX_GRADIENT_STOPS ||
        !valid_opacity(opacity) || !valid_blend_mode(mode))
        return REAPER_UI_INVALID_ARGUMENT;
    for (index = 0u; index < stop_count; ++index) {
        if (!isfinite(stops[index].offset) || stops[index].offset < 0.0 ||
            stops[index].offset > 1.0 ||
            (index > 0u && stops[index].offset <= stops[index - 1u].offset))
            return REAPER_UI_INVALID_ARGUMENT;
    }
    if (stops[0].offset != 0.0 || stops[stop_count - 1u].offset != 1.0)
        return REAPER_UI_INVALID_ARGUMENT;
    result = reaper_ui_surface_validate(surface, NULL);
    if (result != REAPER_UI_OK) return result;
    if (!pixel_range(surface, bounds, clip, &left, &top, &right, &bottom))
        return REAPER_UI_OK;

    dx = x1 - x0;
    dy = y1 - y0;
    length_squared = dx * dx + dy * dy;
    if (length_squared <= REAPER_UI_TRANSFORM_EPSILON)
        return REAPER_UI_INVALID_ARGUMENT;

    for (y = top; y < bottom; ++y) {
        for (x = left; x < right; ++x) {
            double px = (double)x + 0.5;
            double py = (double)y + 0.5;
            double position = clamp_unit(((px - x0) * dx + (py - y0) * dy) / length_squared);
            size_t upper = 1u;
            ReaperUiColor color;
            ReaperUiPremultipliedPixel source;
            while (upper < stop_count - 1u && position > stops[upper].offset) ++upper;
            color.r = to_byte(gradient_channel(stops, upper - 1u, upper, position, 0u));
            color.g = to_byte(gradient_channel(stops, upper - 1u, upper, position, 1u));
            color.b = to_byte(gradient_channel(stops, upper - 1u, upper, position, 2u));
            color.a = to_byte(gradient_channel(stops, upper - 1u, upper, position, 3u));
            source = premultiply_color(color, opacity, 1.0);
            result = reaper_ui_pixel_blend(surface_pixel(surface, x, y), &source, mode);
            if (result != REAPER_UI_OK) return result;
        }
    }
    return REAPER_UI_OK;
}

ReaperUiResult reaper_ui_surface_composite(
    ReaperUiSurface *destination, const ReaperUiSurface *source,
    const ReaperUiRect *clip, double opacity, ReaperUiBlendMode mode) {
    uint32_t left = 0u;
    uint32_t top = 0u;
    uint32_t right;
    uint32_t bottom;
    uint32_t x;
    uint32_t y;
    ReaperUiRect full;
    ReaperUiRect effective;
    ReaperUiResult result;
    if (!valid_opacity(opacity) || !valid_blend_mode(mode) ||
        (clip != NULL && !valid_rect(clip)))
        return REAPER_UI_INVALID_ARGUMENT;
    result = reaper_ui_surface_validate(destination, NULL);
    if (result != REAPER_UI_OK) return result;
    result = reaper_ui_surface_validate(source, NULL);
    if (result != REAPER_UI_OK) return result;
    if (destination->width != source->width || destination->height != source->height)
        return REAPER_UI_INVALID_ARGUMENT;

    full.x = 0.0;
    full.y = 0.0;
    full.width = (double)destination->width;
    full.height = (double)destination->height;
    if (clip != NULL) {
        if (!intersect_rectangles(&full, clip, &effective)) return REAPER_UI_OK;
    } else {
        effective = full;
    }
    left = (uint32_t)fmax(0.0, floor(effective.x));
    top = (uint32_t)fmax(0.0, floor(effective.y));
    right = (uint32_t)fmin((double)destination->width, ceil(effective.x + effective.width));
    bottom = (uint32_t)fmin((double)destination->height, ceil(effective.y + effective.height));

    for (y = top; y < bottom; ++y) {
        for (x = left; x < right; ++x) {
            ReaperUiPremultipliedPixel pixel = *surface_pixel_const(source, x, y);
            pixel.r = to_byte(((double)pixel.r / 255.0) * opacity);
            pixel.g = to_byte(((double)pixel.g / 255.0) * opacity);
            pixel.b = to_byte(((double)pixel.b / 255.0) * opacity);
            pixel.a = to_byte(((double)pixel.a / 255.0) * opacity);
            result = reaper_ui_pixel_blend(surface_pixel(destination, x, y), &pixel, mode);
            if (result != REAPER_UI_OK) return result;
        }
    }
    return REAPER_UI_OK;
}

ReaperUiResult reaper_ui_surface_gaussian_blur(
    ReaperUiSurface *surface, uint8_t *scratch, size_t scratch_bytes,
    uint32_t radius, ReaperUiBlurEdgeMode edge_mode) {
    double weights[REAPER_UI_BLUR_MAX_RADIUS * 2u + 1u];
    double sigma;
    double total_weight = 0.0;
    size_t required_bytes;
    uint32_t x;
    uint32_t y;
    int32_t offset;
    ReaperUiResult result;

    if (radius > REAPER_UI_BLUR_MAX_RADIUS ||
        (edge_mode != REAPER_UI_BLUR_EDGE_CLAMP &&
         edge_mode != REAPER_UI_BLUR_EDGE_TRANSPARENT) || scratch == NULL)
        return REAPER_UI_INVALID_ARGUMENT;
    result = reaper_ui_surface_validate(surface, &required_bytes);
    if (result != REAPER_UI_OK) return result;
    if (scratch_bytes < required_bytes) return REAPER_UI_BUFFER_TOO_SMALL;
    if (scratch == surface->pixels) return REAPER_UI_INVALID_ARGUMENT;
    if (radius == 0u) return REAPER_UI_OK;

    sigma = fmax(0.5, (double)radius / 2.0);
    for (offset = -(int32_t)radius; offset <= (int32_t)radius; ++offset) {
        double weight = exp(-((double)offset * (double)offset) / (2.0 * sigma * sigma));
        weights[(size_t)(offset + (int32_t)radius)] = weight;
        total_weight += weight;
    }
    for (offset = -(int32_t)radius; offset <= (int32_t)radius; ++offset)
        weights[(size_t)(offset + (int32_t)radius)] /= total_weight;

    memcpy(scratch, surface->pixels, required_bytes);
    for (y = 0u; y < surface->height; ++y) {
        for (x = 0u; x < surface->width; ++x) {
            double channels[4] = {0.0, 0.0, 0.0, 0.0};
            size_t channel;
            for (offset = -(int32_t)radius; offset <= (int32_t)radius; ++offset) {
                int64_t sample_x = (int64_t)x + (int64_t)offset;
                const uint8_t *pixel;
                double weight = weights[(size_t)(offset + (int32_t)radius)];
                if (sample_x < 0 || sample_x >= (int64_t)surface->width) {
                    if (edge_mode == REAPER_UI_BLUR_EDGE_TRANSPARENT) continue;
                    sample_x = sample_x < 0 ? 0 : (int64_t)surface->width - 1;
                }
                pixel = (const uint8_t *)surface_pixel_const(surface, (uint32_t)sample_x, y);
                for (channel = 0u; channel < 4u; ++channel)
                    channels[channel] += ((double)pixel[channel] / 255.0) * weight;
            }
            {
                uint8_t *target = scratch + (size_t)y * surface->stride_bytes +
                                  (size_t)x * sizeof(ReaperUiPremultipliedPixel);
                size_t channel;
                for (channel = 0u; channel < 4u; ++channel)
                    target[channel] = to_byte(channels[channel]);
            }
        }
    }

    for (y = 0u; y < surface->height; ++y) {
        for (x = 0u; x < surface->width; ++x) {
            double channels[4] = {0.0, 0.0, 0.0, 0.0};
            size_t channel;
            for (offset = -(int32_t)radius; offset <= (int32_t)radius; ++offset) {
                int64_t sample_y = (int64_t)y + (int64_t)offset;
                const uint8_t *pixel;
                double weight = weights[(size_t)(offset + (int32_t)radius)];
                if (sample_y < 0 || sample_y >= (int64_t)surface->height) {
                    if (edge_mode == REAPER_UI_BLUR_EDGE_TRANSPARENT) continue;
                    sample_y = sample_y < 0 ? 0 : (int64_t)surface->height - 1;
                }
                pixel = scratch + (size_t)sample_y * surface->stride_bytes +
                        (size_t)x * sizeof(ReaperUiPremultipliedPixel);
                for (channel = 0u; channel < 4u; ++channel)
                    channels[channel] += ((double)pixel[channel] / 255.0) * weight;
            }
            {
                ReaperUiPremultipliedPixel *target = surface_pixel(surface, x, y);
                target->r = to_byte(fmin(channels[0], channels[3]));
                target->g = to_byte(fmin(channels[1], channels[3]));
                target->b = to_byte(fmin(channels[2], channels[3]));
                target->a = to_byte(channels[3]);
            }
        }
    }
    return REAPER_UI_OK;
}

ReaperUiResult reaper_ui_snap_coordinate(
    double logical_coordinate, double scale, int hairline,
    double *out_device_coordinate) {
    double device_coordinate;
    if (!isfinite(logical_coordinate) || !isfinite(scale) ||
        scale < 0.75 || scale > 3.0 || !valid_boolean(hairline) ||
        out_device_coordinate == NULL)
        return REAPER_UI_INVALID_ARGUMENT;
    device_coordinate = logical_coordinate * scale;
    *out_device_coordinate = hairline
        ? floor(device_coordinate) + 0.5 : floor(device_coordinate + 0.5);
    return REAPER_UI_OK;
}

ReaperUiResult reaper_ui_damage_init(
    ReaperUiDamageList *damage, uint32_t width, uint32_t height) {
    if (damage == NULL || width == 0u || height == 0u ||
        width > REAPER_UI_COMPOSITOR_MAX_DAMAGE_DIMENSION ||
        height > REAPER_UI_COMPOSITOR_MAX_DAMAGE_DIMENSION)
        return REAPER_UI_INVALID_ARGUMENT;
    memset(damage, 0, sizeof *damage);
    damage->width = width;
    damage->height = height;
    return REAPER_UI_OK;
}

ReaperUiResult reaper_ui_damage_clear(ReaperUiDamageList *damage) {
    if (damage == NULL || damage->width == 0u || damage->height == 0u)
        return REAPER_UI_INVALID_ARGUMENT;
    damage->count = 0u;
    damage->full_damage = 0;
    return REAPER_UI_OK;
}

static int damage_rects_touch(const ReaperUiRect *first, const ReaperUiRect *second) {
    return first->x <= second->x + second->width &&
           second->x <= first->x + first->width &&
           first->y <= second->y + second->height &&
           second->y <= first->y + first->height;
}

ReaperUiResult reaper_ui_damage_add(
    ReaperUiDamageList *damage, const ReaperUiRect *rect) {
    ReaperUiRect bounds;
    ReaperUiRect merged;
    size_t index;
    int changed;
    if (damage == NULL || damage->width == 0u || damage->height == 0u ||
        !valid_rect(rect)) return REAPER_UI_INVALID_ARGUMENT;
    if (damage->full_damage || rect->width == 0.0 || rect->height == 0.0)
        return REAPER_UI_OK;
    bounds.x = 0.0;
    bounds.y = 0.0;
    bounds.width = (double)damage->width;
    bounds.height = (double)damage->height;
    if (!intersect_rectangles(rect, &bounds, &merged)) return REAPER_UI_OK;

    do {
        changed = 0;
        index = 0u;
        while (index < damage->count) {
            if (damage_rects_touch(&merged, &damage->rects[index])) {
                double left = fmin(merged.x, damage->rects[index].x);
                double top = fmin(merged.y, damage->rects[index].y);
                double right = fmax(merged.x + merged.width,
                                    damage->rects[index].x + damage->rects[index].width);
                double bottom = fmax(merged.y + merged.height,
                                     damage->rects[index].y + damage->rects[index].height);
                merged.x = left;
                merged.y = top;
                merged.width = right - left;
                merged.height = bottom - top;
                --damage->count;
                damage->rects[index] = damage->rects[damage->count];
                changed = 1;
            } else {
                ++index;
            }
        }
    } while (changed);

    if (damage->count >= REAPER_UI_COMPOSITOR_MAX_DAMAGE_RECTS) {
        damage->count = 0u;
        damage->full_damage = 1;
        return REAPER_UI_OK;
    }
    damage->rects[damage->count] = merged;
    ++damage->count;
    return REAPER_UI_OK;
}

ReaperUiResult reaper_ui_pass_plan_default(ReaperUiPassPlan *out_plan) {
    if (out_plan == NULL) return REAPER_UI_INVALID_ARGUMENT;
    out_plan->passes[0] = REAPER_UI_RENDER_PASS_BACKGROUND;
    out_plan->passes[1] = REAPER_UI_RENDER_PASS_GEOMETRY;
    out_plan->passes[2] = REAPER_UI_RENDER_PASS_EFFECTS;
    out_plan->passes[3] = REAPER_UI_RENDER_PASS_TEXT;
    out_plan->passes[4] = REAPER_UI_RENDER_PASS_OVERLAYS;
    out_plan->count = 5u;
    return REAPER_UI_OK;
}

ReaperUiResult reaper_ui_pass_plan_validate(const ReaperUiPassPlan *plan) {
    size_t index;
    if (plan == NULL || plan->count != 5u) return REAPER_UI_INVALID_ARGUMENT;
    for (index = 0u; index < 5u; ++index) {
        if (plan->passes[index] != (ReaperUiRenderPass)index)
            return REAPER_UI_INVALID_ARGUMENT;
    }
    return REAPER_UI_OK;
}

ReaperUiResult reaper_ui_transform_identity(ReaperUiTransform2D *out_transform) {
    if (out_transform == NULL) return REAPER_UI_INVALID_ARGUMENT;
    memset(out_transform, 0, sizeof *out_transform);
    out_transform->m[0] = 1.0;
    out_transform->m[4] = 1.0;
    out_transform->m[8] = 1.0;
    return REAPER_UI_OK;
}

ReaperUiResult reaper_ui_transform_point(
    const ReaperUiTransform2D *transform, double x, double y,
    double *out_x, double *out_y) {
    double homogeneous_w;
    double transformed_x;
    double transformed_y;
    size_t index;
    if (transform == NULL || out_x == NULL || out_y == NULL ||
        !isfinite(x) || !isfinite(y)) return REAPER_UI_INVALID_ARGUMENT;
    for (index = 0u; index < 9u; ++index) {
        if (!isfinite(transform->m[index])) return REAPER_UI_INVALID_ARGUMENT;
    }
    homogeneous_w = transform->m[6] * x + transform->m[7] * y + transform->m[8];
    if (!isfinite(homogeneous_w) || fabs(homogeneous_w) <= REAPER_UI_TRANSFORM_EPSILON)
        return REAPER_UI_INVALID_ARGUMENT;
    transformed_x = (transform->m[0] * x + transform->m[1] * y + transform->m[2]) /
                    homogeneous_w;
    transformed_y = (transform->m[3] * x + transform->m[4] * y + transform->m[5]) /
                    homogeneous_w;
    if (!isfinite(transformed_x) || !isfinite(transformed_y))
        return REAPER_UI_INVALID_ARGUMENT;
    *out_x = transformed_x;
    *out_y = transformed_y;
    return REAPER_UI_OK;
}

static ReaperUiRect scale_rect(const ReaperUiRect *source, double scale) {
    ReaperUiRect result;
    result.x = source->x * scale;
    result.y = source->y * scale;
    result.width = source->width * scale;
    result.height = source->height * scale;
    return result;
}

static ReaperUiStyle scale_style(const ReaperUiStyle *source, double scale) {
    ReaperUiStyle result = *source;
    result.stroke_width *= scale;
    result.corner_radius *= scale;
    result.font_size *= scale;
    return result;
}

static int adapter_begin(void *context, double width, double height) {
    ReaperUiCompositorRenderer *adapter = (ReaperUiCompositorRenderer *)context;
    double expected_width = width * adapter->scale;
    double expected_height = height * adapter->scale;
    return fabs(expected_width - (double)adapter->surface->width) <= 0.5 &&
           fabs(expected_height - (double)adapter->surface->height) <= 0.5 ? 0 : 1;
}

static int adapter_draw_rect(void *context, const ReaperUiRect *bounds,
                             const ReaperUiStyle *style) {
    ReaperUiCompositorRenderer *adapter = (ReaperUiCompositorRenderer *)context;
    ReaperUiRect physical = scale_rect(bounds, adapter->scale);
    ReaperUiStyle scaled = scale_style(style, adapter->scale);
    ReaperUiResult result = REAPER_UI_OK;

    if (style->fill.a != 0u) {
        result = reaper_ui_surface_fill_rounded_rect(
            adapter->surface, &physical, &adapter->clip, scaled.corner_radius,
            style->fill, style->opacity, adapter->blend_mode);
    }
    if (result == REAPER_UI_OK && style->stroke.a != 0u &&
        scaled.stroke_width > 0.0) {
        result = raster_stroke_shape(
            adapter->surface, &physical, &adapter->clip, SHAPE_ROUNDED_RECT,
            scaled.corner_radius, scaled.stroke_width,
            style->stroke, style->opacity, adapter->blend_mode);
    }
    return result == REAPER_UI_OK ? 0 : 1;
}

static int adapter_draw_ellipse(void *context, const ReaperUiRect *bounds,
                                const ReaperUiStyle *style) {
    ReaperUiCompositorRenderer *adapter = (ReaperUiCompositorRenderer *)context;
    ReaperUiRect physical = scale_rect(bounds, adapter->scale);
    ReaperUiStyle scaled = scale_style(style, adapter->scale);
    ReaperUiResult result = REAPER_UI_OK;

    if (style->fill.a != 0u) {
        result = reaper_ui_surface_fill_ellipse(
            adapter->surface, &physical, &adapter->clip,
            style->fill, style->opacity, adapter->blend_mode);
    }
    if (result == REAPER_UI_OK && style->stroke.a != 0u &&
        scaled.stroke_width > 0.0) {
        result = raster_stroke_shape(
            adapter->surface, &physical, &adapter->clip, SHAPE_ELLIPSE,
            0.0, scaled.stroke_width, style->stroke, style->opacity,
            adapter->blend_mode);
    }
    return result == REAPER_UI_OK ? 0 : 1;
}

static int adapter_draw_line(void *context, const ReaperUiRect *bounds,
                             const ReaperUiStyle *style) {
    ReaperUiCompositorRenderer *adapter = (ReaperUiCompositorRenderer *)context;
    ReaperUiRect physical = scale_rect(bounds, adapter->scale);
    ReaperUiStyle scaled = scale_style(style, adapter->scale);
    ReaperUiColor color = style->stroke.a != 0u ? style->stroke : style->fill;
    double width = scaled.stroke_width > 0.0 ? scaled.stroke_width : adapter->scale;
    return reaper_ui_surface_draw_line(
        adapter->surface, &physical, &adapter->clip, color, width,
        style->opacity, adapter->blend_mode) == REAPER_UI_OK ? 0 : 1;
}

static int adapter_draw_text(void *context, const ReaperUiRect *bounds,
                             const ReaperUiStyle *style, const char *text) {
    ReaperUiCompositorRenderer *adapter = (ReaperUiCompositorRenderer *)context;
    ReaperUiRect physical = scale_rect(bounds, adapter->scale);
    ReaperUiStyle scaled = scale_style(style, adapter->scale);
    if (adapter->draw_text == NULL || text == NULL) return 1;
    return adapter->draw_text(adapter->host_context, adapter->surface, &physical,
                              &adapter->clip, &scaled, text);
}

static int adapter_draw_image(void *context, const ReaperUiRect *bounds,
                              const ReaperUiStyle *style, const char *asset_key) {
    ReaperUiCompositorRenderer *adapter = (ReaperUiCompositorRenderer *)context;
    ReaperUiRect physical = scale_rect(bounds, adapter->scale);
    ReaperUiStyle scaled = scale_style(style, adapter->scale);
    if (adapter->draw_image == NULL || asset_key == NULL) return 1;
    return adapter->draw_image(adapter->host_context, adapter->surface, &physical,
                               &adapter->clip, &scaled, asset_key);
}

static int adapter_end(void *context) {
    (void)context;
    return 0;
}

ReaperUiResult reaper_ui_compositor_renderer_init(
    ReaperUiCompositorRenderer *adapter,
    ReaperUiSurface *surface,
    double scale,
    const ReaperUiRect *clip,
    ReaperUiBlendMode mode,
    ReaperUiTextPainter draw_text,
    ReaperUiImagePainter draw_image,
    void *host_context) {
    ReaperUiRect full;
    if (adapter == NULL || !isfinite(scale) || scale < 0.75 || scale > 3.0 ||
        !valid_blend_mode(mode)) return REAPER_UI_INVALID_ARGUMENT;
    if (reaper_ui_surface_validate(surface, NULL) != REAPER_UI_OK)
        return REAPER_UI_INVALID_ARGUMENT;

    full.x = 0.0;
    full.y = 0.0;
    full.width = (double)surface->width;
    full.height = (double)surface->height;
    memset(adapter, 0, sizeof *adapter);
    adapter->surface = surface;
    adapter->clip = full;
    if (clip != NULL && !intersect_rectangles(&full, clip, &adapter->clip))
        return REAPER_UI_INVALID_ARGUMENT;
    adapter->has_clip = clip != NULL ? 1 : 0;
    adapter->scale = scale;
    adapter->blend_mode = mode;
    adapter->draw_text = draw_text;
    adapter->draw_image = draw_image;
    adapter->host_context = host_context;

    adapter->renderer.abi_version = REAPER_UI_RUNTIME_ABI_V1;
    adapter->renderer.context = adapter;
    adapter->renderer.begin = adapter_begin;
    adapter->renderer.draw_rect = adapter_draw_rect;
    adapter->renderer.draw_ellipse = adapter_draw_ellipse;
    adapter->renderer.draw_line = adapter_draw_line;
    adapter->renderer.draw_text = adapter_draw_text;
    adapter->renderer.draw_image = adapter_draw_image;
    adapter->renderer.end = adapter_end;
    return REAPER_UI_OK;
}

const ReaperUiRenderer *reaper_ui_compositor_renderer_backend(
    const ReaperUiCompositorRenderer *adapter) {
    return adapter == NULL ? NULL : &adapter->renderer;
}
