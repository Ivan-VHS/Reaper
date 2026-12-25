#include "reaper/graphics_renderer.h"

#include <math.h>
#include <string.h>

#define RG_SUBPIXEL_GRID 4u
#define RG_SUBPIXEL_COUNT 16u
#define RG_CURVE_FLATNESS 10.0f
#define RG_CURVE_MAX_STEPS 96u
#define RG_EPSILON 0.00001f

typedef struct {
    float x;
    float y;
} RgPoint;

typedef struct {
    float a;
    float b;
    float c;
    float d;
    float tx;
    float ty;
} RgInverse;

static int rg_finite(float value) {
    return isfinite(value) != 0;
}

static int rg_color_valid(ReaperGraphicsColor color) {
    return rg_finite(color.r) && rg_finite(color.g) &&
        rg_finite(color.b) && rg_finite(color.a) &&
        color.r >= 0.0f && color.r <= 1.0f &&
        color.g >= 0.0f && color.g <= 1.0f &&
        color.b >= 0.0f && color.b <= 1.0f &&
        color.a >= 0.0f && color.a <= 1.0f;
}

static float rg_clamp(float value, float minimum, float maximum) {
    if (value < minimum) return minimum;
    if (value > maximum) return maximum;
    return value;
}

static uint8_t rg_to_u8(float value) {
    const float scaled = rg_clamp(value, 0.0f, 1.0f) * 255.0f + 0.5f;
    return (uint8_t)scaled;
}

static int rg_surface_valid(
    const uint8_t *pixels,
    size_t width,
    size_t height,
    size_t stride_bytes,
    size_t byte_count,
    ReaperGraphicsPixelFormat format
) {
    size_t minimum_stride;
    size_t required_bytes;

    if (pixels == NULL || width == 0u || height == 0u ||
        width > (size_t)INT32_MAX || height > (size_t)INT32_MAX ||
        (format != REAPER_GRAPHICS_RGBA8_PREMULTIPLIED &&
         format != REAPER_GRAPHICS_BGRA8_PREMULTIPLIED)) {
        return 0;
    }
    if (width > SIZE_MAX / 4u) return 0;
    minimum_stride = width * 4u;
    if (stride_bytes < minimum_stride || height > SIZE_MAX / stride_bytes) {
        return 0;
    }
    required_bytes = stride_bytes * height;
    return byte_count >= required_bytes;
}

/* Reject aliasing between immutable source buffers and the render target. */
static int rg_buffer_ranges_overlap(
    const void *left,
    size_t left_bytes,
    const void *right,
    size_t right_bytes
) {
    const uintptr_t left_start = (uintptr_t)left;
    const uintptr_t right_start = (uintptr_t)right;

    if (left_bytes == 0u || right_bytes == 0u) return 0;
    if ((uintmax_t)left_bytes > (uintmax_t)(UINTPTR_MAX - left_start) ||
        (uintmax_t)right_bytes > (uintmax_t)(UINTPTR_MAX - right_start)) {
        return -1;
    }
    return left_start < right_start + (uintptr_t)right_bytes &&
        right_start < left_start + (uintptr_t)left_bytes;
}

static int rg_transform_point(
    ReaperGraphicsTransform transform,
    float x,
    float y,
    RgPoint *point
) {
    const float transformed_x = transform.a * x + transform.c * y + transform.tx;
    const float transformed_y = transform.b * x + transform.d * y + transform.ty;

    if (!rg_finite(transformed_x) || !rg_finite(transformed_y)) return 0;
    point->x = transformed_x;
    point->y = transformed_y;
    return 1;
}

static int rg_inverse_transform(
    ReaperGraphicsTransform transform,
    RgInverse *inverse
) {
    const float determinant = transform.a * transform.d -
        transform.b * transform.c;

    if (!rg_finite(determinant) || fabsf(determinant) < 0.0000001f) {
        return 0;
    }

    inverse->a = transform.d / determinant;
    inverse->b = -transform.b / determinant;
    inverse->c = -transform.c / determinant;
    inverse->d = transform.a / determinant;
    inverse->tx = (transform.c * transform.ty -
        transform.d * transform.tx) / determinant;
    inverse->ty = (transform.b * transform.tx -
        transform.a * transform.ty) / determinant;

    return rg_finite(inverse->a) && rg_finite(inverse->b) &&
        rg_finite(inverse->c) && rg_finite(inverse->d) &&
        rg_finite(inverse->tx) && rg_finite(inverse->ty);
}

static RgPoint rg_apply_inverse(RgInverse inverse, float x, float y) {
    RgPoint point;
    point.x = inverse.a * x + inverse.c * y + inverse.tx;
    point.y = inverse.b * x + inverse.d * y + inverse.ty;
    return point;
}

static int rg_transform_valid(ReaperGraphicsTransform transform) {
    RgInverse inverse;
    return rg_finite(transform.a) && rg_finite(transform.b) &&
        rg_finite(transform.c) && rg_finite(transform.d) &&
        rg_finite(transform.tx) && rg_finite(transform.ty) &&
        rg_inverse_transform(transform, &inverse);
}

static ReaperGraphicsTransform rg_identity_transform(void) {
    ReaperGraphicsTransform transform;
    transform.a = 1.0f;
    transform.b = 0.0f;
    transform.c = 0.0f;
    transform.d = 1.0f;
    transform.tx = 0.0f;
    transform.ty = 0.0f;
    return transform;
}

static ReaperGraphicsTransform rg_multiply_transform(
    ReaperGraphicsTransform left,
    ReaperGraphicsTransform right
) {
    ReaperGraphicsTransform result;
    result.a = left.a * right.a + left.c * right.b;
    result.b = left.b * right.a + left.d * right.b;
    result.c = left.a * right.c + left.c * right.d;
    result.d = left.b * right.c + left.d * right.d;
    result.tx = left.a * right.tx + left.c * right.ty + left.tx;
    result.ty = left.b * right.tx + left.d * right.ty + left.ty;
    return result;
}

static int rg_paint_valid(const ReaperGraphicsPaint *paint) {
    size_t index;

    if (paint == NULL) return 0;
    if (paint->kind == REAPER_GRAPHICS_PAINT_SOLID) {
        return rg_color_valid(paint->color);
    }
    if (paint->kind != REAPER_GRAPHICS_PAINT_LINEAR &&
        paint->kind != REAPER_GRAPHICS_PAINT_RADIAL) {
        return 0;
    }
    if (paint->stops == NULL || paint->stop_count < 2u ||
        paint->stop_count > REAPER_GRAPHICS_MAX_GRADIENT_STOPS ||
        (paint->spread != REAPER_GRAPHICS_SPREAD_PAD &&
         paint->spread != REAPER_GRAPHICS_SPREAD_REPEAT &&
         paint->spread != REAPER_GRAPHICS_SPREAD_REFLECT)) {
        return 0;
    }
    if (!rg_finite(paint->x0) || !rg_finite(paint->y0) ||
        !rg_finite(paint->x1) || !rg_finite(paint->y1)) {
        return 0;
    }
    if (paint->kind == REAPER_GRAPHICS_PAINT_LINEAR) {
        const float dx = paint->x1 - paint->x0;
        const float dy = paint->y1 - paint->y0;
        if (dx * dx + dy * dy < RG_EPSILON * RG_EPSILON) return 0;
    } else if (!rg_finite(paint->radius) || paint->radius <= 0.0f) {
        return 0;
    }

    for (index = 0u; index < paint->stop_count; ++index) {
        const ReaperGraphicsGradientStop *stop = &paint->stops[index];
        if (!rg_finite(stop->offset) || stop->offset < 0.0f ||
            stop->offset > 1.0f || !rg_color_valid(stop->color)) {
            return 0;
        }
        if (index > 0u && stop->offset < paint->stops[index - 1u].offset) {
            return 0;
        }
    }
    return 1;
}

