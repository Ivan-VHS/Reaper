#include "reaper/ui_compositor.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    char *buffer;
    size_t capacity;
    size_t length;
    ReaperUiCompResult error;
} SvgWriter;

static int finite_range(double value, double minimum, double maximum) {
    return isfinite(value) && value >= minimum && value <= maximum;
}

static int valid_rect(const ReaperUiCompRect *rect, int allow_zero) {
    if (rect == NULL) return 0;
    if (!finite_range(rect->x, -REAPER_UI_COMPOSITOR_MAX_EXTENT, REAPER_UI_COMPOSITOR_MAX_EXTENT) ||
        !finite_range(rect->y, -REAPER_UI_COMPOSITOR_MAX_EXTENT, REAPER_UI_COMPOSITOR_MAX_EXTENT) ||
        !finite_range(rect->width, 0.0, REAPER_UI_COMPOSITOR_MAX_EXTENT) ||
        !finite_range(rect->height, 0.0, REAPER_UI_COMPOSITOR_MAX_EXTENT)) return 0;
    return allow_zero || (rect->width > 0.0 && rect->height > 0.0);
}

static int safe_asset_key(const char *key) {
    const unsigned char *cursor;
    size_t length = 0u;
    size_t index;
    if (key == NULL) return 0;
    cursor = (const unsigned char *)key;
    while (length < REAPER_UI_COMPOSITOR_MAX_ASSET_KEY && cursor[length] != 0u) ++length;
    if (length == 0u || length >= REAPER_UI_COMPOSITOR_MAX_ASSET_KEY) return 0;
    if (!(strncmp(key, "assets/", 7u) == 0 || strncmp(key, "./", 2u) == 0)) return 0;
    for (index = 0u; index < length; ++index) {
        unsigned char ch = cursor[index];
        if (!((ch >= (unsigned char)'a' && ch <= (unsigned char)'z') ||
              (ch >= (unsigned char)'A' && ch <= (unsigned char)'Z') ||
              (ch >= (unsigned char)'0' && ch <= (unsigned char)'9') ||
              ch == (unsigned char)'_' || ch == (unsigned char)'-' ||
              ch == (unsigned char)'.' || ch == (unsigned char)'/')) return 0;
        if (index + 1u < length &&
            ((ch == (unsigned char)'.' && cursor[index + 1u] == (unsigned char)'.') ||
             (ch == (unsigned char)'/' && cursor[index + 1u] == (unsigned char)'/'))) return 0;
    }
    return 1;
}

static int valid_paint(const ReaperUiCompPaint *paint) {
    size_t index;
    double previous = -1.0;
    if (paint == NULL || paint->kind < REAPER_UI_COMP_PAINT_NONE ||
        paint->kind > REAPER_UI_COMP_PAINT_RADIAL) return 0;
    if (paint->kind == REAPER_UI_COMP_PAINT_LINEAR) {
        if (!finite_range(paint->x1, -REAPER_UI_COMPOSITOR_MAX_EXTENT, REAPER_UI_COMPOSITOR_MAX_EXTENT) ||
            !finite_range(paint->y1, -REAPER_UI_COMPOSITOR_MAX_EXTENT, REAPER_UI_COMPOSITOR_MAX_EXTENT) ||
            !finite_range(paint->x2, -REAPER_UI_COMPOSITOR_MAX_EXTENT, REAPER_UI_COMPOSITOR_MAX_EXTENT) ||
            !finite_range(paint->y2, -REAPER_UI_COMPOSITOR_MAX_EXTENT, REAPER_UI_COMPOSITOR_MAX_EXTENT) ||
            (paint->x1 == paint->x2 && paint->y1 == paint->y2)) return 0;
    }
    if (paint->kind == REAPER_UI_COMP_PAINT_RADIAL) {
        if (!finite_range(paint->x1, -REAPER_UI_COMPOSITOR_MAX_EXTENT, REAPER_UI_COMPOSITOR_MAX_EXTENT) ||
            !finite_range(paint->y1, -REAPER_UI_COMPOSITOR_MAX_EXTENT, REAPER_UI_COMPOSITOR_MAX_EXTENT) ||
            !finite_range(paint->x2, -REAPER_UI_COMPOSITOR_MAX_EXTENT, REAPER_UI_COMPOSITOR_MAX_EXTENT) ||
            !finite_range(paint->y2, -REAPER_UI_COMPOSITOR_MAX_EXTENT, REAPER_UI_COMPOSITOR_MAX_EXTENT) ||
            !finite_range(paint->radius, 0.001, REAPER_UI_COMPOSITOR_MAX_EXTENT)) return 0;
    }
    if (paint->kind == REAPER_UI_COMP_PAINT_LINEAR || paint->kind == REAPER_UI_COMP_PAINT_RADIAL) {
        if (paint->stops == NULL || paint->stop_count < 2u ||
            paint->stop_count > REAPER_UI_COMPOSITOR_MAX_GRADIENT_STOPS) return 0;
        for (index = 0u; index < paint->stop_count; ++index) {
            double offset = paint->stops[index].offset;
            if (!finite_range(offset, 0.0, 1.0) || offset < previous) return 0;
            previous = offset;
        }
    }
    return 1;
}

