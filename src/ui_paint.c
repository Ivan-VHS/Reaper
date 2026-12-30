#include "reaper/ui_paint.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint32_t id;
    int visible;
    ReaperPaintNodeDesc desc;
    ReaperPaintPathCommand *path;
    char text[REAPER_UI_PAINT_TEXT_BYTES];
    char font_family[REAPER_UI_PAINT_FONT_BYTES];
} ReaperPaintNode;

struct ReaperPaintScene {
    double width;
    double height;
    size_t count;
    size_t capacity;
    ReaperPaintNode *nodes;
};

typedef struct {
    char *buffer;
    size_t capacity;
    size_t length;
    ReaperPaintResult error;
} SvgWriter;

static int finite_between(double value, double low, double high) {
    return isfinite(value) && value >= low && value <= high;
}

static int valid_bool(int value) { return value == 0 || value == 1; }

static int valid_utf8_xml(const char *value) {
    const unsigned char *cursor = (const unsigned char *)value;
    while (*cursor != 0u) {
        unsigned int continuation = 0u;
        unsigned char first = *cursor;
        if (first < 0x20u && first != 0x09u && first != 0x0Au && first != 0x0Du) return 0;
        if (first < 0x80u) { ++cursor; continue; }
        if (first >= 0xC2u && first <= 0xDFu) continuation = 1u;
        else if (first >= 0xE0u && first <= 0xEFu) continuation = 2u;
        else if (first >= 0xF0u && first <= 0xF4u) continuation = 3u;
        else return 0;
        {
            unsigned int i;
            for (i = 1u; i <= continuation; ++i) {
                if (cursor[i] == 0u || (cursor[i] & 0xC0u) != 0x80u) return 0;
            }
        }
        if ((first == 0xE0u && cursor[1] < 0xA0u) ||
            (first == 0xEDu && cursor[1] >= 0xA0u) ||
            (first == 0xF0u && cursor[1] < 0x90u) ||
            (first == 0xF4u && cursor[1] >= 0x90u)) return 0;
        cursor += continuation + 1u;
    }
    return 1;
}

static int valid_color_source(const ReaperPaintSource *source) {
    size_t i;
    if (source == NULL || source->kind < REAPER_PAINT_SOLID ||
        source->kind > REAPER_PAINT_RADIAL_GRADIENT) return 0;
    if (source->kind == REAPER_PAINT_SOLID) return source->stop_count == 0u;
    if (source->stop_count < 2u || source->stop_count > REAPER_UI_PAINT_MAX_GRADIENT_STOPS)
        return 0;
    for (i = 0u; i < source->stop_count; ++i) {
        if (!finite_between(source->stops[i].offset, 0.0, 1.0)) return 0;
        if (i > 0u && source->stops[i].offset <= source->stops[i - 1u].offset) return 0;
    }
    if (!finite_between(source->x1, -REAPER_UI_PAINT_GEOMETRY_MAX,
                        REAPER_UI_PAINT_GEOMETRY_MAX) ||
        !finite_between(source->y1, -REAPER_UI_PAINT_GEOMETRY_MAX,
                        REAPER_UI_PAINT_GEOMETRY_MAX)) return 0;
    if (source->kind == REAPER_PAINT_LINEAR_GRADIENT) {
        return finite_between(source->x2, -REAPER_UI_PAINT_GEOMETRY_MAX,
                              REAPER_UI_PAINT_GEOMETRY_MAX) &&
               finite_between(source->y2, -REAPER_UI_PAINT_GEOMETRY_MAX,
                              REAPER_UI_PAINT_GEOMETRY_MAX) &&
               (source->x1 != source->x2 || source->y1 != source->y2);
    }
    return finite_between(source->radius, 0.001, REAPER_UI_PAINT_GEOMETRY_MAX);
}