static int rg_blend_mode_valid(ReaperGraphicsBlendMode blend_mode) {
    return blend_mode == REAPER_GRAPHICS_BLEND_SOURCE_OVER ||
        blend_mode == REAPER_GRAPHICS_BLEND_MULTIPLY ||
        blend_mode == REAPER_GRAPHICS_BLEND_SCREEN;
}

static size_t rg_pixel_offset(
    const ReaperGraphicsSurface *surface,
    size_t x,
    size_t y
) {
    return y * surface->stride_bytes + x * 4u;
}

static void rg_read_surface_pixel(
    const uint8_t *pixels,
    size_t stride_bytes,
    ReaperGraphicsPixelFormat format,
    size_t x,
    size_t y,
    float *red,
    float *green,
    float *blue,
    float *alpha
) {
    const size_t offset = y * stride_bytes + x * 4u;
    if (format == REAPER_GRAPHICS_RGBA8_PREMULTIPLIED) {
        *red = (float)pixels[offset] / 255.0f;
        *green = (float)pixels[offset + 1u] / 255.0f;
        *blue = (float)pixels[offset + 2u] / 255.0f;
    } else {
        *blue = (float)pixels[offset] / 255.0f;
        *green = (float)pixels[offset + 1u] / 255.0f;
        *red = (float)pixels[offset + 2u] / 255.0f;
    }
    *alpha = (float)pixels[offset + 3u] / 255.0f;
}

static void rg_composite_pixel(
    ReaperGraphicsRenderer *renderer,
    size_t x,
    size_t y,
    float source_red,
    float source_green,
    float source_blue,
    float source_alpha
) {
    const ReaperGraphicsSurface *surface = &renderer->surface;
    const size_t offset = rg_pixel_offset(surface, x, y);
    float destination_red;
    float destination_green;
    float destination_blue;
    float destination_alpha;
    float output_red;
    float output_green;
    float output_blue;
    float output_alpha;

    source_alpha = rg_clamp(source_alpha, 0.0f, 1.0f);
    source_red = rg_clamp(source_red, 0.0f, source_alpha);
    source_green = rg_clamp(source_green, 0.0f, source_alpha);
    source_blue = rg_clamp(source_blue, 0.0f, source_alpha);

    if (surface->format == REAPER_GRAPHICS_RGBA8_PREMULTIPLIED) {
        destination_red = (float)surface->pixels[offset] / 255.0f;
        destination_green = (float)surface->pixels[offset + 1u] / 255.0f;
        destination_blue = (float)surface->pixels[offset + 2u] / 255.0f;
    } else {
        destination_blue = (float)surface->pixels[offset] / 255.0f;
        destination_green = (float)surface->pixels[offset + 1u] / 255.0f;
        destination_red = (float)surface->pixels[offset + 2u] / 255.0f;
    }
    destination_alpha = (float)surface->pixels[offset + 3u] / 255.0f;

    output_alpha = source_alpha +
        destination_alpha * (1.0f - source_alpha);

    if (renderer->state.blend_mode == REAPER_GRAPHICS_BLEND_SOURCE_OVER ||
        source_alpha <= 0.0f || destination_alpha <= 0.0f) {
        output_red = source_red +
            destination_red * (1.0f - source_alpha);
        output_green = source_green +
            destination_green * (1.0f - source_alpha);
        output_blue = source_blue +
            destination_blue * (1.0f - source_alpha);
    } else {
        const float source_straight_red = source_red / source_alpha;
        const float source_straight_green = source_green / source_alpha;
        const float source_straight_blue = source_blue / source_alpha;
        const float destination_straight_red =
            destination_red / destination_alpha;
        const float destination_straight_green =
            destination_green / destination_alpha;
        const float destination_straight_blue =
            destination_blue / destination_alpha;
        float blend_red;
        float blend_green;
        float blend_blue;

        if (renderer->state.blend_mode == REAPER_GRAPHICS_BLEND_MULTIPLY) {
            blend_red = source_straight_red * destination_straight_red;
            blend_green = source_straight_green * destination_straight_green;
            blend_blue = source_straight_blue * destination_straight_blue;
        } else {
            blend_red = source_straight_red + destination_straight_red -
                source_straight_red * destination_straight_red;
            blend_green = source_straight_green + destination_straight_green -
                source_straight_green * destination_straight_green;
            blend_blue = source_straight_blue + destination_straight_blue -
                source_straight_blue * destination_straight_blue;
        }

        output_red = source_red * (1.0f - destination_alpha) +
            destination_red * (1.0f - source_alpha) +
            blend_red * source_alpha * destination_alpha;
        output_green = source_green * (1.0f - destination_alpha) +
            destination_green * (1.0f - source_alpha) +
            blend_green * source_alpha * destination_alpha;
        output_blue = source_blue * (1.0f - destination_alpha) +
            destination_blue * (1.0f - source_alpha) +
            blend_blue * source_alpha * destination_alpha;
    }

    if (surface->format == REAPER_GRAPHICS_RGBA8_PREMULTIPLIED) {
        surface->pixels[offset] = rg_to_u8(output_red);
        surface->pixels[offset + 1u] = rg_to_u8(output_green);
        surface->pixels[offset + 2u] = rg_to_u8(output_blue);
    } else {
        surface->pixels[offset] = rg_to_u8(output_blue);
        surface->pixels[offset + 1u] = rg_to_u8(output_green);
        surface->pixels[offset + 2u] = rg_to_u8(output_red);
    }
    surface->pixels[offset + 3u] = rg_to_u8(output_alpha);
}

static ReaperGraphicsColor rg_gradient_color(
    const ReaperGraphicsPaint *paint,
    float position
) {
    size_t index;
    float t = position;

    if (paint->spread == REAPER_GRAPHICS_SPREAD_REPEAT) {
        t -= floorf(t);
    } else if (paint->spread == REAPER_GRAPHICS_SPREAD_REFLECT) {
        t -= 2.0f * floorf(t / 2.0f);
        if (t > 1.0f) t = 2.0f - t;
    } else {
        t = rg_clamp(t, 0.0f, 1.0f);
    }

    if (t <= paint->stops[0].offset) return paint->stops[0].color;
    for (index = 1u; index < paint->stop_count; ++index) {
        const ReaperGraphicsGradientStop *left = &paint->stops[index - 1u];
        const ReaperGraphicsGradientStop *right = &paint->stops[index];
        if (t <= right->offset) {
            const float span = right->offset - left->offset;
            const float amount = span > 0.0f ?
                (t - left->offset) / span : 1.0f;
            ReaperGraphicsColor result;
            result.r = left->color.r +
                (right->color.r - left->color.r) * amount;
            result.g = left->color.g +
                (right->color.g - left->color.g) * amount;
            result.b = left->color.b +
                (right->color.b - left->color.b) * amount;
            result.a = left->color.a +
                (right->color.a - left->color.a) * amount;
            return result;
        }
    }
    return paint->stops[paint->stop_count - 1u].color;
}