static int valid_path(const ReaperUiCompCommand *command) {
    size_t index;
    if (command->path == NULL || command->path_count < 2u ||
        command->path_count > REAPER_UI_COMPOSITOR_MAX_PATH_SEGMENTS ||
        command->path[0].kind != REAPER_UI_COMP_PATH_MOVE) return 0;
    for (index = 0u; index < command->path_count; ++index) {
        const ReaperUiCompPathSegment *segment = &command->path[index];
        if (segment->kind < REAPER_UI_COMP_PATH_MOVE || segment->kind > REAPER_UI_COMP_PATH_CLOSE) return 0;
        if (segment->kind == REAPER_UI_COMP_PATH_MOVE || segment->kind == REAPER_UI_COMP_PATH_LINE) {
            if (!finite_range(segment->x1, -REAPER_UI_COMPOSITOR_MAX_EXTENT, REAPER_UI_COMPOSITOR_MAX_EXTENT) ||
                !finite_range(segment->y1, -REAPER_UI_COMPOSITOR_MAX_EXTENT, REAPER_UI_COMPOSITOR_MAX_EXTENT)) return 0;
        } else if (segment->kind == REAPER_UI_COMP_PATH_QUAD) {
            if (!finite_range(segment->x1, -REAPER_UI_COMPOSITOR_MAX_EXTENT, REAPER_UI_COMPOSITOR_MAX_EXTENT) ||
                !finite_range(segment->y1, -REAPER_UI_COMPOSITOR_MAX_EXTENT, REAPER_UI_COMPOSITOR_MAX_EXTENT) ||
                !finite_range(segment->x2, -REAPER_UI_COMPOSITOR_MAX_EXTENT, REAPER_UI_COMPOSITOR_MAX_EXTENT) ||
                !finite_range(segment->y2, -REAPER_UI_COMPOSITOR_MAX_EXTENT, REAPER_UI_COMPOSITOR_MAX_EXTENT)) return 0;
        } else if (segment->kind == REAPER_UI_COMP_PATH_CUBIC) {
            if (!finite_range(segment->x1, -REAPER_UI_COMPOSITOR_MAX_EXTENT, REAPER_UI_COMPOSITOR_MAX_EXTENT) ||
                !finite_range(segment->y1, -REAPER_UI_COMPOSITOR_MAX_EXTENT, REAPER_UI_COMPOSITOR_MAX_EXTENT) ||
                !finite_range(segment->x2, -REAPER_UI_COMPOSITOR_MAX_EXTENT, REAPER_UI_COMPOSITOR_MAX_EXTENT) ||
                !finite_range(segment->y2, -REAPER_UI_COMPOSITOR_MAX_EXTENT, REAPER_UI_COMPOSITOR_MAX_EXTENT) ||
                !finite_range(segment->x3, -REAPER_UI_COMPOSITOR_MAX_EXTENT, REAPER_UI_COMPOSITOR_MAX_EXTENT) ||
                !finite_range(segment->y3, -REAPER_UI_COMPOSITOR_MAX_EXTENT, REAPER_UI_COMPOSITOR_MAX_EXTENT)) return 0;
        }
    }
    return 1;
}