static int valid_style(const ReaperPaintStyle *style) {
    size_t i;
    if (style == NULL || !valid_color_source(&style->fill) ||
        !finite_between(style->stroke_width, 0.0, 256.0) ||
        !finite_between(style->opacity, 0.0, 1.0) ||
        style->line_cap < REAPER_PAINT_CAP_BUTT || style->line_cap > REAPER_PAINT_CAP_SQUARE ||
        style->line_join < REAPER_PAINT_JOIN_MITER || style->line_join > REAPER_PAINT_JOIN_BEVEL ||
        style->blend_mode < REAPER_PAINT_BLEND_NORMAL || style->blend_mode > REAPER_PAINT_BLEND_LIGHTEN ||
        style->dash_count > REAPER_UI_PAINT_MAX_DASHES || !valid_bool(style->shadow.enabled)) return 0;
    for (i = 0u; i < style->dash_count; ++i) {
        if (!finite_between(style->dash[i], 0.001, 4096.0)) return 0;
    }
    if (style->shadow.enabled &&
        (!finite_between(style->shadow.offset_x, -4096.0, 4096.0) ||
         !finite_between(style->shadow.offset_y, -4096.0, 4096.0) ||
         !finite_between(style->shadow.blur_radius, 0.0, 128.0))) return 0;
    return 1;
}

static int valid_transform(const ReaperPaintTransform *transform) {
    return valid_bool(transform->enabled) &&
        finite_between(transform->a, -100000.0, 100000.0) &&
        finite_between(transform->b, -100000.0, 100000.0) &&
        finite_between(transform->c, -100000.0, 100000.0) &&
        finite_between(transform->d, -100000.0, 100000.0) &&
        finite_between(transform->e, -REAPER_UI_PAINT_GEOMETRY_MAX, REAPER_UI_PAINT_GEOMETRY_MAX) &&
        finite_between(transform->f, -REAPER_UI_PAINT_GEOMETRY_MAX, REAPER_UI_PAINT_GEOMETRY_MAX);
}

static int valid_clip(const ReaperPaintClip *clip) {
    if (!valid_bool(clip->enabled)) return 0;
    if (!clip->enabled) return 1;
    return finite_between(clip->x, -REAPER_UI_PAINT_GEOMETRY_MAX, REAPER_UI_PAINT_GEOMETRY_MAX) &&
        finite_between(clip->y, -REAPER_UI_PAINT_GEOMETRY_MAX, REAPER_UI_PAINT_GEOMETRY_MAX) &&
        finite_between(clip->width, 0.001, REAPER_UI_PAINT_GEOMETRY_MAX) &&
        finite_between(clip->height, 0.001, REAPER_UI_PAINT_GEOMETRY_MAX);
}