static ReaperGraphicsColor rg_paint_at(
    const ReaperGraphicsPaint *paint,
    RgInverse inverse,
    float device_x,
    float device_y
) {
    if (paint->kind == REAPER_GRAPHICS_PAINT_SOLID) return paint->color;

    {
        const RgPoint point = rg_apply_inverse(inverse, device_x, device_y);
        float position;
        if (paint->kind == REAPER_GRAPHICS_PAINT_LINEAR) {
            const float dx = paint->x1 - paint->x0;
            const float dy = paint->y1 - paint->y0;
            const float denominator = dx * dx + dy * dy;
            position = ((point.x - paint->x0) * dx +
                (point.y - paint->y0) * dy) / denominator;
        } else {
            const float dx = point.x - paint->x0;
            const float dy = point.y - paint->y0;
            position = sqrtf(dx * dx + dy * dy) / paint->radius;
        }
        return rg_gradient_color(paint, position);
    }
}

static int rg_add_edge(
    ReaperGraphicsRenderer *renderer,
    size_t *edge_count,
    float x0,
    float y0,
    float x1,
    float y1
) {
    RgPoint start;
    RgPoint end;
    if (!rg_transform_point(renderer->state.transform, x0, y0, &start) ||
        !rg_transform_point(renderer->state.transform, x1, y1, &end)) {
        return 0;
    }
    if (fabsf(end.x - start.x) < RG_EPSILON &&
        fabsf(end.y - start.y) < RG_EPSILON) {
        return 1;
    }
    if (*edge_count >= renderer->scratch.edge_capacity) return 0;

    renderer->scratch.edges[*edge_count].x0 = start.x;
    renderer->scratch.edges[*edge_count].y0 = start.y;
    renderer->scratch.edges[*edge_count].x1 = end.x;
    renderer->scratch.edges[*edge_count].y1 = end.y;
    ++(*edge_count);
    return 1;
}

static float rg_distance(RgPoint left, RgPoint right) {
    const float dx = right.x - left.x;
    const float dy = right.y - left.y;
    return sqrtf(dx * dx + dy * dy);
}

static size_t rg_curve_steps(float approximate_length, float flatness) {
    float requested = ceilf(approximate_length / flatness);
    if (requested < 4.0f) requested = 4.0f;
    if (requested > (float)RG_CURVE_MAX_STEPS) {
        requested = (float)RG_CURVE_MAX_STEPS;
    }
    return (size_t)requested;
}

static int rg_flatten_path(
    ReaperGraphicsRenderer *renderer,
    const ReaperGraphicsPathCommand *commands,
    size_t command_count,
    int close_open_contours,
    size_t *result_edge_count
) {
    size_t edge_count = 0u;
    size_t command_index;
    RgPoint current = {0.0f, 0.0f};
    RgPoint start = {0.0f, 0.0f};
    int have_current = 0;
    int contour_closed = 0;

    if (commands == NULL || command_count == 0u ||
        command_count > REAPER_GRAPHICS_MAX_PATH_COMMANDS) {
        return 0;
    }

    for (command_index = 0u; command_index < command_count; ++command_index) {
        const ReaperGraphicsPathCommand *command = &commands[command_index];

        if (command->op == REAPER_GRAPHICS_PATH_MOVE_TO) {
            if (!rg_finite(command->x1) || !rg_finite(command->y1)) return 0;
            if (have_current && close_open_contours && !contour_closed) {
                if (!rg_add_edge(renderer, &edge_count,
                    current.x, current.y, start.x, start.y)) return 0;
            }
            current.x = command->x1;
            current.y = command->y1;
            start = current;
            have_current = 1;
            contour_closed = 0;
        } else if (command->op == REAPER_GRAPHICS_PATH_LINE_TO) {
            if (!have_current || !rg_finite(command->x1) ||
                !rg_finite(command->y1)) return 0;
            if (!rg_add_edge(renderer, &edge_count,
                current.x, current.y, command->x1, command->y1)) return 0;
            current.x = command->x1;
            current.y = command->y1;
            contour_closed = 0;
        } else if (command->op == REAPER_GRAPHICS_PATH_QUAD_TO) {
            RgPoint control;
            RgPoint end;
            RgPoint device_start;
            RgPoint device_control;
            RgPoint device_end;
            size_t steps;
            size_t step;

            if (!have_current || !rg_finite(command->x1) ||
                !rg_finite(command->y1) || !rg_finite(command->x2) ||
                !rg_finite(command->y2)) return 0;
            control.x = command->x1;
            control.y = command->y1;
            end.x = command->x2;
            end.y = command->y2;
            if (!rg_transform_point(renderer->state.transform,
                current.x, current.y, &device_start) ||
                !rg_transform_point(renderer->state.transform,
                control.x, control.y, &device_control) ||
                !rg_transform_point(renderer->state.transform,
                end.x, end.y, &device_end)) return 0;
            steps = rg_curve_steps(
                rg_distance(device_start, device_control) +
                rg_distance(device_control, device_end),
                RG_CURVE_FLATNESS);
            {
                RgPoint previous = current;
                for (step = 1u; step <= steps; ++step) {
                    const float t = (float)step / (float)steps;
                    const float one_minus_t = 1.0f - t;
                    const float x = one_minus_t * one_minus_t * current.x +
                        2.0f * one_minus_t * t * control.x + t * t * end.x;
                    const float y = one_minus_t * one_minus_t * current.y +
                        2.0f * one_minus_t * t * control.y + t * t * end.y;
                    if (!rg_add_edge(renderer, &edge_count,
                        previous.x, previous.y, x, y)) return 0;
                    previous.x = x;
                    previous.y = y;
                }
            }
            current = end;
            contour_closed = 0;
        } else if (command->op == REAPER_GRAPHICS_PATH_CUBIC_TO) {
            RgPoint control_one;
            RgPoint control_two;
            RgPoint end;
            RgPoint device_start;
            RgPoint device_control_one;
            RgPoint device_control_two;
            RgPoint device_end;
            RgPoint previous;
            size_t steps;
            size_t step;

            if (!have_current || !rg_finite(command->x1) ||
                !rg_finite(command->y1) || !rg_finite(command->x2) ||
                !rg_finite(command->y2) || !rg_finite(command->x3) ||
                !rg_finite(command->y3)) return 0;
            control_one.x = command->x1;
            control_one.y = command->y1;
            control_two.x = command->x2;
            control_two.y = command->y2;
            end.x = command->x3;
            end.y = command->y3;
            if (!rg_transform_point(renderer->state.transform,
                current.x, current.y, &device_start) ||
                !rg_transform_point(renderer->state.transform,
                control_one.x, control_one.y, &device_control_one) ||
                !rg_transform_point(renderer->state.transform,
                control_two.x, control_two.y, &device_control_two) ||
                !rg_transform_point(renderer->state.transform,
                end.x, end.y, &device_end)) return 0;
            steps = rg_curve_steps(
                rg_distance(device_start, device_control_one) +
                rg_distance(device_control_one, device_control_two) +
                rg_distance(device_control_two, device_end),
                RG_CURVE_FLATNESS);
            previous = current;
            for (step = 1u; step <= steps; ++step) {
                const float t = (float)step / (float)steps;
                const float one_minus_t = 1.0f - t;
                const float one_minus_t_squared = one_minus_t * one_minus_t;
                const float t_squared = t * t;
                const float x = one_minus_t_squared * one_minus_t * current.x +
                    3.0f * one_minus_t_squared * t * control_one.x +
                    3.0f * one_minus_t * t_squared * control_two.x +
                    t_squared * t * end.x;
                const float y = one_minus_t_squared * one_minus_t * current.y +
                    3.0f * one_minus_t_squared * t * control_one.y +
                    3.0f * one_minus_t * t_squared * control_two.y +
                    t_squared * t * end.y;
                if (!rg_add_edge(renderer, &edge_count,
                    previous.x, previous.y, x, y)) return 0;
                previous.x = x;
                previous.y = y;
            }
            current = end;
            contour_closed = 0;
        } else if (command->op == REAPER_GRAPHICS_PATH_CLOSE) {
            if (!have_current) return 0;
            if (!contour_closed && !rg_add_edge(renderer, &edge_count,
                current.x, current.y, start.x, start.y)) return 0;
            current = start;
            contour_closed = 1;
        } else {
            return 0;
        }
    }

    if (have_current && close_open_contours && !contour_closed) {
        if (!rg_add_edge(renderer, &edge_count,
            current.x, current.y, start.x, start.y)) return 0;
    }
    if (edge_count == 0u || edge_count > renderer->scratch.intersection_capacity) {
        return 0;
    }
    *result_edge_count = edge_count;
    return 1;
}