static int valid_command(const ReaperUiCompCommand *command) {
    if (command == NULL || command->kind < REAPER_UI_COMP_RECT || command->kind > REAPER_UI_COMP_IMAGE ||
        !finite_range(command->opacity, 0.0, 1.0) ||
        !finite_range(command->corner_radius, 0.0, REAPER_UI_COMPOSITOR_MAX_EXTENT) ||
        !valid_paint(&command->fill) ||
        !finite_range(command->stroke.width, 0.0, 256.0) ||
        command->blend < REAPER_UI_COMP_BLEND_NORMAL || command->blend > REAPER_UI_COMP_BLEND_LIGHTEN ||
        command->fill_rule < REAPER_UI_COMP_FILL_NONZERO || command->fill_rule > REAPER_UI_COMP_FILL_EVENODD ||
        command->image_fit < REAPER_UI_COMP_IMAGE_CONTAIN || command->image_fit > REAPER_UI_COMP_IMAGE_STRETCH ||
        (command->has_transform != 0 && command->has_transform != 1) ||
        (command->has_clip != 0 && command->has_clip != 1) ||
        (command->shadow.enabled != 0 && command->shadow.enabled != 1)) return 0;
    if (command->kind == REAPER_UI_COMP_PATH) {
        /* Path geometry is carried by the segment array. */
    } else if (command->kind == REAPER_UI_COMP_LINE) {
        if (!valid_rect(&command->bounds, 1) ||
            (command->bounds.width == 0.0 && command->bounds.height == 0.0)) return 0;
    } else if (!valid_rect(&command->bounds, 0)) {
        return 0;
    }
    if (command->kind == REAPER_UI_COMP_ROUNDED_RECT &&
        command->corner_radius > fmin(command->bounds.width, command->bounds.height) / 2.0) return 0;
    if (command->kind == REAPER_UI_COMP_PATH && !valid_path(command)) return 0;
    if (command->kind == REAPER_UI_COMP_IMAGE && !safe_asset_key(command->asset_key)) return 0;
    if (command->has_clip && !valid_rect(&command->clip, 0)) return 0;
    if (command->has_transform &&
        (!finite_range(command->transform.a, -100000.0, 100000.0) ||
         !finite_range(command->transform.b, -100000.0, 100000.0) ||
         !finite_range(command->transform.c, -100000.0, 100000.0) ||
         !finite_range(command->transform.d, -100000.0, 100000.0) ||
         !finite_range(command->transform.e, -REAPER_UI_COMPOSITOR_MAX_EXTENT, REAPER_UI_COMPOSITOR_MAX_EXTENT) ||
         !finite_range(command->transform.f, -REAPER_UI_COMPOSITOR_MAX_EXTENT, REAPER_UI_COMPOSITOR_MAX_EXTENT))) return 0;
    if (command->shadow.enabled &&
        (!finite_range(command->shadow.offset_x, -4096.0, 4096.0) ||
         !finite_range(command->shadow.offset_y, -4096.0, 4096.0) ||
         !finite_range(command->shadow.blur, 0.0, 256.0) ||
         !finite_range(command->shadow.spread, 0.0, 128.0))) return 0;
    return 1;
}