static int valid_path(const ReaperPaintPathCommand *path, size_t count) {
    size_t i;
    int has_move = 0;
    if (path == NULL || count == 0u || count > REAPER_UI_PAINT_MAX_PATH_COMMANDS) return 0;
    for (i = 0u; i < count; ++i) {
        const ReaperPaintPathCommand *command = &path[i];
        switch (command->kind) {
            case REAPER_PAINT_PATH_MOVE:
            case REAPER_PAINT_PATH_LINE:
                if (!finite_between(command->x1, -REAPER_UI_PAINT_GEOMETRY_MAX, REAPER_UI_PAINT_GEOMETRY_MAX) ||
                    !finite_between(command->y1, -REAPER_UI_PAINT_GEOMETRY_MAX, REAPER_UI_PAINT_GEOMETRY_MAX)) return 0;
                if (command->kind == REAPER_PAINT_PATH_MOVE) has_move = 1;
                else if (!has_move) return 0;
                break;
            case REAPER_PAINT_PATH_QUAD:
                if (!has_move ||
                    !finite_between(command->x1, -REAPER_UI_PAINT_GEOMETRY_MAX, REAPER_UI_PAINT_GEOMETRY_MAX) ||
                    !finite_between(command->y1, -REAPER_UI_PAINT_GEOMETRY_MAX, REAPER_UI_PAINT_GEOMETRY_MAX) ||
                    !finite_between(command->x2, -REAPER_UI_PAINT_GEOMETRY_MAX, REAPER_UI_PAINT_GEOMETRY_MAX) ||
                    !finite_between(command->y2, -REAPER_UI_PAINT_GEOMETRY_MAX, REAPER_UI_PAINT_GEOMETRY_MAX)) return 0;
                break;
            case REAPER_PAINT_PATH_CUBIC:
                if (!has_move ||
                    !finite_between(command->x1, -REAPER_UI_PAINT_GEOMETRY_MAX, REAPER_UI_PAINT_GEOMETRY_MAX) ||
                    !finite_between(command->y1, -REAPER_UI_PAINT_GEOMETRY_MAX, REAPER_UI_PAINT_GEOMETRY_MAX) ||
                    !finite_between(command->x2, -REAPER_UI_PAINT_GEOMETRY_MAX, REAPER_UI_PAINT_GEOMETRY_MAX) ||
                    !finite_between(command->y2, -REAPER_UI_PAINT_GEOMETRY_MAX, REAPER_UI_PAINT_GEOMETRY_MAX) ||
                    !finite_between(command->x3, -REAPER_UI_PAINT_GEOMETRY_MAX, REAPER_UI_PAINT_GEOMETRY_MAX) ||
                    !finite_between(command->y3, -REAPER_UI_PAINT_GEOMETRY_MAX, REAPER_UI_PAINT_GEOMETRY_MAX)) return 0;
                break;
            case REAPER_PAINT_PATH_CLOSE:
                if (!has_move) return 0;
                break;
            default: return 0;
        }
    }
    return has_move;
}

static int valid_desc(const ReaperPaintNodeDesc *desc) {
    if (desc == NULL || desc->kind < REAPER_PAINT_RECT || desc->kind > REAPER_PAINT_TEXT ||
        !valid_style(&desc->style) || !valid_transform(&desc->transform) || !valid_clip(&desc->clip)) return 0;
    if (!finite_between(desc->x, -REAPER_UI_PAINT_GEOMETRY_MAX, REAPER_UI_PAINT_GEOMETRY_MAX) ||
        !finite_between(desc->y, -REAPER_UI_PAINT_GEOMETRY_MAX, REAPER_UI_PAINT_GEOMETRY_MAX) ||
        !finite_between(desc->width, 0.0, REAPER_UI_PAINT_GEOMETRY_MAX) ||
        !finite_between(desc->height, 0.0, REAPER_UI_PAINT_GEOMETRY_MAX) ||
        !finite_between(desc->corner_radius, 0.0, REAPER_UI_PAINT_GEOMETRY_MAX)) return 0;
    if ((desc->kind == REAPER_PAINT_RECT || desc->kind == REAPER_PAINT_ROUNDED_RECT ||
         desc->kind == REAPER_PAINT_ELLIPSE) && (desc->width <= 0.0 || desc->height <= 0.0)) return 0;
    if (desc->kind == REAPER_PAINT_PATH && !valid_path(desc->path, desc->path_count)) return 0;
    if (desc->kind != REAPER_PAINT_PATH && (desc->path != NULL || desc->path_count != 0u)) return 0;
    if (desc->kind == REAPER_PAINT_TEXT) {
        if (desc->text == NULL || desc->font_family == NULL || desc->text[0] == '\0' ||
            strlen(desc->text) >= REAPER_UI_PAINT_TEXT_BYTES ||
            strlen(desc->font_family) >= REAPER_UI_PAINT_FONT_BYTES ||
            !valid_utf8_xml(desc->text) || !valid_utf8_xml(desc->font_family) ||
            !finite_between(desc->font_size, 0.1, 512.0) ||
            desc->font_weight < 100u || desc->font_weight > 900u || desc->font_weight % 100u != 0u ||
            desc->text_align < 0 || desc->text_align > 2 || desc->width <= 0.0 || desc->height <= 0.0) return 0;
    } else if (desc->text != NULL || desc->font_family != NULL) return 0;
    return 1;
}