static void rg_intersection_sift_down(
    ReaperGraphicsIntersection *values,
    size_t root,
    size_t heap_size
) {
    while (root < heap_size / 2u) {
        const size_t child = root * 2u + 1u;
        size_t largest = root;
        ReaperGraphicsIntersection temporary;

        if (values[largest].x < values[child].x) largest = child;
        if (child + 1u < heap_size &&
            values[largest].x < values[child + 1u].x) {
            largest = child + 1u;
        }
        if (largest == root) return;

        temporary = values[root];
        values[root] = values[largest];
        values[largest] = temporary;
        root = largest;
    }
}

static void rg_sort_intersections(
    ReaperGraphicsIntersection *values,
    size_t count
) {
    size_t start;
    size_t end;

    if (count < 2u) return;
    start = count / 2u;
    while (start > 0u) {
        --start;
        rg_intersection_sift_down(values, start, count);
    }

    end = count;
    while (end > 1u) {
        ReaperGraphicsIntersection temporary;
        --end;
        temporary = values[0];
        values[0] = values[end];
        values[end] = temporary;
        rg_intersection_sift_down(values, 0u, end);
    }
}

static void rg_fill_span(
    ReaperGraphicsRenderer *renderer,
    float left,
    float right,
    int32_t first_x,
    int32_t last_x
) {
    int32_t pixel_x;
    if (right <= left) return;
    for (pixel_x = first_x; pixel_x < last_x; ++pixel_x) {
        unsigned int sample_x;
        for (sample_x = 0u; sample_x < RG_SUBPIXEL_GRID; ++sample_x) {
            const float position = (float)pixel_x +
                ((float)sample_x + 0.5f) / (float)RG_SUBPIXEL_GRID;
            if (position >= left && position < right) {
                const size_t coverage_index = (size_t)pixel_x;
                if (renderer->scratch.coverage[coverage_index] <
                    (uint8_t)RG_SUBPIXEL_COUNT) {
                    ++renderer->scratch.coverage[coverage_index];
                }
            }
        }
    }
}

static int rg_edge_bounds(
    const ReaperGraphicsRenderer *renderer,
    size_t edge_count,
    float expansion,
    int32_t *left,
    int32_t *top,
    int32_t *right,
    int32_t *bottom
) {
    size_t index;
    float minimum_x = renderer->scratch.edges[0].x0;
    float maximum_x = minimum_x;
    float minimum_y = renderer->scratch.edges[0].y0;
    float maximum_y = minimum_y;

    for (index = 0u; index < edge_count; ++index) {
        const ReaperGraphicsEdge *edge = &renderer->scratch.edges[index];
        const float xs[2] = {edge->x0, edge->x1};
        const float ys[2] = {edge->y0, edge->y1};
        size_t endpoint;
        for (endpoint = 0u; endpoint < 2u; ++endpoint) {
            if (!rg_finite(xs[endpoint]) || !rg_finite(ys[endpoint])) return 0;
            if (xs[endpoint] < minimum_x) minimum_x = xs[endpoint];
            if (xs[endpoint] > maximum_x) maximum_x = xs[endpoint];
            if (ys[endpoint] < minimum_y) minimum_y = ys[endpoint];
            if (ys[endpoint] > maximum_y) maximum_y = ys[endpoint];
        }
    }

    minimum_x -= expansion;
    maximum_x += expansion;
    minimum_y -= expansion;
    maximum_y += expansion;

    if (maximum_x <= (float)renderer->state.clip_left ||
        minimum_x >= (float)renderer->state.clip_right ||
        maximum_y <= (float)renderer->state.clip_top ||
        minimum_y >= (float)renderer->state.clip_bottom) {
        *left = 0;
        *top = 0;
        *right = 0;
        *bottom = 0;
        return 1;
    }

    minimum_x = fmaxf(minimum_x, (float)renderer->state.clip_left);
    maximum_x = fminf(maximum_x, (float)renderer->state.clip_right);
    minimum_y = fmaxf(minimum_y, (float)renderer->state.clip_top);
    maximum_y = fminf(maximum_y, (float)renderer->state.clip_bottom);

    *left = (int32_t)floorf(minimum_x);
    *top = (int32_t)floorf(minimum_y);
    *right = (int32_t)ceilf(maximum_x);
    *bottom = (int32_t)ceilf(maximum_y);
    return 1;
}

static void rg_composite_paint_row(
    ReaperGraphicsRenderer *renderer,
    const ReaperGraphicsPaint *paint,
    RgInverse inverse,
    int32_t y,
    int32_t left,
    int32_t right
) {
    int32_t x;
    for (x = left; x < right; ++x) {
        const uint8_t coverage =
            renderer->scratch.coverage[(size_t)x];
        if (coverage > 0u) {
            const float amount = (float)coverage /
                (float)RG_SUBPIXEL_COUNT;
            const ReaperGraphicsColor color = rg_paint_at(
                paint, inverse, (float)x + 0.5f, (float)y + 0.5f);
            const float alpha = color.a * renderer->state.opacity * amount;
            rg_composite_pixel(renderer, (size_t)x, (size_t)y,
                color.r * alpha, color.g * alpha, color.b * alpha, alpha);
        }
    }
}