ReaperUiCompResult reaper_ui_compositor_validate(const ReaperUiCompositorDesc *description) {
    size_t index;
    if (description == NULL || description->abi_version != REAPER_UI_COMPOSITOR_ABI_V1 ||
        !finite_range(description->width, 1.0, 16384.0) ||
        !finite_range(description->height, 1.0, 16384.0) ||
        description->command_count > REAPER_UI_COMPOSITOR_MAX_COMMANDS ||
        (description->command_count > 0u && description->commands == NULL)) return REAPER_UI_COMP_INVALID_ARGUMENT;
    for (index = 0u; index < description->command_count; ++index) {
        const ReaperUiCompCommand *command = &description->commands[index];
        if (command->kind == REAPER_UI_COMP_IMAGE && !safe_asset_key(command->asset_key))
            return REAPER_UI_COMP_UNSAFE_ASSET;
        if (!valid_command(command)) return REAPER_UI_COMP_INVALID_COMMAND;
    }
    return REAPER_UI_COMP_OK;
}

static int append(SvgWriter *writer, const char *format, ...) {
    va_list args;
    int count;
    size_t remaining;
    if (writer->error != REAPER_UI_COMP_OK) return 0;
    if (writer->length >= writer->capacity) {
        writer->error = REAPER_UI_COMP_BUFFER_TOO_SMALL;
        return 0;
    }
    remaining = writer->capacity - writer->length;
    va_start(args, format);
    count = vsnprintf(writer->buffer + writer->length, remaining, format, args);
    va_end(args);
    if (count < 0 || (size_t)count >= remaining) {
        writer->error = REAPER_UI_COMP_BUFFER_TOO_SMALL;
        return 0;
    }
    writer->length += (size_t)count;
    return 1;
}

static int color_attrs(SvgWriter *writer, const char *name, ReaperUiCompColor color) {
    if (color.a == 0u) return append(writer, "%s=\"none\"", name);
    return append(writer, "%s=\"#%02x%02x%02x\" %s-opacity=\"%.4f\"", name,
                  (unsigned int)color.r, (unsigned int)color.g, (unsigned int)color.b,
                  name, (double)color.a / 255.0);
}

static const char *blend_name(ReaperUiCompBlend blend) {
    switch (blend) {
        case REAPER_UI_COMP_BLEND_MULTIPLY: return "multiply";
        case REAPER_UI_COMP_BLEND_SCREEN: return "screen";
        case REAPER_UI_COMP_BLEND_OVERLAY: return "overlay";
        case REAPER_UI_COMP_BLEND_DARKEN: return "darken";
        case REAPER_UI_COMP_BLEND_LIGHTEN: return "lighten";
        case REAPER_UI_COMP_BLEND_NORMAL:
        default: return "normal";
    }
}

static int paint_definition(SvgWriter *writer, const ReaperUiCompPaint *paint,
                            size_t command_index, const char *suffix, int fill) {
    size_t index;
    if (paint->kind == REAPER_UI_COMP_PAINT_LINEAR) {
        if (!append(writer, "<linearGradient id=\"g%zu-%s\" gradientUnits=\"userSpaceOnUse\" x1=\"%.3f\" y1=\"%.3f\" x2=\"%.3f\" y2=\"%.3f\">",
                    command_index, suffix, paint->x1, paint->y1, paint->x2, paint->y2)) return 0;
    } else if (paint->kind == REAPER_UI_COMP_PAINT_RADIAL) {
        if (!append(writer, "<radialGradient id=\"g%zu-%s\" gradientUnits=\"userSpaceOnUse\" cx=\"%.3f\" cy=\"%.3f\" r=\"%.3f\" fx=\"%.3f\" fy=\"%.3f\">",
                    command_index, suffix, paint->x1, paint->y1, paint->radius, paint->x2, paint->y2)) return 0;
    } else {
        return 1;
    }
    for (index = 0u; index < paint->stop_count; ++index) {
        const ReaperUiCompGradientStop *stop = &paint->stops[index];
        if (!append(writer, "<stop offset=\"%.4f\" stop-color=\"#%02x%02x%02x\" stop-opacity=\"%.4f\"/>",
                    stop->offset, (unsigned int)stop->color.r, (unsigned int)stop->color.g,
                    (unsigned int)stop->color.b, (double)stop->color.a / 255.0)) return 0;
    }
    if (!append(writer, paint->kind == REAPER_UI_COMP_PAINT_LINEAR ? "</linearGradient>" : "</radialGradient>")) return 0;
    (void)fill;
    return 1;
}