ReaperPaintResult reaper_paint_scene_create(double width, double height, size_t node_capacity,
                                             ReaperPaintScene **out_scene) {
    ReaperPaintScene *scene;
    if (out_scene == NULL) return REAPER_PAINT_INVALID_ARGUMENT;
    *out_scene = NULL;
    if (!finite_between(width, 1.0, REAPER_UI_PAINT_GEOMETRY_MAX) ||
        !finite_between(height, 1.0, REAPER_UI_PAINT_GEOMETRY_MAX) ||
        node_capacity == 0u || node_capacity > REAPER_UI_PAINT_MAX_NODES) return REAPER_PAINT_INVALID_ARGUMENT;
    scene = (ReaperPaintScene *)calloc(1u, sizeof *scene);
    if (scene == NULL) return REAPER_PAINT_OUT_OF_MEMORY;
    scene->nodes = (ReaperPaintNode *)calloc(node_capacity, sizeof *scene->nodes);
    if (scene->nodes == NULL) {
        free(scene);
        return REAPER_PAINT_OUT_OF_MEMORY;
    }
    scene->width = width;
    scene->height = height;
    scene->capacity = node_capacity;
    *out_scene = scene;
    return REAPER_PAINT_OK;
}

void reaper_paint_scene_destroy(ReaperPaintScene *scene) {
    size_t i;
    if (scene == NULL) return;
    for (i = 0u; i < scene->count; ++i) free(scene->nodes[i].path);
    free(scene->nodes);
    free(scene);
}

size_t reaper_paint_scene_node_count(const ReaperPaintScene *scene) {
    return scene == NULL ? 0u : scene->count;
}

ReaperPaintResult reaper_paint_scene_add_node(ReaperPaintScene *scene,
                                               const ReaperPaintNodeDesc *description,
                                               uint32_t *out_node_id) {
    ReaperPaintNode *node;
    if (scene == NULL || description == NULL || out_node_id == NULL) return REAPER_PAINT_INVALID_ARGUMENT;
    *out_node_id = 0u;
    if (!valid_desc(description)) return REAPER_PAINT_INVALID_ARGUMENT;
    if (scene->count >= scene->capacity || scene->count >= REAPER_UI_PAINT_MAX_NODES)
        return REAPER_PAINT_CAPACITY_EXCEEDED;
    node = &scene->nodes[scene->count];
    memset(node, 0, sizeof *node);
    node->id = (uint32_t)(scene->count + 1u);
    node->visible = 1;
    node->desc = *description;
    if (description->kind == REAPER_PAINT_PATH) {
        node->path = (ReaperPaintPathCommand *)malloc(description->path_count * sizeof *node->path);
        if (node->path == NULL) return REAPER_PAINT_OUT_OF_MEMORY;
        memcpy(node->path, description->path, description->path_count * sizeof *node->path);
        node->desc.path = node->path;
    }
    if (description->kind == REAPER_PAINT_TEXT) {
        memcpy(node->text, description->text, strlen(description->text) + 1u);
        memcpy(node->font_family, description->font_family, strlen(description->font_family) + 1u);
        node->desc.text = node->text;
        node->desc.font_family = node->font_family;
    }
    ++scene->count;
    *out_node_id = node->id;
    return REAPER_PAINT_OK;
}

ReaperPaintResult reaper_paint_scene_set_visible(ReaperPaintScene *scene, uint32_t node_id,
                                                  int visible) {
    if (scene == NULL || node_id == 0u || (size_t)node_id > scene->count || !valid_bool(visible))
        return REAPER_PAINT_INVALID_ARGUMENT;
    scene->nodes[(size_t)node_id - 1u].visible = visible;
    return REAPER_PAINT_OK;
}