static int rg_rasterize_fill(
    ReaperGraphicsRenderer *renderer,
    size_t edge_count,
    ReaperGraphicsFillRule fill_rule,
    const ReaperGraphicsPaint *paint
) {
    RgInverse inverse;
    int32_t left;
    int32_t top;
    int32_t right;
    int32_t bottom;
    int32_t pixel_y;

    if (fill_rule != REAPER_GRAPHICS_FILL_NON_ZERO &&
        fill_rule != REAPER_GRAPHICS_FILL_EVEN_ODD) return 0;
    if (!rg_inverse_transform(renderer->state.transform, &inverse) ||
        !rg_edge_bounds(renderer, edge_count, 0.0f,
            &left, &top, &right, &bottom)) return 0;
    if (right <= left || bottom <= top) return 1;

    for (pixel_y = top; pixel_y < bottom; ++pixel_y) {
        unsigned int sample_y;
        memset(renderer->scratch.coverage, 0, renderer->surface.width);

        for (sample_y = 0u; sample_y < RG_SUBPIXEL_GRID; ++sample_y) {
            const float scan_y = (float)pixel_y +
                ((float)sample_y + 0.5f) / (float)RG_SUBPIXEL_GRID;
            size_t intersection_count = 0u;
            size_t edge_index;
            size_t current_index;
            int winding = 0;
            int parity = 0;
            int inside = 0;
            float span_start = 0.0f;

            for (edge_index = 0u; edge_index < edge_count; ++edge_index) {
                const ReaperGraphicsEdge *edge =
                    &renderer->scratch.edges[edge_index];
                const int crosses = (edge->y0 <= scan_y &&
                    edge->y1 > scan_y) || (edge->y1 <= scan_y &&
                    edge->y0 > scan_y);
                if (crosses) {
                    const float fraction =
                        (scan_y - edge->y0) / (edge->y1 - edge->y0);
                    ReaperGraphicsIntersection *intersection;
                    if (intersection_count >=
                        renderer->scratch.intersection_capacity) return 0;
                    intersection = &renderer->scratch.intersections[
                        intersection_count++];
                    intersection->x = edge->x0 +
                        fraction * (edge->x1 - edge->x0);
                    intersection->winding = edge->y1 > edge->y0 ? 1 : -1;
                }
            }

            if (intersection_count < 2u) continue;
            rg_sort_intersections(renderer->scratch.intersections,
                intersection_count);

            current_index = 0u;
            while (current_index < intersection_count) {
                const float intersection_x =
                    renderer->scratch.intersections[current_index].x;
                size_t group_count = 0u;
                int group_winding = 0;
                const int was_inside = inside;

                while (current_index < intersection_count &&
                    fabsf(renderer->scratch.intersections[current_index].x -
                        intersection_x) <= RG_EPSILON) {
                    group_winding +=
                        renderer->scratch.intersections[current_index].winding;
                    ++group_count;
                    ++current_index;
                }

                if (fill_rule == REAPER_GRAPHICS_FILL_EVEN_ODD) {
                    parity ^= (int)(group_count & 1u);
                    inside = parity != 0;
                } else {
                    winding += group_winding;
                    inside = winding != 0;
                }

                if (!was_inside && inside) {
                    span_start = intersection_x;
                } else if (was_inside && !inside) {
                    rg_fill_span(renderer, span_start, intersection_x,
                        left, right);
                }
            }
        }
        rg_composite_paint_row(renderer, paint, inverse,
            pixel_y, left, right);
    }
    return 1;
}

static int rg_sample_inside_stroke(
    const ReaperGraphicsRenderer *renderer,
    size_t edge_count,
    float x,
    float y,
    float radius_squared
) {
    size_t index;
    for (index = 0u; index < edge_count; ++index) {
        const ReaperGraphicsEdge *edge = &renderer->scratch.edges[index];
        const float dx = edge->x1 - edge->x0;
        const float dy = edge->y1 - edge->y0;
        const float length_squared = dx * dx + dy * dy;
        float amount = 0.0f;
        float nearest_x = edge->x0;
        float nearest_y = edge->y0;

        if (length_squared > RG_EPSILON * RG_EPSILON) {
            amount = ((x - edge->x0) * dx + (y - edge->y0) * dy) /
                length_squared;
            amount = rg_clamp(amount, 0.0f, 1.0f);
            nearest_x += amount * dx;
            nearest_y += amount * dy;
        }
        {
            const float distance_x = x - nearest_x;
            const float distance_y = y - nearest_y;
            if (distance_x * distance_x + distance_y * distance_y <=
                radius_squared) return 1;
        }
    }
    return 0;
}

static int rg_rasterize_stroke(
    ReaperGraphicsRenderer *renderer,
    size_t edge_count,
    float width,
    const ReaperGraphicsPaint *paint
) {
    RgInverse inverse;
    int32_t left;
    int32_t top;
    int32_t right;
    int32_t bottom;
    int32_t pixel_y;
    const float radius = width * 0.5f;
    const float radius_squared = radius * radius;

    if (!rg_inverse_transform(renderer->state.transform, &inverse) ||
        !rg_edge_bounds(renderer, edge_count, radius,
            &left, &top, &right, &bottom)) return 0;
    if (right <= left || bottom <= top) return 1;

    for (pixel_y = top; pixel_y < bottom; ++pixel_y) {
        int32_t pixel_x;
        memset(renderer->scratch.coverage, 0, renderer->surface.width);
        for (pixel_x = left; pixel_x < right; ++pixel_x) {
            unsigned int sample_y;
            unsigned int sample_count = 0u;
            for (sample_y = 0u; sample_y < RG_SUBPIXEL_GRID; ++sample_y) {
                unsigned int sample_x;
                const float device_y = (float)pixel_y +
                    ((float)sample_y + 0.5f) / (float)RG_SUBPIXEL_GRID;
                for (sample_x = 0u; sample_x < RG_SUBPIXEL_GRID; ++sample_x) {
                    const float device_x = (float)pixel_x +
                        ((float)sample_x + 0.5f) / (float)RG_SUBPIXEL_GRID;
                    if (rg_sample_inside_stroke(renderer, edge_count,
                        device_x, device_y, radius_squared)) {
                        ++sample_count;
                    }
                }
            }
            renderer->scratch.coverage[(size_t)pixel_x] =
                (uint8_t)sample_count;
        }
        rg_composite_paint_row(renderer, paint, inverse,
            pixel_y, left, right);
    }
    return 1;
}

static int rg_rect_valid(ReaperGraphicsRect rect) {
    return rg_finite(rect.x) && rg_finite(rect.y) &&
        rg_finite(rect.width) && rg_finite(rect.height) &&
        rect.width > 0.0f && rect.height > 0.0f;
}

static int rg_image_valid(const ReaperGraphicsImage *image) {
    return image != NULL && rg_surface_valid(
        image->pixels, image->width, image->height,
        image->stride_bytes, image->byte_count, image->format);
}

static int rg_transformed_bounds(
    ReaperGraphicsRenderer *renderer,
    ReaperGraphicsRect rect,
    int32_t *left,
    int32_t *top,
    int32_t *right,
    int32_t *bottom
) {
    RgPoint corners[4];
    float minimum_x;
    float maximum_x;
    float minimum_y;
    float maximum_y;
    size_t index;

    if (!rg_transform_point(renderer->state.transform,
        rect.x, rect.y, &corners[0]) ||
        !rg_transform_point(renderer->state.transform,
        rect.x + rect.width, rect.y, &corners[1]) ||
        !rg_transform_point(renderer->state.transform,
        rect.x + rect.width, rect.y + rect.height, &corners[2]) ||
        !rg_transform_point(renderer->state.transform,
        rect.x, rect.y + rect.height, &corners[3])) return 0;

    minimum_x = maximum_x = corners[0].x;
    minimum_y = maximum_y = corners[0].y;
    for (index = 1u; index < 4u; ++index) {
        minimum_x = fminf(minimum_x, corners[index].x);
        maximum_x = fmaxf(maximum_x, corners[index].x);
        minimum_y = fminf(minimum_y, corners[index].y);
        maximum_y = fmaxf(maximum_y, corners[index].y);
    }

    if (maximum_x <= (float)renderer->state.clip_left ||
        minimum_x >= (float)renderer->state.clip_right ||
        maximum_y <= (float)renderer->state.clip_top ||
        minimum_y >= (float)renderer->state.clip_bottom) {
        *left = 0;
        *top = 0;
        *right = 0;
        *bottom = 0;
        return 1;
    }

    minimum_x = fmaxf(minimum_x, (float)renderer->state.clip_left);
    maximum_x = fminf(maximum_x, (float)renderer->state.clip_right);
    minimum_y = fmaxf(minimum_y, (float)renderer->state.clip_top);
    maximum_y = fminf(maximum_y, (float)renderer->state.clip_bottom);
    *left = (int32_t)floorf(minimum_x);
    *top = (int32_t)floorf(minimum_y);
    *right = (int32_t)ceilf(maximum_x);
    *bottom = (int32_t)ceilf(maximum_y);
    return 1;
}