static int paint_attrs(SvgWriter *writer, const ReaperUiCompPaint *paint,
                       size_t index, const char *suffix, const char *attribute) {
    if (paint->kind == REAPER_UI_COMP_PAINT_NONE) return append(writer, "%s=\"none\"", attribute);
    if (paint->kind == REAPER_UI_COMP_PAINT_SOLID) return color_attrs(writer, attribute, paint->color);
    return append(writer, "%s=\"url(#g%zu-%s)\"", attribute, index, suffix);
}

static int shadow_definition(SvgWriter *writer, const ReaperUiCompShadow *shadow, size_t index) {
    if (!shadow->enabled) return 1;
    if (!append(writer, "<filter id=\"s%zu\" x=\"-60%%\" y=\"-60%%\" width=\"220%%\" height=\"220%%\" color-interpolation-filters=\"sRGB\">", index)) return 0;
    if (shadow->spread > 0.0) {
        if (!append(writer, "<feMorphology in=\"SourceAlpha\" operator=\"dilate\" radius=\"%.3f\" result=\"spread\"/>", shadow->spread)) return 0;
        if (!append(writer, "<feGaussianBlur in=\"spread\" stdDeviation=\"%.3f\" result=\"blurred\"/>", shadow->blur)) return 0;
    } else if (!append(writer, "<feGaussianBlur in=\"SourceAlpha\" stdDeviation=\"%.3f\" result=\"blurred\"/>", shadow->blur)) return 0;
    if (!append(writer, "<feOffset in=\"blurred\" dx=\"%.3f\" dy=\"%.3f\" result=\"offset\"/>", shadow->offset_x, shadow->offset_y)) return 0;
    if (!append(writer, "<feFlood flood-color=\"#%02x%02x%02x\" flood-opacity=\"%.4f\" result=\"color\"/>",
                (unsigned int)shadow->color.r, (unsigned int)shadow->color.g,
                (unsigned int)shadow->color.b, (double)shadow->color.a / 255.0)) return 0;
    return append(writer, "<feComposite in=\"color\" in2=\"offset\" operator=\"in\" result=\"shadow\"/><feMerge><feMergeNode in=\"shadow\"/><feMergeNode in=\"SourceGraphic\"/></feMerge></filter>");
}

static int clip_definition(SvgWriter *writer, const ReaperUiCompRect *clip, size_t index) {
    return append(writer, "<clipPath id=\"c%zu\" clipPathUnits=\"userSpaceOnUse\"><rect x=\"%.3f\" y=\"%.3f\" width=\"%.3f\" height=\"%.3f\"/></clipPath>",
                  index, clip->x, clip->y, clip->width, clip->height);
}

static int path_data(SvgWriter *writer, const ReaperUiCompCommand *command) {
    size_t index;
    if (!append(writer, "d=\"")) return 0;
    for (index = 0u; index < command->path_count; ++index) {
        const ReaperUiCompPathSegment *segment = &command->path[index];
        switch (segment->kind) {
            case REAPER_UI_COMP_PATH_MOVE:
                if (!append(writer, "M %.3f %.3f ", segment->x1, segment->y1)) return 0;
                break;
            case REAPER_UI_COMP_PATH_LINE:
                if (!append(writer, "L %.3f %.3f ", segment->x1, segment->y1)) return 0;
                break;
            case REAPER_UI_COMP_PATH_QUAD:
                if (!append(writer, "Q %.3f %.3f %.3f %.3f ", segment->x1, segment->y1, segment->x2, segment->y2)) return 0;
                break;
            case REAPER_UI_COMP_PATH_CUBIC:
                if (!append(writer, "C %.3f %.3f %.3f %.3f %.3f %.3f ", segment->x1, segment->y1,
                            segment->x2, segment->y2, segment->x3, segment->y3)) return 0;
                break;
            case REAPER_UI_COMP_PATH_CLOSE:
                if (!append(writer, "Z ")) return 0;
                break;
            default:
                return 0;
        }
    }
    return append(writer, "\"");
}