static int writer_append(SvgWriter *writer, const char *format, ...) {
    va_list args;
    int written;
    size_t remaining;
    if (writer->error != REAPER_PAINT_OK) return 0;
    if (writer->length >= writer->capacity) {
        writer->error = REAPER_PAINT_BUFFER_TOO_SMALL;
        return 0;
    }
    remaining = writer->capacity - writer->length;
    va_start(args, format);
    written = vsnprintf(writer->buffer + writer->length, remaining, format, args);
    va_end(args);
    if (written < 0 || (size_t)written >= remaining) {
        writer->error = REAPER_PAINT_BUFFER_TOO_SMALL;
        return 0;
    }
    writer->length += (size_t)written;
    return 1;
}

static int writer_escape(SvgWriter *writer, const char *value) {
    const unsigned char *cursor = (const unsigned char *)value;
    while (*cursor != 0u) {
        switch (*cursor) {
            case '&': if (!writer_append(writer, "&amp;")) return 0; break;
            case '<': if (!writer_append(writer, "&lt;")) return 0; break;
            case '>': if (!writer_append(writer, "&gt;")) return 0; break;
            case '"': if (!writer_append(writer, "&quot;")) return 0; break;
            case '\'': if (!writer_append(writer, "&apos;")) return 0; break;
            case '\n': case '\r': case '\t':
                if (!writer_append(writer, "%c", (int)*cursor)) return 0;
                break;
            default:
                if (*cursor < 0x20u) return 0;
                if (!writer_append(writer, "%c", (int)*cursor)) return 0;
                break;
        }
        ++cursor;
    }
    return 1;
}

static const char *blend_name(ReaperPaintBlendMode mode) {
    switch (mode) {
        case REAPER_PAINT_BLEND_MULTIPLY: return "multiply";
        case REAPER_PAINT_BLEND_SCREEN: return "screen";
        case REAPER_PAINT_BLEND_OVERLAY: return "overlay";
        case REAPER_PAINT_BLEND_DARKEN: return "darken";
        case REAPER_PAINT_BLEND_LIGHTEN: return "lighten";
        default: return "normal";
    }
}

static int writer_color(SvgWriter *writer, const char *attribute, ReaperPaintColor color,
                        const char *opacity_attribute) {
    if (!writer_append(writer, " %s=\"#%02X%02X%02X\"", attribute,
                       (unsigned int)color.r, (unsigned int)color.g, (unsigned int)color.b)) return 0;
    if (opacity_attribute != NULL &&
        !writer_append(writer, " %s=\"%.4f\"", opacity_attribute, (double)color.a / 255.0)) return 0;
    return 1;
}