static void rg_sample_image(
    const ReaperGraphicsImage *image,
    float source_x,
    float source_y,
    ReaperGraphicsSampling sampling,
    float *red,
    float *green,
    float *blue,
    float *alpha
) {
    if (sampling == REAPER_GRAPHICS_SAMPLE_NEAREST) {
        const float rounded_x = floorf(source_x + 0.5f);
        const float rounded_y = floorf(source_y + 0.5f);
        const size_t x = (size_t)rg_clamp(rounded_x, 0.0f,
            (float)(image->width - 1u));
        const size_t y = (size_t)rg_clamp(rounded_y, 0.0f,
            (float)(image->height - 1u));
        rg_read_surface_pixel(image->pixels, image->stride_bytes,
            image->format, x, y, red, green, blue, alpha);
    } else {
        const float clamped_x = rg_clamp(source_x, 0.0f,
            (float)(image->width - 1u));
        const float clamped_y = rg_clamp(source_y, 0.0f,
            (float)(image->height - 1u));
        const size_t x0 = (size_t)floorf(clamped_x);
        const size_t y0 = (size_t)floorf(clamped_y);
        const size_t x1 = x0 + (x0 + 1u < image->width ? 1u : 0u);
        const size_t y1 = y0 + (y0 + 1u < image->height ? 1u : 0u);
        const float tx = clamped_x - (float)x0;
        const float ty = clamped_y - (float)y0;
        float r00, g00, b00, a00;
        float r10, g10, b10, a10;
        float r01, g01, b01, a01;
        float r11, g11, b11, a11;
        rg_read_surface_pixel(image->pixels, image->stride_bytes,
            image->format, x0, y0, &r00, &g00, &b00, &a00);
        rg_read_surface_pixel(image->pixels, image->stride_bytes,
            image->format, x1, y0, &r10, &g10, &b10, &a10);
        rg_read_surface_pixel(image->pixels, image->stride_bytes,
            image->format, x0, y1, &r01, &g01, &b01, &a01);
        rg_read_surface_pixel(image->pixels, image->stride_bytes,
            image->format, x1, y1, &r11, &g11, &b11, &a11);
        *red = (r00 + (r10 - r00) * tx) * (1.0f - ty) +
            (r01 + (r11 - r01) * tx) * ty;
        *green = (g00 + (g10 - g00) * tx) * (1.0f - ty) +
            (g01 + (g11 - g01) * tx) * ty;
        *blue = (b00 + (b10 - b00) * tx) * (1.0f - ty) +
            (b01 + (b11 - b01) * tx) * ty;
        *alpha = (a00 + (a10 - a00) * tx) * (1.0f - ty) +
            (a01 + (a11 - a01) * tx) * ty;
    }
}

int reaper_graphics_renderer_init(
    ReaperGraphicsRenderer *renderer,
    ReaperGraphicsSurface surface,
    ReaperGraphicsScratch scratch
) {
    if (renderer == NULL || !rg_surface_valid(surface.pixels,
        surface.width, surface.height, surface.stride_bytes,
        surface.byte_count, surface.format)) return 0;
    if (scratch.edges == NULL || scratch.intersections == NULL ||
        scratch.coverage == NULL || scratch.edge_capacity == 0u ||
        scratch.intersection_capacity == 0u ||
        scratch.coverage_capacity < surface.width) return 0;

    memset(renderer, 0, sizeof(*renderer));
    renderer->surface = surface;
    renderer->scratch = scratch;
    renderer->state.transform = rg_identity_transform();
    renderer->state.clip_left = 0;
    renderer->state.clip_top = 0;
    renderer->state.clip_right = (int32_t)surface.width;
    renderer->state.clip_bottom = (int32_t)surface.height;
    renderer->state.opacity = 1.0f;
    renderer->state.blend_mode = REAPER_GRAPHICS_BLEND_SOURCE_OVER;
    return 1;
}

int reaper_graphics_clear(
    ReaperGraphicsRenderer *renderer,
    ReaperGraphicsColor color
) {
    size_t x;
    size_t y;
    if (renderer == NULL || !rg_color_valid(color)) return 0;

    for (y = 0u; y < renderer->surface.height; ++y) {
        for (x = 0u; x < renderer->surface.width; ++x) {
            const size_t offset = rg_pixel_offset(&renderer->surface, x, y);
            const uint8_t red = rg_to_u8(color.r * color.a);
            const uint8_t green = rg_to_u8(color.g * color.a);
            const uint8_t blue = rg_to_u8(color.b * color.a);
            if (renderer->surface.format == REAPER_GRAPHICS_RGBA8_PREMULTIPLIED) {
                renderer->surface.pixels[offset] = red;
                renderer->surface.pixels[offset + 1u] = green;
                renderer->surface.pixels[offset + 2u] = blue;
            } else {
                renderer->surface.pixels[offset] = blue;
                renderer->surface.pixels[offset + 1u] = green;
                renderer->surface.pixels[offset + 2u] = red;
            }
            renderer->surface.pixels[offset + 3u] = rg_to_u8(color.a);
        }
    }
    return 1;
}

int reaper_graphics_save(ReaperGraphicsRenderer *renderer) {
    if (renderer == NULL ||
        renderer->state_depth >= REAPER_GRAPHICS_MAX_STATE_DEPTH) return 0;
    renderer->state_stack[renderer->state_depth++] = renderer->state;
    return 1;
}

int reaper_graphics_restore(ReaperGraphicsRenderer *renderer) {
    if (renderer == NULL || renderer->state_depth == 0u) return 0;
    renderer->state = renderer->state_stack[--renderer->state_depth];
    return 1;
}

int reaper_graphics_set_transform(
    ReaperGraphicsRenderer *renderer,
    ReaperGraphicsTransform transform
) {
    if (renderer == NULL || !rg_transform_valid(transform)) return 0;
    renderer->state.transform = transform;
    return 1;
}

int reaper_graphics_concat_transform(
    ReaperGraphicsRenderer *renderer,
    ReaperGraphicsTransform transform
) {
    ReaperGraphicsTransform combined;
    if (renderer == NULL || !rg_transform_valid(transform)) return 0;
    combined = rg_multiply_transform(renderer->state.transform, transform);
    if (!rg_transform_valid(combined)) return 0;
    renderer->state.transform = combined;
    return 1;
}