static int render_command(SvgWriter *writer, const ReaperUiCompCommand *command, size_t index) {
    const char *fit = "xMidYMid meet";
    if (command->fill.kind == REAPER_UI_COMP_PAINT_LINEAR || command->fill.kind == REAPER_UI_COMP_PAINT_RADIAL) {
        if (!paint_definition(writer, &command->fill, index, "f", 1)) return 0;
    }
    if (command->shadow.enabled && !shadow_definition(writer, &command->shadow, index)) return 0;
    if (command->has_clip && !clip_definition(writer, &command->clip, index)) return 0;
    if (!append(writer, "<g opacity=\"%.4f\" style=\"mix-blend-mode:%s\"", command->opacity, blend_name(command->blend))) return 0;
    if (command->has_transform && !append(writer, " transform=\"matrix(%.6f %.6f %.6f %.6f %.6f %.6f)\"",
        command->transform.a, command->transform.b, command->transform.c,
        command->transform.d, command->transform.e, command->transform.f)) return 0;
    if (command->shadow.enabled && !append(writer, " filter=\"url(#s%zu)\"", index)) return 0;
    if (command->has_clip && !append(writer, " clip-path=\"url(#c%zu)\"", index)) return 0;
    if (!append(writer, "><%s ", command->kind == REAPER_UI_COMP_IMAGE ? "image" :
        command->kind == REAPER_UI_COMP_PATH ? "path" :
        command->kind == REAPER_UI_COMP_ELLIPSE ? "ellipse" :
        command->kind == REAPER_UI_COMP_LINE ? "line" : "rect")) return 0;
    if (command->kind == REAPER_UI_COMP_RECT || command->kind == REAPER_UI_COMP_ROUNDED_RECT) {
        if (!append(writer, "x=\"%.3f\" y=\"%.3f\" width=\"%.3f\" height=\"%.3f\"",
                    command->bounds.x, command->bounds.y, command->bounds.width, command->bounds.height)) return 0;
        if (command->kind == REAPER_UI_COMP_ROUNDED_RECT &&
            !append(writer, " rx=\"%.3f\" ry=\"%.3f\"", command->corner_radius, command->corner_radius)) return 0;
    } else if (command->kind == REAPER_UI_COMP_ELLIPSE) {
        if (!append(writer, "cx=\"%.3f\" cy=\"%.3f\" rx=\"%.3f\" ry=\"%.3f\"",
                    command->bounds.x + command->bounds.width / 2.0,
                    command->bounds.y + command->bounds.height / 2.0,
                    command->bounds.width / 2.0, command->bounds.height / 2.0)) return 0;
    } else if (command->kind == REAPER_UI_COMP_LINE) {
        if (!append(writer, "x1=\"%.3f\" y1=\"%.3f\" x2=\"%.3f\" y2=\"%.3f\"",
                    command->bounds.x, command->bounds.y,
                    command->bounds.x + command->bounds.width,
                    command->bounds.y + command->bounds.height)) return 0;
    } else if (command->kind == REAPER_UI_COMP_PATH) {
        if (!path_data(writer, command)) return 0;
        if (!append(writer, " fill-rule=\"%s\"", command->fill_rule == REAPER_UI_COMP_FILL_EVENODD ? "evenodd" : "nonzero")) return 0;
    } else if (command->kind == REAPER_UI_COMP_IMAGE) {
        if (command->image_fit == REAPER_UI_COMP_IMAGE_COVER) fit = "xMidYMid slice";
        else if (command->image_fit == REAPER_UI_COMP_IMAGE_STRETCH) fit = "none";
        if (!append(writer, "x=\"%.3f\" y=\"%.3f\" width=\"%.3f\" height=\"%.3f\" href=\"%s\" preserveAspectRatio=\"%s\"",
                    command->bounds.x, command->bounds.y, command->bounds.width,
                    command->bounds.height, command->asset_key, fit)) return 0;
    }
    if (command->kind != REAPER_UI_COMP_IMAGE) {
        if (!append(writer, " ")) return 0;
        if (!paint_attrs(writer, &command->fill, index, "f", "fill")) return 0;
        if (!append(writer, " ")) return 0;
        if (command->stroke.width > 0.0 && command->stroke.color.a > 0u) {
            if (!color_attrs(writer, "stroke", command->stroke.color)) return 0;
            if (!append(writer, " stroke-width=\"%.3f\"", command->stroke.width)) return 0;
        } else if (!append(writer, "stroke=\"none\"")) return 0;
        if (command->kind == REAPER_UI_COMP_LINE && command->stroke.width > 0.0 &&
            !append(writer, " stroke-linecap=\"round\"")) return 0;
    }
    return append(writer, "/></g>");
}