static int writer_defs(SvgWriter *writer, const ReaperPaintScene *scene) {
    size_t i;
    if (!writer_append(writer, "<defs>\n")) return 0;
    for (i = 0u; i < scene->count; ++i) {
        const ReaperPaintNode *node = &scene->nodes[i];
        const ReaperPaintNodeDesc *desc = &node->desc;
        const ReaperPaintSource *fill = &desc->style.fill;
        size_t stop;
        if (!node->visible) continue;
        if (fill->kind == REAPER_PAINT_LINEAR_GRADIENT) {
            if (!writer_append(writer, "<linearGradient id=\"paint-fill-%u\" gradientUnits=\"userSpaceOnUse\" x1=\"%.3f\" y1=\"%.3f\" x2=\"%.3f\" y2=\"%.3f\">\n",
                               (unsigned int)node->id, fill->x1, fill->y1, fill->x2, fill->y2)) return 0;
            for (stop = 0u; stop < fill->stop_count; ++stop) {
                const ReaperPaintGradientStop *item = &fill->stops[stop];
                if (!writer_append(writer, "<stop offset=\"%.4f\"", item->offset) ||
                    !writer_color(writer, "stop-color", item->color, "stop-opacity") ||
                    !writer_append(writer, "/>\n")) return 0;
            }
            if (!writer_append(writer, "</linearGradient>\n")) return 0;
        } else if (fill->kind == REAPER_PAINT_RADIAL_GRADIENT) {
            if (!writer_append(writer, "<radialGradient id=\"paint-fill-%u\" gradientUnits=\"userSpaceOnUse\" cx=\"%.3f\" cy=\"%.3f\" r=\"%.3f\">\n",
                               (unsigned int)node->id, fill->x1, fill->y1, fill->radius)) return 0;
            for (stop = 0u; stop < fill->stop_count; ++stop) {
                const ReaperPaintGradientStop *item = &fill->stops[stop];
                if (!writer_append(writer, "<stop offset=\"%.4f\"", item->offset) ||
                    !writer_color(writer, "stop-color", item->color, "stop-opacity") ||
                    !writer_append(writer, "/>\n")) return 0;
            }
            if (!writer_append(writer, "</radialGradient>\n")) return 0;
        }
        if (desc->clip.enabled) {
            if (!writer_append(writer, "<clipPath id=\"paint-clip-%u\" clipPathUnits=\"userSpaceOnUse\"><rect x=\"%.3f\" y=\"%.3f\" width=\"%.3f\" height=\"%.3f\"/></clipPath>\n",
                               (unsigned int)node->id, desc->clip.x, desc->clip.y,
                               desc->clip.width, desc->clip.height)) return 0;
        }
        if (desc->style.shadow.enabled) {
            if (!writer_append(writer, "<filter id=\"paint-shadow-%u\" x=\"-50%%\" y=\"-50%%\" width=\"200%%\" height=\"200%%\" color-interpolation-filters=\"sRGB\">\n",
                               (unsigned int)node->id) ||
                !writer_append(writer, "<feGaussianBlur in=\"SourceAlpha\" stdDeviation=\"%.3f\" result=\"shadow-blur\"/>\n",
                               desc->style.shadow.blur_radius) ||
                !writer_append(writer, "<feOffset in=\"shadow-blur\" dx=\"%.3f\" dy=\"%.3f\" result=\"shadow-offset\"/>\n",
                               desc->style.shadow.offset_x, desc->style.shadow.offset_y) ||
                !writer_append(writer, "<feFlood flood-color=\"#%02X%02X%02X\" flood-opacity=\"%.4f\" result=\"shadow-color\"/>\n",
                               (unsigned int)desc->style.shadow.color.r,
                               (unsigned int)desc->style.shadow.color.g,
                               (unsigned int)desc->style.shadow.color.b,
                               (double)desc->style.shadow.color.a / 255.0) ||
                !writer_append(writer, "<feComposite in=\"shadow-color\" in2=\"shadow-offset\" operator=\"in\" result=\"shadow-result\"/>\n") ||
                !writer_append(writer, "<feMerge><feMergeNode in=\"shadow-result\"/><feMergeNode in=\"SourceGraphic\"/></feMerge></filter>\n")) return 0;
        }
    }
    return writer_append(writer, "</defs>\n");
}

static int writer_node_open(SvgWriter *writer, const ReaperPaintNode *node) {
    const ReaperPaintNodeDesc *desc = &node->desc;
    if (!writer_append(writer, "<g opacity=\"%.4f\"", desc->style.opacity)) return 0;
    {
        const double a = desc->transform.enabled ? desc->transform.a : 1.0;
        const double b = desc->transform.enabled ? desc->transform.b : 0.0;
        const double c = desc->transform.enabled ? desc->transform.c : 0.0;
        const double d = desc->transform.enabled ? desc->transform.d : 1.0;
        const double e = (desc->transform.enabled ? desc->transform.e : 0.0) + a * desc->x + c * desc->y;
        const double f = (desc->transform.enabled ? desc->transform.f : 0.0) + b * desc->x + d * desc->y;
        if (!writer_append(writer, " transform=\"matrix(%.6f %.6f %.6f %.6f %.6f %.6f)\"",
                           a, b, c, d, e, f)) return 0;
    }
    if (desc->clip.enabled && !writer_append(writer, " clip-path=\"url(#paint-clip-%u)\"", (unsigned int)node->id)) return 0;
    if (desc->style.shadow.enabled && !writer_append(writer, " filter=\"url(#paint-shadow-%u)\"", (unsigned int)node->id)) return 0;
    if (desc->style.blend_mode != REAPER_PAINT_BLEND_NORMAL &&
        !writer_append(writer, " style=\"mix-blend-mode:%s\"", blend_name(desc->style.blend_mode))) return 0;
    return writer_append(writer, ">\n");
}