int reaper_graphics_clip_rect(
    ReaperGraphicsRenderer *renderer,
    int32_t left,
    int32_t top,
    int32_t right,
    int32_t bottom
) {
    if (renderer == NULL || right < left || bottom < top) return 0;
    renderer->state.clip_left =
        left > renderer->state.clip_left ? left : renderer->state.clip_left;
    renderer->state.clip_top =
        top > renderer->state.clip_top ? top : renderer->state.clip_top;
    renderer->state.clip_right =
        right < renderer->state.clip_right ? right : renderer->state.clip_right;
    renderer->state.clip_bottom =
        bottom < renderer->state.clip_bottom ? bottom : renderer->state.clip_bottom;
    if (renderer->state.clip_right < renderer->state.clip_left) {
        renderer->state.clip_right = renderer->state.clip_left;
    }
    if (renderer->state.clip_bottom < renderer->state.clip_top) {
        renderer->state.clip_bottom = renderer->state.clip_top;
    }
    return 1;
}

int reaper_graphics_set_opacity(
    ReaperGraphicsRenderer *renderer,
    float opacity
) {
    if (renderer == NULL || !rg_finite(opacity) ||
        opacity < 0.0f || opacity > 1.0f) return 0;
    renderer->state.opacity = opacity;
    return 1;
}

int reaper_graphics_set_blend_mode(
    ReaperGraphicsRenderer *renderer,
    ReaperGraphicsBlendMode blend_mode
) {
    if (renderer == NULL || !rg_blend_mode_valid(blend_mode)) return 0;
    renderer->state.blend_mode = blend_mode;
    return 1;
}

int reaper_graphics_fill_path(
    ReaperGraphicsRenderer *renderer,
    const ReaperGraphicsPathCommand *commands,
    size_t command_count,
    ReaperGraphicsFillRule fill_rule,
    const ReaperGraphicsPaint *paint
) {
    size_t edge_count = 0u;
    if (renderer == NULL || !rg_paint_valid(paint) ||
        (fill_rule != REAPER_GRAPHICS_FILL_NON_ZERO &&
         fill_rule != REAPER_GRAPHICS_FILL_EVEN_ODD)) return 0;
    if (!rg_flatten_path(renderer, commands, command_count, 1,
        &edge_count)) return 0;
    return rg_rasterize_fill(renderer, edge_count, fill_rule, paint);
}

int reaper_graphics_stroke_path(
    ReaperGraphicsRenderer *renderer,
    const ReaperGraphicsPathCommand *commands,
    size_t command_count,
    float width,
    const ReaperGraphicsPaint *paint
) {
    size_t edge_count = 0u;
    if (renderer == NULL || !rg_finite(width) || width <= 0.0f ||
        width > 4096.0f || !rg_paint_valid(paint)) return 0;
    if (!rg_flatten_path(renderer, commands, command_count, 0,
        &edge_count)) return 0;
    return rg_rasterize_stroke(renderer, edge_count, width, paint);
}

int reaper_graphics_fill_rect(
    ReaperGraphicsRenderer *renderer,
    ReaperGraphicsRect rect,
    const ReaperGraphicsPaint *paint
) {
    const ReaperGraphicsPathCommand commands[5] = {
        {REAPER_GRAPHICS_PATH_MOVE_TO, rect.x, rect.y, 0.0f, 0.0f, 0.0f, 0.0f},
        {REAPER_GRAPHICS_PATH_LINE_TO, rect.x + rect.width, rect.y, 0.0f, 0.0f, 0.0f, 0.0f},
        {REAPER_GRAPHICS_PATH_LINE_TO, rect.x + rect.width, rect.y + rect.height, 0.0f, 0.0f, 0.0f, 0.0f},
        {REAPER_GRAPHICS_PATH_LINE_TO, rect.x, rect.y + rect.height, 0.0f, 0.0f, 0.0f, 0.0f},
        {REAPER_GRAPHICS_PATH_CLOSE, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}
    };
    if (renderer == NULL || !rg_rect_valid(rect)) return 0;
    return reaper_graphics_fill_path(renderer, commands, 5u,
        REAPER_GRAPHICS_FILL_NON_ZERO, paint);
}

int reaper_graphics_fill_round_rect(
    ReaperGraphicsRenderer *renderer,
    ReaperGraphicsRect rect,
    float radius,
    const ReaperGraphicsPaint *paint
) {
    const float kappa = 0.55228475f;
    ReaperGraphicsPathCommand commands[10];
    float r;
    if (renderer == NULL || !rg_rect_valid(rect) ||
        !rg_finite(radius) || radius < 0.0f) return 0;
    r = fminf(radius, fminf(rect.width, rect.height) * 0.5f);
    if (r <= RG_EPSILON) return reaper_graphics_fill_rect(renderer, rect, paint);

    commands[0] = (ReaperGraphicsPathCommand){
        REAPER_GRAPHICS_PATH_MOVE_TO, rect.x + r, rect.y, 0, 0, 0, 0
    };
    commands[1] = (ReaperGraphicsPathCommand){
        REAPER_GRAPHICS_PATH_LINE_TO, rect.x + rect.width - r, rect.y, 0, 0, 0, 0
    };
    commands[2] = (ReaperGraphicsPathCommand){
        REAPER_GRAPHICS_PATH_CUBIC_TO,
        rect.x + rect.width - r + kappa * r, rect.y,
        rect.x + rect.width, rect.y + r - kappa * r,
        rect.x + rect.width, rect.y + r
    };
    commands[3] = (ReaperGraphicsPathCommand){
        REAPER_GRAPHICS_PATH_LINE_TO,
        rect.x + rect.width, rect.y + rect.height - r, 0, 0, 0, 0
    };
    commands[4] = (ReaperGraphicsPathCommand){
        REAPER_GRAPHICS_PATH_CUBIC_TO,
        rect.x + rect.width, rect.y + rect.height - r + kappa * r,
        rect.x + rect.width - r + kappa * r, rect.y + rect.height,
        rect.x + rect.width - r, rect.y + rect.height
    };
    commands[5] = (ReaperGraphicsPathCommand){
        REAPER_GRAPHICS_PATH_LINE_TO, rect.x + r, rect.y + rect.height, 0, 0, 0, 0
    };
    commands[6] = (ReaperGraphicsPathCommand){
        REAPER_GRAPHICS_PATH_CUBIC_TO,
        rect.x + r - kappa * r, rect.y + rect.height,
        rect.x, rect.y + rect.height - r + kappa * r,
        rect.x, rect.y + rect.height - r
    };
    commands[7] = (ReaperGraphicsPathCommand){
        REAPER_GRAPHICS_PATH_LINE_TO, rect.x, rect.y + r, 0, 0, 0, 0
    };
    commands[8] = (ReaperGraphicsPathCommand){
        REAPER_GRAPHICS_PATH_CUBIC_TO,
        rect.x, rect.y + r - kappa * r,
        rect.x + r - kappa * r, rect.y,
        rect.x + r, rect.y
    };
    commands[9] = (ReaperGraphicsPathCommand){
        REAPER_GRAPHICS_PATH_CLOSE, 0, 0, 0, 0, 0, 0
    };
    return reaper_graphics_fill_path(renderer, commands, 10u,
        REAPER_GRAPHICS_FILL_NON_ZERO, paint);
}