ReaperUiCompResult reaper_ui_compositor_render_svg(const ReaperUiCompositorDesc *description,
                                                    char *buffer, size_t capacity,
                                                    size_t *out_bytes) {
    SvgWriter writer;
    ReaperUiCompResult validation;
    size_t index;
    if (buffer == NULL || capacity == 0u || out_bytes == NULL) return REAPER_UI_COMP_INVALID_ARGUMENT;
    buffer[0] = '\0';
    *out_bytes = 0u;
    validation = reaper_ui_compositor_validate(description);
    if (validation != REAPER_UI_COMP_OK) return validation;
    if (capacity > REAPER_UI_COMPOSITOR_MAX_OUTPUT) return REAPER_UI_COMP_INVALID_ARGUMENT;
    writer.buffer = buffer;
    writer.capacity = capacity;
    writer.length = 0u;
    writer.error = REAPER_UI_COMP_OK;
    if (!append(&writer, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%.0f\" height=\"%.0f\" viewBox=\"0 0 %.3f %.3f\" role=\"img\">",
                description->width, description->height, description->width, description->height)) goto failed;
    if (description->background.a > 0u &&
        !append(&writer, "<rect width=\"100%%\" height=\"100%%\" fill=\"#%02x%02x%02x\" fill-opacity=\"%.4f\"/>",
                (unsigned int)description->background.r, (unsigned int)description->background.g,
                (unsigned int)description->background.b, (double)description->background.a / 255.0)) goto failed;
    for (index = 0u; index < description->command_count; ++index) {
        if (!render_command(&writer, &description->commands[index], index)) goto failed;
    }
    if (!append(&writer, "</svg>")) goto failed;
    if (writer.length >= capacity) return REAPER_UI_COMP_BUFFER_TOO_SMALL;
    buffer[writer.length] = '\0';
    *out_bytes = writer.length;
    return REAPER_UI_COMP_OK;

failed:
    if (writer.error != REAPER_UI_COMP_OK) return writer.error;
    return REAPER_UI_COMP_INVALID_COMMAND;
}

const char *reaper_ui_compositor_result_name(ReaperUiCompResult result) {
    switch (result) {
        case REAPER_UI_COMP_OK: return "ok";
        case REAPER_UI_COMP_INVALID_ARGUMENT: return "invalid_argument";
        case REAPER_UI_COMP_INVALID_SCENE: return "invalid_scene";
        case REAPER_UI_COMP_INVALID_COMMAND: return "invalid_command";
        case REAPER_UI_COMP_UNSAFE_ASSET: return "unsafe_asset";
        case REAPER_UI_COMP_BUFFER_TOO_SMALL: return "buffer_too_small";
        default: return "unknown";
    }
}