static int writer_shape_style(SvgWriter *writer, const ReaperPaintNode *node) {
    const ReaperPaintStyle *style = &node->desc.style;
    if (style->fill.kind == REAPER_PAINT_SOLID) {
        if (!writer_color(writer, "fill", style->fill.solid, "fill-opacity")) return 0;
    } else if (!writer_append(writer, " fill=\"url(#paint-fill-%u)\"", (unsigned int)node->id)) return 0;
    if (!writer_color(writer, "stroke", style->stroke, "stroke-opacity")) return 0;
    if (!writer_append(writer, " stroke-width=\"%.3f\" stroke-linecap=\"%s\" stroke-linejoin=\"%s\"",
                       style->stroke_width,
                       style->line_cap == REAPER_PAINT_CAP_ROUND ? "round" :
                       style->line_cap == REAPER_PAINT_CAP_SQUARE ? "square" : "butt",
                       style->line_join == REAPER_PAINT_JOIN_ROUND ? "round" :
                       style->line_join == REAPER_PAINT_JOIN_BEVEL ? "bevel" : "miter")) return 0;
    if (style->dash_count > 0u) {
        size_t i;
        if (!writer_append(writer, " stroke-dasharray=\"")) return 0;
        for (i = 0u; i < style->dash_count; ++i) {
            if (!writer_append(writer, i == 0u ? "%.3f" : ",%.3f", style->dash[i])) return 0;
        }
        if (!writer_append(writer, "\"")) return 0;
    }
    return 1;
}

static int writer_path(SvgWriter *writer, const ReaperPaintNode *node) {
    size_t i;
    if (!writer_append(writer, "<path d=\"")) return 0;
    for (i = 0u; i < node->desc.path_count; ++i) {
        const ReaperPaintPathCommand *c = &node->path[i];
        switch (c->kind) {
            case REAPER_PAINT_PATH_MOVE: if (!writer_append(writer, "M%.3f %.3f ", c->x1, c->y1)) return 0; break;
            case REAPER_PAINT_PATH_LINE: if (!writer_append(writer, "L%.3f %.3f ", c->x1, c->y1)) return 0; break;
            case REAPER_PAINT_PATH_QUAD: if (!writer_append(writer, "Q%.3f %.3f %.3f %.3f ", c->x1, c->y1, c->x2, c->y2)) return 0; break;
            case REAPER_PAINT_PATH_CUBIC: if (!writer_append(writer, "C%.3f %.3f %.3f %.3f %.3f %.3f ", c->x1, c->y1, c->x2, c->y2, c->x3, c->y3)) return 0; break;
            case REAPER_PAINT_PATH_CLOSE: if (!writer_append(writer, "Z ")) return 0; break;
            default: return 0;
        }
    }
    if (!writer_append(writer, "\"")) return 0;
    if (!writer_shape_style(writer, node)) return 0;
    return writer_append(writer, "/>\n");
}