int reaper_graphics_fill_ellipse(
    ReaperGraphicsRenderer *renderer,
    ReaperGraphicsRect rect,
    const ReaperGraphicsPaint *paint
) {
    const float kappa = 0.55228475f;
    const float center_x = rect.x + rect.width * 0.5f;
    const float center_y = rect.y + rect.height * 0.5f;
    const float radius_x = rect.width * 0.5f;
    const float radius_y = rect.height * 0.5f;
    ReaperGraphicsPathCommand commands[6];

    if (renderer == NULL || !rg_rect_valid(rect)) return 0;
    commands[0] = (ReaperGraphicsPathCommand){
        REAPER_GRAPHICS_PATH_MOVE_TO, center_x, rect.y, 0, 0, 0, 0
    };
    commands[1] = (ReaperGraphicsPathCommand){
        REAPER_GRAPHICS_PATH_CUBIC_TO,
        center_x + kappa * radius_x, rect.y,
        rect.x + rect.width, center_y - kappa * radius_y,
        rect.x + rect.width, center_y
    };
    commands[2] = (ReaperGraphicsPathCommand){
        REAPER_GRAPHICS_PATH_CUBIC_TO,
        rect.x + rect.width, center_y + kappa * radius_y,
        center_x + kappa * radius_x, rect.y + rect.height,
        center_x, rect.y + rect.height
    };
    commands[3] = (ReaperGraphicsPathCommand){
        REAPER_GRAPHICS_PATH_CUBIC_TO,
        center_x - kappa * radius_x, rect.y + rect.height,
        rect.x, center_y + kappa * radius_y,
        rect.x, center_y
    };
    commands[4] = (ReaperGraphicsPathCommand){
        REAPER_GRAPHICS_PATH_CUBIC_TO,
        rect.x, center_y - kappa * radius_y,
        center_x - kappa * radius_x, rect.y,
        center_x, rect.y
    };
    commands[5] = (ReaperGraphicsPathCommand){
        REAPER_GRAPHICS_PATH_CLOSE, 0, 0, 0, 0, 0, 0
    };
    return reaper_graphics_fill_path(renderer, commands, 6u,
        REAPER_GRAPHICS_FILL_NON_ZERO, paint);
}

int reaper_graphics_draw_line(
    ReaperGraphicsRenderer *renderer,
    float x0,
    float y0,
    float x1,
    float y1,
    float width,
    const ReaperGraphicsPaint *paint
) {
    const ReaperGraphicsPathCommand commands[2] = {
        {REAPER_GRAPHICS_PATH_MOVE_TO, x0, y0, 0.0f, 0.0f, 0.0f, 0.0f},
        {REAPER_GRAPHICS_PATH_LINE_TO, x1, y1, 0.0f, 0.0f, 0.0f, 0.0f}
    };
    return reaper_graphics_stroke_path(renderer, commands, 2u,
        width, paint);
}

int reaper_graphics_draw_image(
    ReaperGraphicsRenderer *renderer,
    const ReaperGraphicsImage *image,
    ReaperGraphicsRect destination,
    ReaperGraphicsSampling sampling
) {
    RgInverse inverse;
    int32_t left;
    int32_t top;
    int32_t right;
    int32_t bottom;
    int32_t y;

    if (renderer == NULL || !rg_image_valid(image) ||
        !rg_rect_valid(destination) ||
        (sampling != REAPER_GRAPHICS_SAMPLE_NEAREST &&
         sampling != REAPER_GRAPHICS_SAMPLE_BILINEAR) ||
        !rg_inverse_transform(renderer->state.transform, &inverse) ||
        !rg_transformed_bounds(renderer, destination,
            &left, &top, &right, &bottom)) return 0;
    if (rg_buffer_ranges_overlap(image->pixels, image->byte_count,
        renderer->surface.pixels, renderer->surface.byte_count) != 0) return 0;

    for (y = top; y < bottom; ++y) {
        int32_t x;
        for (x = left; x < right; ++x) {
            const RgPoint local = rg_apply_inverse(inverse,
                (float)x + 0.5f, (float)y + 0.5f);
            const float u = (local.x - destination.x) / destination.width;
            const float v = (local.y - destination.y) / destination.height;
            if (u >= 0.0f && u < 1.0f && v >= 0.0f && v < 1.0f) {
                float red;
                float green;
                float blue;
                float alpha;
                const float source_x = u * (float)image->width - 0.5f;
                const float source_y = v * (float)image->height - 0.5f;
                rg_sample_image(image, source_x, source_y, sampling,
                    &red, &green, &blue, &alpha);
                alpha *= renderer->state.opacity;
                rg_composite_pixel(renderer, (size_t)x, (size_t)y,
                    red * renderer->state.opacity,
                    green * renderer->state.opacity,
                    blue * renderer->state.opacity, alpha);
            }
        }
    }
    return 1;
}

int reaper_graphics_draw_glyph_masks(
    ReaperGraphicsRenderer *renderer,
    const ReaperGraphicsGlyphMask *glyphs,
    size_t glyph_count,
    ReaperGraphicsColor color
) {
    RgInverse inverse;
    size_t glyph_index;

    if (renderer == NULL || glyphs == NULL || glyph_count == 0u ||
        !rg_color_valid(color) ||
        !rg_inverse_transform(renderer->state.transform, &inverse)) return 0;

    for (glyph_index = 0u; glyph_index < glyph_count; ++glyph_index) {
        const ReaperGraphicsGlyphMask *glyph = &glyphs[glyph_index];
        size_t minimum_stride;
        size_t required_bytes;
        if (glyph->alpha == NULL || glyph->width == 0u ||
            glyph->height == 0u || !rg_finite(glyph->x) ||
            !rg_finite(glyph->y)) return 0;
        minimum_stride = glyph->width;
        if (glyph->stride_bytes < minimum_stride ||
            glyph->height > SIZE_MAX / glyph->stride_bytes) return 0;
        required_bytes = glyph->stride_bytes * glyph->height;
        if (glyph->byte_count < required_bytes) return 0;
        if (rg_buffer_ranges_overlap(glyph->alpha, required_bytes,
            renderer->surface.pixels, renderer->surface.byte_count) != 0) {
            return 0;
        }
    }

    for (glyph_index = 0u; glyph_index < glyph_count; ++glyph_index) {
        const ReaperGraphicsGlyphMask *glyph = &glyphs[glyph_index];
        const ReaperGraphicsRect bounds = {
            glyph->x, glyph->y, (float)glyph->width, (float)glyph->height
        };
        int32_t left;
        int32_t top;
        int32_t right;
        int32_t bottom;
        int32_t y;

        if (!rg_transformed_bounds(renderer, bounds,
            &left, &top, &right, &bottom)) return 0;
        for (y = top; y < bottom; ++y) {
            int32_t x;
            for (x = left; x < right; ++x) {
                const RgPoint local = rg_apply_inverse(inverse,
                    (float)x + 0.5f, (float)y + 0.5f);
                const float glyph_x = local.x - glyph->x;
                const float glyph_y = local.y - glyph->y;
                if (glyph_x >= 0.0f && glyph_y >= 0.0f &&
                    glyph_x < (float)glyph->width &&
                    glyph_y < (float)glyph->height) {
                    const size_t source_x = (size_t)floorf(glyph_x);
                    const size_t source_y = (size_t)floorf(glyph_y);
                    const float mask =
                        (float)glyph->alpha[source_y * glyph->stride_bytes +
                            source_x] / 255.0f;
                    const float alpha = color.a * mask *
                        renderer->state.opacity;
                    rg_composite_pixel(renderer, (size_t)x, (size_t)y,
                        color.r * alpha, color.g * alpha,
                        color.b * alpha, alpha);
                }
            }
        }
    }
    return 1;
}
