#include "reaper/ui_compositor_v2.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char *buffer;
    size_t capacity;
    size_t length;
    ReaperUiResult error;
} SvgContextV2;

struct ReaperUiCompositorV2 {
    ReaperUiScene *scene;
    ReaperUiPaintV2 *paints;
    size_t paint_capacity;
};

typedef struct {
    const ReaperUiCompositorV2 *compositor;
    const ReaperUiRendererV2 *renderer;
    ReaperUiNodeInfo *nodes;
    size_t *first_child;
    size_t *last_child;
    size_t *next_sibling;
    size_t count;
} RenderTreeV2;

static int finite_between_v2(double value, double low, double high) {
    return isfinite(value) && value >= low && value <= high;
}

static int all_zero(const unsigned char *bytes, size_t count) {
    size_t index;
    for (index = 0u; index < count; ++index) {
        if (bytes[index] != 0u) return 0;
    }
    return 1;
}

static int safe_font_family(const char *value) {
    const unsigned char *cursor = (const unsigned char *)value;
    if (value[0] == '\0') return 1;
    while (*cursor != 0u) {
        unsigned char ch = *cursor;
        if (!((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
              (ch >= '0' && ch <= '9') || ch == ' ' || ch == '-' ||
              ch == '_' || ch == ',')) return 0;
        ++cursor;
    }
    return 1;
}

static int safe_svg_path(const char *value) {
    const unsigned char *cursor = (const unsigned char *)value;
    int has_command = 0;
    int has_number = 0;
    if (value[0] != 'M' && value[0] != 'm') return 0;
    while (*cursor != 0u) {
        unsigned char ch = *cursor;
        if (strchr("MmLlHhVvCcSsQqTtAaZz", (int)ch) != NULL) {
            has_command = 1;
        } else if ((ch >= '0' && ch <= '9') || ch == '+' || ch == '-' || ch == '.') {
            has_number = 1;
        } else if (ch != ',' && ch != ' ' && ch != '\t' && ch != '\r' && ch != '\n') {
            return 0;
        }
        ++cursor;
    }
    return has_command && has_number;
}

void reaper_ui_paint_v2_init(ReaperUiPaintV2 *paint) {
    if (paint == NULL) return;
    memset(paint, 0, sizeof *paint);
    paint->struct_size = (uint32_t)sizeof *paint;
    paint->abi_version = REAPER_UI_COMPOSITOR_ABI_V2;
    paint->fill_kind = REAPER_UI_FILL_SOLID;
    paint->blend_mode = REAPER_UI_BLEND_NORMAL;
    paint->primitive_override = REAPER_UI_PRIMITIVE_DEFAULT;
    paint->transform[0] = 1.0;
    paint->transform[3] = 1.0;
}

ReaperUiResult reaper_ui_paint_v2_validate(const ReaperUiPaintV2 *paint) {
    size_t index;
    double previous_offset = -1.0;
    if (paint == NULL) return REAPER_UI_INVALID_ARGUMENT;
    if (paint->struct_size != (uint32_t)sizeof *paint ||
        paint->abi_version != REAPER_UI_COMPOSITOR_ABI_V2 || paint->reserved != 0u ||
        !all_zero(paint->reserved_flags, sizeof paint->reserved_flags) ||
        (paint->flags & ~REAPER_UI_PAINT_CLIP_CHILDREN) != 0u ||
        paint->fill_kind > REAPER_UI_FILL_RADIAL_GRADIENT ||
        paint->blend_mode > REAPER_UI_BLEND_OVERLAY ||
        paint->primitive_override > REAPER_UI_PRIMITIVE_PATH ||
        paint->transform_enabled > 1u ||
        paint->gradient_stop_count > REAPER_UI_COMPOSITOR_MAX_GRADIENT_STOPS ||
        paint->shadow_count > REAPER_UI_COMPOSITOR_MAX_SHADOWS) {
        return REAPER_UI_INVALID_ARGUMENT;
    }
    if ((paint->fill_kind == REAPER_UI_FILL_SOLID && paint->gradient_stop_count != 0u) ||
        (paint->fill_kind != REAPER_UI_FILL_SOLID && paint->gradient_stop_count < 2u)) {
        return REAPER_UI_INVALID_ARGUMENT;
    }
    if (!finite_between_v2(paint->gradient_x1, 0.0, 1.0) ||
        !finite_between_v2(paint->gradient_y1, 0.0, 1.0) ||
        !finite_between_v2(paint->gradient_x2, 0.0, 1.0) ||
        !finite_between_v2(paint->gradient_y2, 0.0, 1.0) ||
        !finite_between_v2(paint->gradient_radius, 0.0, 1.0) ||
        !finite_between_v2(paint->letter_spacing, -32.0, 128.0) ||
        !finite_between_v2(paint->line_height, 0.0, 2048.0) ||
        !finite_between_v2(paint->filter_blur, 0.0, 128.0)) {
        return REAPER_UI_INVALID_ARGUMENT;
    }
    if (paint->fill_kind == REAPER_UI_FILL_RADIAL_GRADIENT && paint->gradient_radius <= 0.0) {
        return REAPER_UI_INVALID_ARGUMENT;
    }
    for (index = 0u; index < paint->gradient_stop_count; ++index) {
        const ReaperUiGradientStopV2 *stop = &paint->gradient_stops[index];
        if (!finite_between_v2(stop->offset, 0.0, 1.0) || stop->offset < previous_offset) {
            return REAPER_UI_INVALID_ARGUMENT;
        }
        previous_offset = stop->offset;
    }
    if (paint->fill_kind != REAPER_UI_FILL_SOLID &&
        (paint->gradient_stops[0].offset != 0.0 ||
         paint->gradient_stops[paint->gradient_stop_count - 1u].offset != 1.0)) {
        return REAPER_UI_INVALID_ARGUMENT;
    }
    for (index = 0u; index < paint->shadow_count; ++index) {
        const ReaperUiShadowV2 *shadow = &paint->shadows[index];
        if (!finite_between_v2(shadow->offset_x, -4096.0, 4096.0) ||
            !finite_between_v2(shadow->offset_y, -4096.0, 4096.0) ||
            !finite_between_v2(shadow->blur, 0.0, 256.0) ||
            !finite_between_v2(shadow->spread, -128.0, 128.0) ||
            !all_zero(shadow->reserved, sizeof shadow->reserved)) {
            return REAPER_UI_INVALID_ARGUMENT;
        }
    }
    for (index = 0u; index < 4u; ++index) {
        if (!finite_between_v2(paint->corner_radii[index], 0.0, REAPER_UI_RUNTIME_GEOMETRY_MAX)) {
            return REAPER_UI_INVALID_ARGUMENT;
        }
    }
    for (index = 0u; index < 6u; ++index) {
        if (!finite_between_v2(paint->transform[index], -1000000.0, 1000000.0)) {
            return REAPER_UI_INVALID_ARGUMENT;
        }
    }
    if (paint->transform_enabled &&
        fabs(paint->transform[0] * paint->transform[3] -
             paint->transform[1] * paint->transform[2]) < 1.0e-12) {
        return REAPER_UI_INVALID_ARGUMENT;
    }
    if (memchr(paint->font_family, '\0', sizeof paint->font_family) == NULL ||
        !safe_font_family(paint->font_family)) return REAPER_UI_INVALID_ARGUMENT;
    if (memchr(paint->path_data, '\0', sizeof paint->path_data) == NULL) {
        return REAPER_UI_INVALID_ARGUMENT;
    }
    if (paint->primitive_override == REAPER_UI_PRIMITIVE_PATH) {
        if (!safe_svg_path(paint->path_data)) return REAPER_UI_INVALID_ARGUMENT;
    } else if (paint->path_data[0] != '\0') {
        return REAPER_UI_INVALID_ARGUMENT;
    }
    return REAPER_UI_OK;
}

ReaperUiResult reaper_ui_compositor_v2_create(ReaperUiScene *scene,
                                               ReaperUiCompositorV2 **out_compositor) {
    ReaperUiCompositorV2 *compositor;
    size_t index;
    if (scene == NULL || out_compositor == NULL) return REAPER_UI_INVALID_ARGUMENT;
    *out_compositor = NULL;
    if (reaper_ui_scene_node_count(scene) == 0u ||
        reaper_ui_scene_node_count(scene) > REAPER_UI_RUNTIME_MAX_NODES) {
        return REAPER_UI_INVALID_ARGUMENT;
    }
    compositor = (ReaperUiCompositorV2 *)calloc(1u, sizeof *compositor);
    if (compositor == NULL) return REAPER_UI_CAPACITY_EXCEEDED;
    compositor->paints = (ReaperUiPaintV2 *)calloc(REAPER_UI_RUNTIME_MAX_NODES,
                                                     sizeof *compositor->paints);
    if (compositor->paints == NULL) {
        free(compositor);
        return REAPER_UI_CAPACITY_EXCEEDED;
    }
    compositor->scene = scene;
    compositor->paint_capacity = REAPER_UI_RUNTIME_MAX_NODES;
    for (index = 0u; index < REAPER_UI_RUNTIME_MAX_NODES; ++index) {
        reaper_ui_paint_v2_init(&compositor->paints[index]);
    }
    *out_compositor = compositor;
    return REAPER_UI_OK;
}

void reaper_ui_compositor_v2_destroy(ReaperUiCompositorV2 *compositor) {
    if (compositor == NULL) return;
    free(compositor->paints);
    free(compositor);
}

ReaperUiResult reaper_ui_compositor_v2_set_paint(ReaperUiCompositorV2 *compositor,
                                                  uint32_t node_id,
                                                  const ReaperUiPaintV2 *paint) {
    ReaperUiNodeInfo node;
    ReaperUiResult result;
    if (compositor == NULL || paint == NULL || node_id == 0u ||
        (size_t)node_id >= compositor->paint_capacity) return REAPER_UI_INVALID_ARGUMENT;
    result = reaper_ui_paint_v2_validate(paint);
    if (result != REAPER_UI_OK) return result;
    result = reaper_ui_scene_get_node(compositor->scene, node_id, &node);
    if (result != REAPER_UI_OK) return result;
    compositor->paints[(size_t)node_id - 1u] = *paint;
    return REAPER_UI_OK;
}

ReaperUiResult reaper_ui_compositor_v2_get_paint(const ReaperUiCompositorV2 *compositor,
                                                  uint32_t node_id,
                                                  ReaperUiPaintV2 *out_paint) {
    ReaperUiNodeInfo node;
    ReaperUiResult result;
    if (compositor == NULL || out_paint == NULL || node_id == 0u ||
        (size_t)node_id >= compositor->paint_capacity) return REAPER_UI_INVALID_ARGUMENT;
    result = reaper_ui_scene_get_node(compositor->scene, node_id, &node);
    if (result != REAPER_UI_OK) return result;
    *out_paint = compositor->paints[(size_t)node_id - 1u];
    return REAPER_UI_OK;
}

static void transform_identity(double matrix[6]) {
    matrix[0] = 1.0; matrix[1] = 0.0; matrix[2] = 0.0;
    matrix[3] = 1.0; matrix[4] = 0.0; matrix[5] = 0.0;
}

static void transform_compose(const double parent[6], const double local[6], double out[6]) {
    out[0] = parent[0] * local[0] + parent[2] * local[1];
    out[1] = parent[1] * local[0] + parent[3] * local[1];
    out[2] = parent[0] * local[2] + parent[2] * local[3];
    out[3] = parent[1] * local[2] + parent[3] * local[3];
    out[4] = parent[0] * local[4] + parent[2] * local[5] + parent[4];
    out[5] = parent[1] * local[4] + parent[3] * local[5] + parent[5];
}

static ReaperUiRect transform_rect(const ReaperUiRect *rect, const double matrix[6]) {
    double x1 = rect->x * matrix[0] + rect->y * matrix[2] + matrix[4];
    double y1 = rect->x * matrix[1] + rect->y * matrix[3] + matrix[5];
    double x2 = (rect->x + rect->width) * matrix[0] + rect->y * matrix[2] + matrix[4];
    double y2 = (rect->x + rect->width) * matrix[1] + rect->y * matrix[3] + matrix[5];
    double x3 = (rect->x + rect->width) * matrix[0] + (rect->y + rect->height) * matrix[2] + matrix[4];
    double y3 = (rect->x + rect->width) * matrix[1] + (rect->y + rect->height) * matrix[3] + matrix[5];
    double x4 = rect->x * matrix[0] + (rect->y + rect->height) * matrix[2] + matrix[4];
    double y4 = rect->x * matrix[1] + (rect->y + rect->height) * matrix[3] + matrix[5];
    double min_x = fmin(fmin(x1, x2), fmin(x3, x4));
    double min_y = fmin(fmin(y1, y2), fmin(y3, y4));
    double max_x = fmax(fmax(x1, x2), fmax(x3, x4));
    double max_y = fmax(fmax(y1, y2), fmax(y3, y4));
    return (ReaperUiRect){min_x, min_y, max_x - min_x, max_y - min_y};
}

static int rect_intersection(const ReaperUiRect *left, const ReaperUiRect *right,
                             ReaperUiRect *out) {
    double x1 = fmax(left->x, right->x);
    double y1 = fmax(left->y, right->y);
    double x2 = fmin(left->x + left->width, right->x + right->width);
    double y2 = fmin(left->y + left->height, right->y + right->height);
    if (x2 <= x1 || y2 <= y1) return 0;
    *out = (ReaperUiRect){x1, y1, x2 - x1, y2 - y1};
    return 1;
}

static int node_needs_paint(const ReaperUiNodeInfo *node,
                            const ReaperUiPaintV2 *paint) {
    if (paint->primitive_override == REAPER_UI_PRIMITIVE_PATH) return 1;
    if (node->kind == REAPER_UI_NODE_CONTAINER) {
        return node->style.fill.a != 0u || node->style.stroke.a != 0u ||
               paint->fill_kind != REAPER_UI_FILL_SOLID ||
               paint->shadow_count != 0u || paint->filter_blur > 0.0;
    }
    return 1;
}

static int render_tree_node(RenderTreeV2 *tree, size_t index, size_t depth,
                            const double parent_transform[6], double parent_opacity,
                            const ReaperUiRect *parent_clip, int parent_has_clip) {
    const ReaperUiNodeInfo *node = &tree->nodes[index];
    const ReaperUiPaintV2 *paint = &tree->compositor->paints[index];
    ReaperUiRenderCommandV2 command;
    double world_transform[6];
    double effective_opacity;
    ReaperUiRect next_clip;
    int next_has_clip = parent_has_clip;
    size_t child;
    if (depth > REAPER_UI_RUNTIME_MAX_DEPTH) return 0;
    if (!node->visible || parent_opacity <= 0.0) return 1;
    if (paint->transform_enabled) transform_compose(parent_transform, paint->transform, world_transform);
    else memcpy(world_transform, parent_transform, sizeof world_transform);
    effective_opacity = parent_opacity * node->style.opacity;
    if (!isfinite(effective_opacity) || effective_opacity <= 0.0) return 1;
    memset(&command, 0, sizeof command);
    command.struct_size = (uint32_t)sizeof command;
    command.abi_version = REAPER_UI_COMPOSITOR_ABI_V2;
    command.node = node;
    command.paint = paint;
    command.effective_opacity = effective_opacity;
    memcpy(command.world_transform, world_transform, sizeof world_transform);
    command.has_clip = parent_has_clip;
    if (parent_has_clip && parent_clip != NULL) command.clip_bounds = *parent_clip;

    if (node_needs_paint(node, paint) && tree->renderer->draw_node(tree->renderer->context, &command) != 0) {
        return 0;
    }
    if ((paint->flags & REAPER_UI_PAINT_CLIP_CHILDREN) != 0u) {
        ReaperUiRect transformed = transform_rect(&node->bounds, world_transform);
        if (parent_has_clip && parent_clip != NULL) {
            if (!rect_intersection(parent_clip, &transformed, &next_clip)) return 1;
        } else {
            next_clip = transformed;
        }
        next_has_clip = 1;
    } else if (parent_has_clip && parent_clip != NULL) {
        next_clip = *parent_clip;
    }
    child = tree->first_child[index];
    while (child != SIZE_MAX) {
        if (!render_tree_node(tree, child, depth + 1u, world_transform,
                              effective_opacity, next_has_clip ? &next_clip : NULL,
                              next_has_clip)) return 0;
        child = tree->next_sibling[child];
    }
    return 1;
}

static void free_render_tree(RenderTreeV2 *tree) {
    free(tree->nodes);
    free(tree->first_child);
    free(tree->last_child);
    free(tree->next_sibling);
    memset(tree, 0, sizeof *tree);
}

static ReaperUiResult build_render_tree(const ReaperUiCompositorV2 *compositor,
                                        RenderTreeV2 *tree) {
    size_t index;
    size_t count;
    if (compositor == NULL || tree == NULL) return REAPER_UI_INVALID_ARGUMENT;
    memset(tree, 0, sizeof *tree);
    count = reaper_ui_scene_node_count(compositor->scene);
    if (count == 0u || count > REAPER_UI_RUNTIME_MAX_NODES) return REAPER_UI_INVALID_TREE;
    tree->nodes = (ReaperUiNodeInfo *)calloc(count, sizeof *tree->nodes);
    tree->first_child = (size_t *)malloc(count * sizeof *tree->first_child);
    tree->last_child = (size_t *)malloc(count * sizeof *tree->last_child);
    tree->next_sibling = (size_t *)malloc(count * sizeof *tree->next_sibling);
    if (tree->nodes == NULL || tree->first_child == NULL ||
        tree->last_child == NULL || tree->next_sibling == NULL) {
        free_render_tree(tree);
        return REAPER_UI_CAPACITY_EXCEEDED;
    }
    tree->count = count;
    tree->compositor = compositor;
    for (index = 0u; index < count; ++index) {
        ReaperUiResult result = reaper_ui_scene_get_node(compositor->scene,
                                                          (uint32_t)(index + 1u),
                                                          &tree->nodes[index]);
        if (result != REAPER_UI_OK || tree->nodes[index].id != index + 1u) {
            free_render_tree(tree);
            return REAPER_UI_INVALID_TREE;
        }
        tree->first_child[index] = SIZE_MAX;
        tree->last_child[index] = SIZE_MAX;
        tree->next_sibling[index] = SIZE_MAX;
    }
    for (index = 1u; index < count; ++index) {
        uint32_t parent_id = tree->nodes[index].parent_id;
        size_t parent_index;
        if (parent_id == 0u || (size_t)parent_id > count) {
            free_render_tree(tree);
            return REAPER_UI_INVALID_TREE;
        }
        parent_index = (size_t)parent_id - 1u;
        if (tree->first_child[parent_index] == SIZE_MAX) {
            tree->first_child[parent_index] = index;
        } else {
            tree->next_sibling[tree->last_child[parent_index]] = index;
        }
        tree->last_child[parent_index] = index;
    }
    return REAPER_UI_OK;
}

ReaperUiResult reaper_ui_compositor_v2_render(const ReaperUiCompositorV2 *compositor,
                                               const ReaperUiRendererV2 *renderer) {
    RenderTreeV2 tree;
    ReaperUiResult result;
    double identity[6];
    ReaperUiNodeInfo root;
    int draw_ok;
    if (compositor == NULL || renderer == NULL ||
        renderer->struct_size != (uint32_t)sizeof *renderer ||
        renderer->abi_version != REAPER_UI_COMPOSITOR_ABI_V2 || renderer->reserved != 0u ||
        renderer->begin == NULL || renderer->draw_node == NULL || renderer->end == NULL) {
        return REAPER_UI_INVALID_ARGUMENT;
    }
    result = build_render_tree(compositor, &tree);
    if (result != REAPER_UI_OK) return result;
    tree.renderer = renderer;
    result = reaper_ui_scene_get_node(compositor->scene, 1u, &root);
    if (result != REAPER_UI_OK) {
        free_render_tree(&tree);
        return result;
    }
    if (renderer->begin(renderer->context, root.bounds.width, root.bounds.height) != 0) {
        free_render_tree(&tree);
        return REAPER_UI_RENDERER_ERROR;
    }
    transform_identity(identity);
    draw_ok = render_tree_node(&tree, 0u, 0u, identity, 1.0, NULL, 0);
    if (renderer->end(renderer->context) != 0) draw_ok = 0;
    free_render_tree(&tree);
    return draw_ok ? REAPER_UI_OK : REAPER_UI_RENDERER_ERROR;
}

static int svg_append_v2(SvgContextV2 *svg, const char *format, ...) {
    va_list args;
    int written;
    size_t remaining;
    if (svg->error != REAPER_UI_OK) return 0;
    if (svg->length >= svg->capacity) {
        svg->error = REAPER_UI_BUFFER_TOO_SMALL;
        return 0;
    }
    remaining = svg->capacity - svg->length;
    va_start(args, format);
    written = vsnprintf(svg->buffer + svg->length, remaining, format, args);
    va_end(args);
    if (written < 0 || (size_t)written >= remaining) {
        svg->error = REAPER_UI_BUFFER_TOO_SMALL;
        return 0;
    }
    svg->length += (size_t)written;
    return 1;
}

static int svg_escape_v2(SvgContextV2 *svg, const char *value) {
    const unsigned char *cursor = (const unsigned char *)value;
    while (*cursor != 0u) {
        const char *replacement = NULL;
        switch (*cursor) {
            case '&': replacement = "&amp;"; break;
            case '<': replacement = "&lt;"; break;
            case '>': replacement = "&gt;"; break;
            case '"': replacement = "&quot;"; break;
            case '\'': replacement = "&apos;"; break;
            default: break;
        }
        if (replacement != NULL) {
            if (!svg_append_v2(svg, "%s", replacement)) return 0;
        } else if (*cursor < 0x20u && *cursor != '\n' && *cursor != '\r' && *cursor != '\t') {
            if (!svg_append_v2(svg, "&#xFFFD;")) return 0;
        } else if (!svg_append_v2(svg, "%c", (int)*cursor)) {
            return 0;
        }
        ++cursor;
    }
    return 1;
}

static int svg_color_v2(SvgContextV2 *svg, ReaperUiColor color,
                        double opacity, const char *attribute) {
    return svg_append_v2(svg,
        "%s=\"#%02x%02x%02x\" %s-opacity=\"%.4f\"",
        attribute, (unsigned int)color.r, (unsigned int)color.g,
        (unsigned int)color.b, attribute,
        ((double)color.a / 255.0) * opacity) ? 1 : 0;
}

static int svg_defs_v2(SvgContextV2 *svg, const ReaperUiRenderCommandV2 *command) {
    const ReaperUiPaintV2 *paint = command->paint;
    const ReaperUiNodeInfo *node = command->node;
    size_t index;
    if (paint->fill_kind != REAPER_UI_FILL_SOLID) {
        if (paint->fill_kind == REAPER_UI_FILL_LINEAR_GRADIENT) {
            if (!svg_append_v2(svg,
                "<defs><linearGradient id=\"ui-fill-%u\" gradientUnits=\"objectBoundingBox\" x1=\"%.4f\" y1=\"%.4f\" x2=\"%.4f\" y2=\"%.4f\">",
                (unsigned int)node->id, paint->gradient_x1, paint->gradient_y1,
                paint->gradient_x2, paint->gradient_y2)) return 0;
        } else {
            if (!svg_append_v2(svg,
                "<defs><radialGradient id=\"ui-fill-%u\" gradientUnits=\"objectBoundingBox\" cx=\"%.4f\" cy=\"%.4f\" r=\"%.4f\">",
                (unsigned int)node->id, paint->gradient_x1, paint->gradient_y1,
                paint->gradient_radius)) return 0;
        }
        for (index = 0u; index < paint->gradient_stop_count; ++index) {
            const ReaperUiGradientStopV2 *stop = &paint->gradient_stops[index];
            if (!svg_append_v2(svg,
                "<stop offset=\"%.4f\" stop-color=\"#%02x%02x%02x\" stop-opacity=\"%.4f\"/>",
                stop->offset, (unsigned int)stop->color.r,
                (unsigned int)stop->color.g, (unsigned int)stop->color.b,
                (double)stop->color.a / 255.0)) return 0;
        }
        if (!svg_append_v2(svg, "</%s></defs>",
            paint->fill_kind == REAPER_UI_FILL_LINEAR_GRADIENT ? "linearGradient" : "radialGradient")) return 0;
    }
    if (paint->shadow_count != 0u || paint->filter_blur > 0.0) {
        if (!svg_append_v2(svg,
            "<defs><filter id=\"ui-filter-%u\" x=\"-60%%\" y=\"-60%%\" width=\"220%%\" height=\"220%%\" color-interpolation-filters=\"sRGB\">",
            (unsigned int)node->id)) return 0;
        if (paint->filter_blur > 0.0 &&
            !svg_append_v2(svg, "<feGaussianBlur in=\"SourceGraphic\" stdDeviation=\"%.3f\" result=\"ui-blurred-source\"/>",
                           paint->filter_blur)) return 0;
        for (index = 0u; index < paint->shadow_count; ++index) {
            const ReaperUiShadowV2 *shadow = &paint->shadows[index];
            if (!svg_append_v2(svg,
                "<feGaussianBlur in=\"SourceAlpha\" stdDeviation=\"%.3f\" result=\"ui-shadow-blur-%u\"/>"
                "<feOffset in=\"ui-shadow-blur-%u\" dx=\"%.3f\" dy=\"%.3f\" result=\"ui-shadow-offset-%u\"/>",
                shadow->blur, (unsigned int)index, (unsigned int)index,
                shadow->offset_x, shadow->offset_y, (unsigned int)index)) return 0;
            if (shadow->spread > 0.0) {
                if (!svg_append_v2(svg,
                    "<feMorphology in=\"ui-shadow-offset-%u\" operator=\"dilate\" radius=\"%.3f\" result=\"ui-shadow-spread-%u\"/>",
                    (unsigned int)index, shadow->spread, (unsigned int)index)) return 0;
            } else if (shadow->spread < 0.0) {
                if (!svg_append_v2(svg,
                    "<feMorphology in=\"ui-shadow-offset-%u\" operator=\"erode\" radius=\"%.3f\" result=\"ui-shadow-spread-%u\"/>",
                    (unsigned int)index, -shadow->spread, (unsigned int)index)) return 0;
            }
            {
                char alpha_source[48];
                int source_written = snprintf(
                    alpha_source, sizeof alpha_source, "%s-%u",
                    shadow->spread == 0.0 ? "ui-shadow-offset" : "ui-shadow-spread",
                    (unsigned int)index);
                if (source_written < 0 || (size_t)source_written >= sizeof alpha_source) return 0;
                if (!svg_append_v2(svg,
                    "<feFlood flood-color=\"#%02x%02x%02x\" flood-opacity=\"%.4f\" result=\"ui-shadow-color-%u\"/>"
                    "<feComposite in=\"ui-shadow-color-%u\" in2=\"%s\" operator=\"in\" result=\"ui-shadow-%u\"/>",
                    (unsigned int)shadow->color.r, (unsigned int)shadow->color.g,
                    (unsigned int)shadow->color.b, (double)shadow->color.a / 255.0,
                    (unsigned int)index, (unsigned int)index, alpha_source,
                    (unsigned int)index)) return 0;
            }
        }
        if (!svg_append_v2(svg, "<feMerge>")) return 0;
        for (index = 0u; index < paint->shadow_count; ++index) {
            if (!svg_append_v2(svg, "<feMergeNode in=\"ui-shadow-%u\"/>", (unsigned int)index)) return 0;
        }
        if (paint->filter_blur > 0.0) {
            if (!svg_append_v2(svg, "<feMergeNode in=\"ui-blurred-source\"/>")) return 0;
        } else if (!svg_append_v2(svg, "<feMergeNode in=\"SourceGraphic\"/>")) {
            return 0;
        }
        if (!svg_append_v2(svg, "</feMerge></filter></defs>")) return 0;
    }
    if (command->has_clip) {
        if (!svg_append_v2(svg,
            "<defs><clipPath id=\"ui-clip-%u\" clipPathUnits=\"userSpaceOnUse\"><rect x=\"%.3f\" y=\"%.3f\" width=\"%.3f\" height=\"%.3f\"/></clipPath></defs>",
            (unsigned int)node->id, command->clip_bounds.x, command->clip_bounds.y,
            command->clip_bounds.width, command->clip_bounds.height)) return 0;
    }
    return 1;
}

static int svg_open_element_v2(SvgContextV2 *svg,
                               const ReaperUiRenderCommandV2 *command) {
    const ReaperUiPaintV2 *paint = command->paint;
    const ReaperUiNodeInfo *node = command->node;
    /* Clip in world coordinates before applying the node's composed transform. */
    if (!svg_append_v2(svg, "<g opacity=\"%.4f\"", command->effective_opacity)) return 0;
    if (command->has_clip && !svg_append_v2(svg, " clip-path=\"url(#ui-clip-%u)\"", (unsigned int)node->id)) return 0;
    if (!svg_append_v2(svg, "><g transform=\"matrix(%.6f %.6f %.6f %.6f %.6f %.6f)\"",
        command->world_transform[0], command->world_transform[1],
        command->world_transform[2], command->world_transform[3],
        command->world_transform[4], command->world_transform[5])) return 0;
    if ((paint->shadow_count != 0u || paint->filter_blur > 0.0) &&
        !svg_append_v2(svg, " filter=\"url(#ui-filter-%u)\"", (unsigned int)node->id)) return 0;
    if (paint->blend_mode != REAPER_UI_BLEND_NORMAL) {
        const char *mode = paint->blend_mode == REAPER_UI_BLEND_MULTIPLY ? "multiply" :
                           paint->blend_mode == REAPER_UI_BLEND_SCREEN ? "screen" : "overlay";
        if (!svg_append_v2(svg, " style=\"mix-blend-mode:%s\"", mode)) return 0;
    }
    return svg_append_v2(svg, "><g>" );
}

static int svg_fill_v2(SvgContextV2 *svg, const ReaperUiRenderCommandV2 *command) {
    if (command->paint->fill_kind == REAPER_UI_FILL_SOLID) {
        return svg_color_v2(svg, command->node->style.fill,
                            1.0, "fill");
    }
    return svg_append_v2(svg, "fill=\"url(#ui-fill-%u)\"", (unsigned int)command->node->id);
}

static double radius_for_rect(const ReaperUiNodeInfo *node,
                              const ReaperUiPaintV2 *paint, size_t index) {
    double radius = paint->corner_radii[index];
    if (radius == 0.0) radius = node->style.corner_radius;
    if (radius > node->bounds.width / 2.0) radius = node->bounds.width / 2.0;
    if (radius > node->bounds.height / 2.0) radius = node->bounds.height / 2.0;
    return radius;
}

static int svg_rounded_rect_path(SvgContextV2 *svg,
                                 const ReaperUiRenderCommandV2 *command) {
    const ReaperUiRect *r = &command->node->bounds;
    double tl = radius_for_rect(command->node, command->paint, 0u);
    double tr = radius_for_rect(command->node, command->paint, 1u);
    double br = radius_for_rect(command->node, command->paint, 2u);
    double bl = radius_for_rect(command->node, command->paint, 3u);
    return svg_append_v2(svg,
        "<path d=\"M %.3f %.3f H %.3f Q %.3f %.3f %.3f %.3f V %.3f Q %.3f %.3f %.3f %.3f H %.3f Q %.3f %.3f %.3f %.3f V %.3f Q %.3f %.3f %.3f %.3f Z\" ",
        r->x + tl, r->y, r->x + r->width - tr,
        r->x + r->width, r->y, r->x + r->width, r->y + tr,
        r->y + r->height - br, r->x + r->width, r->y + r->height,
        r->x + r->width - br, r->y + r->height,
        r->x + bl, r->x, r->y + r->height,
        r->x, r->y + r->height - bl,
        r->x, r->y, r->x + tl, r->y);
}

static int svg_draw_node_v2(void *context, const ReaperUiRenderCommandV2 *command) {
    SvgContextV2 *svg = (SvgContextV2 *)context;
    const ReaperUiNodeInfo *node = command->node;
    const ReaperUiPaintV2 *paint = command->paint;
    const ReaperUiRect *bounds = &node->bounds;
    const char *stroke_attr = "stroke";
    if (!svg_defs_v2(svg, command) || !svg_open_element_v2(svg, command)) return 1;
    if (paint->primitive_override == REAPER_UI_PRIMITIVE_PATH) {
        if (!svg_append_v2(svg, "<path d=\"")) return 1;
        if (!svg_escape_v2(svg, paint->path_data)) return 1;
        if (!svg_append_v2(svg, "\" ") || !svg_fill_v2(svg, command) ||
            !svg_append_v2(svg, " ") ||
            !svg_color_v2(svg, node->style.stroke, 1.0, stroke_attr)) return 1;
        if (node->style.stroke.a != 0u &&
            !svg_append_v2(svg, " stroke-width=\"%.3f\"", node->style.stroke_width)) return 1;
        if (!svg_append_v2(svg, "/>")) return 1;
    } else {
        switch (node->kind) {
            case REAPER_UI_NODE_CONTAINER:
            case REAPER_UI_NODE_RECT:
                if (!svg_append_v2(svg, "<rect x=\"%.3f\" y=\"%.3f\" width=\"%.3f\" height=\"%.3f\" ",
                                   bounds->x, bounds->y, bounds->width, bounds->height)) return 1;
                if (!svg_fill_v2(svg, command) || !svg_append_v2(svg, " ") ||
                    !svg_color_v2(svg, node->style.stroke, 1.0, stroke_attr)) return 1;
                if (node->style.stroke.a != 0u &&
                    !svg_append_v2(svg, " stroke-width=\"%.3f\"", node->style.stroke_width)) return 1;
                if (!svg_append_v2(svg, "/>")) return 1;
                break;
            case REAPER_UI_NODE_ROUNDED_RECT:
                if (!svg_rounded_rect_path(svg, command) || !svg_fill_v2(svg, command) ||
                    !svg_append_v2(svg, " ") ||
                    !svg_color_v2(svg, node->style.stroke, 1.0, stroke_attr)) return 1;
                if (node->style.stroke.a != 0u &&
                    !svg_append_v2(svg, " stroke-width=\"%.3f\"", node->style.stroke_width)) return 1;
                if (!svg_append_v2(svg, "/>")) return 1;
                break;
            case REAPER_UI_NODE_ELLIPSE:
                if (!svg_append_v2(svg,
                    "<ellipse cx=\"%.3f\" cy=\"%.3f\" rx=\"%.3f\" ry=\"%.3f\" ",
                    bounds->x + bounds->width / 2.0, bounds->y + bounds->height / 2.0,
                    bounds->width / 2.0, bounds->height / 2.0) || !svg_fill_v2(svg, command) ||
                    !svg_append_v2(svg, " ") ||
                    !svg_color_v2(svg, node->style.stroke, 1.0, stroke_attr)) return 1;
                if (node->style.stroke.a != 0u &&
                    !svg_append_v2(svg, " stroke-width=\"%.3f\"", node->style.stroke_width)) return 1;
                if (!svg_append_v2(svg, "/>")) return 1;
                break;
            case REAPER_UI_NODE_LINE:
                if (!svg_append_v2(svg,
                    "<line x1=\"%.3f\" y1=\"%.3f\" x2=\"%.3f\" y2=\"%.3f\" ",
                    bounds->x, bounds->y, bounds->x + bounds->width, bounds->y + bounds->height) ||
                    !svg_color_v2(svg, node->style.stroke, 1.0, "stroke") ||
                    !svg_append_v2(svg, " stroke-width=\"%.3f\"/>",
                        node->style.stroke_width > 0.0 ? node->style.stroke_width : 1.0)) return 1;
                break;
            case REAPER_UI_NODE_TEXT: {
                const char *font = paint->font_family[0] == '\0' ? "system-ui, sans-serif" : paint->font_family;
                const char *anchor = node->style.text_align == REAPER_UI_ALIGN_CENTER ? "middle" :
                                     node->style.text_align == REAPER_UI_ALIGN_END ? "end" : "start";
                double text_x = node->style.text_align == REAPER_UI_ALIGN_CENTER ? bounds->x + bounds->width / 2.0 :
                                node->style.text_align == REAPER_UI_ALIGN_END ? bounds->x + bounds->width : bounds->x;
                if (!svg_append_v2(svg,
                    "<text x=\"%.3f\" y=\"%.3f\" font-family=\"",
                    text_x, bounds->y + node->style.font_size)) return 1;
                if (!svg_escape_v2(svg, font) ||
                    !svg_append_v2(svg,
                    "\" font-size=\"%.3f\" font-weight=\"%u\" text-anchor=\"%s\" letter-spacing=\"%.3f\" ",
                    node->style.font_size, (unsigned int)node->style.font_weight,
                    anchor, paint->letter_spacing)) return 1;
                if (paint->line_height > 0.0 &&
                    !svg_append_v2(svg, "style=\"line-height:%.3fpx\" ", paint->line_height)) return 1;
                if (!svg_color_v2(svg, node->style.fill, 1.0, "fill") ||
                    !svg_append_v2(svg, ">")) return 1;
                if (!svg_escape_v2(svg, node->text) || !svg_append_v2(svg, "</text>")) return 1;
                break;
            }
            case REAPER_UI_NODE_IMAGE:
                if (!svg_append_v2(svg,
                    "<image x=\"%.3f\" y=\"%.3f\" width=\"%.3f\" height=\"%.3f\" preserveAspectRatio=\"xMidYMid meet\" href=\"",
                    bounds->x, bounds->y, bounds->width, bounds->height) ||
                    !svg_escape_v2(svg, node->asset_key) || !svg_append_v2(svg, "\" opacity=\"1\"/>")) return 1;
                break;
            default:
                return 1;
        }
    }
    return svg_append_v2(svg, "</g></g></g>\n") ? 0 : 1;
}

static int svg_begin_v2(void *context, double width, double height) {
    SvgContextV2 *svg = (SvgContextV2 *)context;
    return svg_append_v2(svg,
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%.3f\" height=\"%.3f\" viewBox=\"0 0 %.3f %.3f\">",
        width, height, width, height) ? 0 : 1;
}

static int svg_end_v2(void *context) {
    SvgContextV2 *svg = (SvgContextV2 *)context;
    return svg_append_v2(svg, "</svg>") ? 0 : 1;
}

ReaperUiResult reaper_ui_compositor_v2_render_svg(const ReaperUiCompositorV2 *compositor,
                                                   char *buffer,
                                                   size_t buffer_capacity,
                                                   size_t *out_bytes) {
    SvgContextV2 svg;
    ReaperUiRendererV2 renderer;
    ReaperUiResult result;
    if (compositor == NULL || buffer == NULL || buffer_capacity == 0u || out_bytes == NULL) {
        return REAPER_UI_INVALID_ARGUMENT;
    }
    buffer[0] = '\0';
    svg.buffer = buffer;
    svg.capacity = buffer_capacity;
    svg.length = 0u;
    svg.error = REAPER_UI_OK;
    memset(&renderer, 0, sizeof renderer);
    renderer.struct_size = (uint32_t)sizeof renderer;
    renderer.abi_version = REAPER_UI_COMPOSITOR_ABI_V2;
    renderer.context = &svg;
    renderer.begin = svg_begin_v2;
    renderer.draw_node = svg_draw_node_v2;
    renderer.end = svg_end_v2;
    result = reaper_ui_compositor_v2_render(compositor, &renderer);
    if (result != REAPER_UI_OK) return svg.error != REAPER_UI_OK ? svg.error : result;
    if (svg.length >= buffer_capacity) return REAPER_UI_BUFFER_TOO_SMALL;
    buffer[svg.length] = '\0';
    *out_bytes = svg.length;
    return REAPER_UI_OK;
}