static int writer_shape(SvgWriter *writer, const ReaperPaintNode *node) {
    const ReaperPaintNodeDesc *desc = &node->desc;
    if (!writer_node_open(writer, node)) return 0;
    switch (desc->kind) {
        case REAPER_PAINT_RECT:
        case REAPER_PAINT_ROUNDED_RECT:
            if (!writer_append(writer, "<rect x=\"0\" y=\"0\" width=\"%.3f\" height=\"%.3f\"",
                               desc->width, desc->height)) return 0;
            if (desc->kind == REAPER_PAINT_ROUNDED_RECT &&
                !writer_append(writer, " rx=\"%.3f\" ry=\"%.3f\"", desc->corner_radius, desc->corner_radius)) return 0;
            if (!writer_shape_style(writer, node) || !writer_append(writer, "/>\n")) return 0;
            break;
        case REAPER_PAINT_ELLIPSE:
            if (!writer_append(writer, "<ellipse cx=\"%.3f\" cy=\"%.3f\" rx=\"%.3f\" ry=\"%.3f\"",
                               desc->width / 2.0, desc->height / 2.0,
                               desc->width / 2.0, desc->height / 2.0) ||
                !writer_shape_style(writer, node) || !writer_append(writer, "/>\n")) return 0;
            break;
        case REAPER_PAINT_LINE:
            if (!writer_append(writer, "<line x1=\"0\" y1=\"0\" x2=\"%.3f\" y2=\"%.3f\"",
                               desc->width, desc->height) ||
                !writer_shape_style(writer, node) || !writer_append(writer, "/>\n")) return 0;
            break;
        case REAPER_PAINT_PATH:
            if (!writer_path(writer, node)) return 0;
            break;
        case REAPER_PAINT_TEXT: {
            const char *anchor = desc->text_align == 1 ? "middle" : desc->text_align == 2 ? "end" : "start";
            const double text_x = desc->text_align == 1 ? desc->width / 2.0 :
                                  desc->text_align == 2 ? desc->width : 0.0;
            if (!writer_append(writer, "<text x=\"%.3f\" y=\"%.3f\" font-size=\"%.3f\" font-weight=\"%u\" text-anchor=\"%s\" font-family=\"",
                               text_x, desc->font_size, desc->font_size,
                               (unsigned int)desc->font_weight, anchor) ||
                !writer_escape(writer, desc->font_family) || !writer_append(writer, "\"")) return 0;
            if (!writer_shape_style(writer, node) || !writer_append(writer, ">") ||
                !writer_escape(writer, desc->text) || !writer_append(writer, "</text>\n")) return 0;
            break;
        }
        default: return 0;
    }
    return writer_append(writer, "</g>\n");
}

ReaperPaintResult reaper_paint_scene_render_svg(const ReaperPaintScene *scene, char *buffer,
                                                 size_t buffer_capacity, size_t *out_bytes) {
    SvgWriter writer;
    size_t i;
    if (scene == NULL || buffer == NULL || buffer_capacity == 0u || out_bytes == NULL)
        return REAPER_PAINT_INVALID_ARGUMENT;
    *out_bytes = 0u;
    buffer[0] = '\0';
    writer.buffer = buffer;
    writer.capacity = buffer_capacity;
    writer.length = 0u;
    writer.error = REAPER_PAINT_OK;
    if (!writer_append(&writer, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%.3f\" height=\"%.3f\" viewBox=\"0 0 %.3f %.3f\">\n",
                       scene->width, scene->height, scene->width, scene->height) ||
        !writer_defs(&writer, scene)) goto done;
    for (i = 0u; i < scene->count; ++i) {
        if (scene->nodes[i].visible && !writer_shape(&writer, &scene->nodes[i])) goto done;
    }
    if (!writer_append(&writer, "</svg>")) goto done;
    if (writer.length >= buffer_capacity) {
        writer.error = REAPER_PAINT_BUFFER_TOO_SMALL;
        goto done;
    }
    buffer[writer.length] = '\0';
    *out_bytes = writer.length;
    return REAPER_PAINT_OK;

done:
    buffer[0] = '\0';
    return writer.error == REAPER_PAINT_OK ? REAPER_PAINT_INVALID_ARGUMENT : writer.error;
}

const char *reaper_paint_result_name(ReaperPaintResult result) {
    switch (result) {
        case REAPER_PAINT_OK: return "ok";
        case REAPER_PAINT_INVALID_ARGUMENT: return "invalid_argument";
        case REAPER_PAINT_CAPACITY_EXCEEDED: return "capacity_exceeded";
        case REAPER_PAINT_BUFFER_TOO_SMALL: return "buffer_too_small";
        case REAPER_PAINT_OUT_OF_MEMORY: return "out_of_memory";
        default: return "unknown";
    }
}
