#include "reaper/ui_runtime.h"
#include "reaper/ui_extent.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint32_t id;
    uint32_t parent_id;
    size_t parent_index;
    size_t first_child;
    size_t last_child;
    size_t next_sibling;
    size_t depth;
    ReaperUiNodeKind kind;
    ReaperUiLayout layout;
    ReaperUiRole role;
    ReaperUiRect bounds;
    ReaperUiStyle style;
    double x;
    double y;
    double width;
    double height;
    double min_width;
    double max_width;
    double min_height;
    double max_height;
    double gap;
    double padding;
    double grow;
    uint32_t grid_columns;
    int visible;
    int enabled;
    int focusable;
    int interactive;
    char name[REAPER_UI_RUNTIME_ID_BYTES];
    char text[REAPER_UI_RUNTIME_TEXT_BYTES];
    char accessible_name[REAPER_UI_RUNTIME_LABEL_BYTES];
    char asset_key[REAPER_UI_RUNTIME_ASSET_BYTES];
} ReaperUiNode;

struct ReaperUiScene {
    size_t count;
    size_t capacity;
    double width;
    double height;
    double scale_x;
    double scale_y;
    size_t damage_count;
    int damage_full;
    ReaperUiRect damage[REAPER_UI_RUNTIME_MAX_DAMAGE_RECTS];
    ReaperUiNode *nodes;
};

static int finite_between(double value, double minimum, double maximum) {
    return isfinite(value) && value >= minimum && value <= maximum;
}

static int valid_boolean(int value) {
    return value == 0 || value == 1;
}

static int copy_bounded(char *destination, size_t capacity, const char *source) {
    size_t length;
    if (destination == NULL || capacity == 0u) return 0;
    if (source == NULL) source = "";
    length = strlen(source);
    if (length >= capacity) return 0;
    memcpy(destination, source, length + 1u);
    return 1;
}

static size_t index_for_id(const ReaperUiScene *scene, uint32_t node_id) {
    if (scene == NULL || node_id == 0u || (size_t)node_id > scene->count) return SIZE_MAX;
    if (scene->nodes[(size_t)node_id - 1u].id != node_id) return SIZE_MAX;
    return (size_t)node_id - 1u;
}

static int safe_asset_key(const char *asset_key) {
    const unsigned char *cursor = (const unsigned char *)asset_key;
    if (asset_key == NULL || asset_key[0] == '\0') return 0;
    if (!(strncmp(asset_key, "assets/", 7u) == 0 || strncmp(asset_key, "./", 2u) == 0)) return 0;
    while (*cursor != 0u) {
        if (*cursor == ':' || *cursor == '\\' || *cursor == '"' || *cursor == '\'') return 0;
        if (cursor[0] == '.' && cursor[1] == '.') return 0;
        ++cursor;
    }
    return 1;
}

static int valid_style(const ReaperUiStyle *style) {
    if (style == NULL) return 0;
    return finite_between(style->stroke_width, 0.0, 256.0) &&
           finite_between(style->corner_radius, 0.0, REAPER_UI_RUNTIME_GEOMETRY_MAX) &&
           finite_between(style->opacity, 0.0, 1.0) &&
           finite_between(style->font_size, 0.0, 512.0) &&
           (style->font_weight == 0u || (style->font_weight >= 100u && style->font_weight <= 900u)) &&
           style->text_align >= REAPER_UI_ALIGN_START && style->text_align <= REAPER_UI_ALIGN_END;
}

static int valid_node_description(const ReaperUiNodeDesc *description) {
    double max_width;
    double max_height;
    if (description == NULL) return 0;
    if (!isfinite(description->max_width) || !isfinite(description->max_height) ||
        description->max_width < 0.0 || description->max_height < 0.0) return 0;
    max_width = description->max_width > 0.0 ? description->max_width : REAPER_UI_RUNTIME_GEOMETRY_MAX;
    max_height = description->max_height > 0.0 ? description->max_height : REAPER_UI_RUNTIME_GEOMETRY_MAX;
    if (description->kind < REAPER_UI_NODE_CONTAINER || description->kind > REAPER_UI_NODE_IMAGE ||
        description->layout < REAPER_UI_LAYOUT_ABSOLUTE || description->layout > REAPER_UI_LAYOUT_GRID ||
        description->role < REAPER_UI_ROLE_GENERIC || description->role > REAPER_UI_ROLE_IMAGE ||
        !valid_style(&description->style) ||
        !finite_between(description->x, -REAPER_UI_RUNTIME_GEOMETRY_MAX, REAPER_UI_RUNTIME_GEOMETRY_MAX) ||
        !finite_between(description->y, -REAPER_UI_RUNTIME_GEOMETRY_MAX, REAPER_UI_RUNTIME_GEOMETRY_MAX) ||
        !finite_between(description->width, 0.0, REAPER_UI_RUNTIME_GEOMETRY_MAX) ||
        !finite_between(description->height, 0.0, REAPER_UI_RUNTIME_GEOMETRY_MAX) ||
        !finite_between(description->min_width, 0.0, REAPER_UI_RUNTIME_GEOMETRY_MAX) ||
        !finite_between(max_width, 0.0, REAPER_UI_RUNTIME_GEOMETRY_MAX) ||
        !finite_between(description->min_height, 0.0, REAPER_UI_RUNTIME_GEOMETRY_MAX) ||
        !finite_between(max_height, 0.0, REAPER_UI_RUNTIME_GEOMETRY_MAX) ||
        !finite_between(description->gap, 0.0, 4096.0) ||
        !finite_between(description->padding, 0.0, 4096.0) ||
        !finite_between(description->grow, 0.0, 1000000.0) ||
        description->min_width > max_width || description->min_height > max_height ||
        (description->layout == REAPER_UI_LAYOUT_GRID &&
         (description->grid_columns == 0u || description->grid_columns > REAPER_UI_RUNTIME_MAX_NODES)) ||
        (description->kind != REAPER_UI_NODE_CONTAINER && description->layout != REAPER_UI_LAYOUT_ABSOLUTE) ||
        !valid_boolean(description->visible) || !valid_boolean(description->enabled) ||
        !valid_boolean(description->focusable) || !valid_boolean(description->interactive)) return 0;
    if (description->kind == REAPER_UI_NODE_IMAGE && !safe_asset_key(description->asset_key)) return 0;
    if (description->name != NULL && strlen(description->name) >= REAPER_UI_RUNTIME_ID_BYTES) return 0;
    if (description->text != NULL && strlen(description->text) >= REAPER_UI_RUNTIME_TEXT_BYTES) return 0;
    if (description->accessible_name != NULL &&
        strlen(description->accessible_name) >= REAPER_UI_RUNTIME_LABEL_BYTES) return 0;
    if (description->asset_key != NULL && strlen(description->asset_key) >= REAPER_UI_RUNTIME_ASSET_BYTES) return 0;
    return 1;
}

static void copy_node_info(const ReaperUiNode *node, ReaperUiNodeInfo *out_node) {
    out_node->id = node->id;
    out_node->parent_id = node->parent_id;
    out_node->kind = node->kind;
    out_node->layout = node->layout;
    out_node->role = node->role;
    out_node->bounds = node->bounds;
    out_node->style = node->style;
    out_node->visible = node->visible;
    out_node->enabled = node->enabled;
    out_node->focusable = node->focusable;
    out_node->interactive = node->interactive;
    (void)copy_bounded(out_node->name, sizeof out_node->name, node->name);
    (void)copy_bounded(out_node->text, sizeof out_node->text, node->text);
    (void)copy_bounded(out_node->accessible_name, sizeof out_node->accessible_name, node->accessible_name);
    (void)copy_bounded(out_node->asset_key, sizeof out_node->asset_key, node->asset_key);
}

static double clamp_dimension(double preferred, double minimum, double maximum, double available) {
    ReaperUiDimension dimension;
    double resolved = minimum;
    dimension.minimum = minimum;
    dimension.preferred = preferred;
    dimension.maximum = maximum;
    if (!reaper_ui_resolve_dimension(&dimension, available, &resolved)) return minimum;
    return resolved;
}

static size_t child_count(const ReaperUiScene *scene, size_t parent_index) {
    size_t count = 0u;
    size_t child = scene->nodes[parent_index].first_child;
    while (child != SIZE_MAX) {
        ++count;
        child = scene->nodes[child].next_sibling;
    }
    return count;
}


static void damage_set_full(ReaperUiScene *scene) {
    if (scene == NULL) return;
    scene->damage_full = 1;
    scene->damage_count = 1u;
    scene->damage[0] = (ReaperUiRect){0.0, 0.0, scene->width, scene->height};
}

static int damage_rects_touch(const ReaperUiRect *first, const ReaperUiRect *second) {
    double first_right = first->x + first->width;
    double first_bottom = first->y + first->height;
    double second_right = second->x + second->width;
    double second_bottom = second->y + second->height;
    return first->x <= second_right && first_right >= second->x &&
           first->y <= second_bottom && first_bottom >= second->y;
}

static ReaperUiRect damage_rect_union(const ReaperUiRect *first, const ReaperUiRect *second) {
    double left = first->x < second->x ? first->x : second->x;
    double top = first->y < second->y ? first->y : second->y;
    double first_right = first->x + first->width;
    double second_right = second->x + second->width;
    double first_bottom = first->y + first->height;
    double second_bottom = second->y + second->height;
    double right = first_right > second_right ? first_right : second_right;
    double bottom = first_bottom > second_bottom ? first_bottom : second_bottom;
    return (ReaperUiRect){left, top, right - left, bottom - top};
}

static void damage_add_rect(ReaperUiScene *scene, const ReaperUiRect *rect) {
    ReaperUiRect merged;
    double right;
    double bottom;
    size_t index;
    if (scene == NULL || rect == NULL || scene->damage_full) return;
    if (!isfinite(rect->x) || !isfinite(rect->y) ||
        !isfinite(rect->width) || !isfinite(rect->height) ||
        rect->width <= 0.0 || rect->height <= 0.0) return;

    right = rect->x + rect->width;
    bottom = rect->y + rect->height;
    merged.x = rect->x < 0.0 ? 0.0 : rect->x;
    merged.y = rect->y < 0.0 ? 0.0 : rect->y;
    if (right > scene->width) right = scene->width;
    if (bottom > scene->height) bottom = scene->height;
    merged.width = right - merged.x;
    merged.height = bottom - merged.y;
    if (merged.width <= 0.0 || merged.height <= 0.0) return;

    /* Restart after each merge: expanded bounds may touch an earlier region. */
    index = 0u;
    while (index < scene->damage_count) {
        if (damage_rects_touch(&merged, &scene->damage[index])) {
            merged = damage_rect_union(&merged, &scene->damage[index]);
            --scene->damage_count;
            scene->damage[index] = scene->damage[scene->damage_count];
            index = 0u;
        } else {
            ++index;
        }
    }

    if (merged.x <= 0.0 && merged.y <= 0.0 &&
        merged.x + merged.width >= scene->width &&
        merged.y + merged.height >= scene->height) {
        damage_set_full(scene);
        return;
    }
    if (scene->damage_count >= REAPER_UI_RUNTIME_MAX_DAMAGE_RECTS) {
        damage_set_full(scene);
        return;
    }
    scene->damage[scene->damage_count++] = merged;
}

static void damage_add_subtree(ReaperUiScene *scene, size_t node_index, size_t depth) {
    size_t child;
    const ReaperUiNode *node;
    if (scene == NULL || node_index >= scene->count) return;
    if (depth > REAPER_UI_RUNTIME_MAX_DEPTH) {
        damage_set_full(scene);
        return;
    }
    node = &scene->nodes[node_index];
    damage_add_rect(scene, &node->bounds);
    child = node->first_child;
    while (child != SIZE_MAX) {
        damage_add_subtree(scene, child, depth + 1u);
        child = scene->nodes[child].next_sibling;
    }
}

static int ancestor_visible(const ReaperUiScene *scene, size_t node_index) {
    size_t current = node_index;
    while (current != SIZE_MAX) {
        const ReaperUiNode *node = &scene->nodes[current];
        if (!node->visible) return 0;
        current = node->parent_index;
    }
    return 1;
}

ReaperUiResult reaper_ui_scene_create(double width, double height, size_t node_capacity,
                                      ReaperUiScene **out_scene) {
    ReaperUiScene *scene;
    if (out_scene == NULL) return REAPER_UI_INVALID_ARGUMENT;
    *out_scene = NULL;
    if (!finite_between(width, 1.0, REAPER_UI_RUNTIME_GEOMETRY_MAX) ||
        !finite_between(height, 1.0, REAPER_UI_RUNTIME_GEOMETRY_MAX) ||
        node_capacity < 1u || node_capacity > REAPER_UI_RUNTIME_MAX_NODES) return REAPER_UI_INVALID_ARGUMENT;
    scene = (ReaperUiScene *)calloc(1u, sizeof *scene);
    if (scene == NULL) return REAPER_UI_CAPACITY_EXCEEDED;
    scene->nodes = (ReaperUiNode *)calloc(node_capacity, sizeof *scene->nodes);
    if (scene->nodes == NULL) {
        free(scene);
        return REAPER_UI_CAPACITY_EXCEEDED;
    }
    scene->capacity = node_capacity;
    scene->count = 1u;
    scene->width = width;
    scene->height = height;
    scene->scale_x = 1.0;
    scene->scale_y = 1.0;
    scene->nodes[0].id = 1u;
    scene->nodes[0].parent_id = 0u;
    scene->nodes[0].parent_index = SIZE_MAX;
    scene->nodes[0].first_child = SIZE_MAX;
    scene->nodes[0].last_child = SIZE_MAX;
    scene->nodes[0].next_sibling = SIZE_MAX;
    scene->nodes[0].kind = REAPER_UI_NODE_CONTAINER;
    scene->nodes[0].layout = REAPER_UI_LAYOUT_ABSOLUTE;
    scene->nodes[0].role = REAPER_UI_ROLE_WINDOW;
    scene->nodes[0].bounds = (ReaperUiRect){0.0, 0.0, width, height};
    scene->nodes[0].style.opacity = 1.0;
    scene->nodes[0].style.font_size = 16.0;
    scene->nodes[0].style.font_weight = 400u;
    scene->nodes[0].visible = 1;
    scene->nodes[0].enabled = 1;
    (void)copy_bounded(scene->nodes[0].name, sizeof scene->nodes[0].name, "root");
    (void)copy_bounded(scene->nodes[0].accessible_name, sizeof scene->nodes[0].accessible_name, "Application window");
    damage_set_full(scene);
    *out_scene = scene;
    return REAPER_UI_OK;
}

void reaper_ui_scene_destroy(ReaperUiScene *scene) {
    if (scene == NULL) return;
    free(scene->nodes);
    free(scene);
}

uint32_t reaper_ui_scene_root_id(const ReaperUiScene *scene) {
    return scene == NULL ? 0u : 1u;
}

size_t reaper_ui_scene_node_count(const ReaperUiScene *scene) {
    return scene == NULL ? 0u : scene->count;
}

ReaperUiResult reaper_ui_scene_add_node(ReaperUiScene *scene, const ReaperUiNodeDesc *description,
                                        uint32_t *out_id) {
    size_t parent_index;
    ReaperUiNode *node;
    char generated_name[REAPER_UI_RUNTIME_ID_BYTES];
    const char *name;
    double max_width;
    double max_height;
    if (scene == NULL || out_id == NULL || !valid_node_description(description)) return REAPER_UI_INVALID_ARGUMENT;
    if (scene->count >= scene->capacity || scene->count >= REAPER_UI_RUNTIME_MAX_NODES) return REAPER_UI_CAPACITY_EXCEEDED;
    parent_index = description->parent_id == 0u ? 0u : index_for_id(scene, description->parent_id);
    if (parent_index == SIZE_MAX) return REAPER_UI_NODE_NOT_FOUND;
    if (scene->nodes[parent_index].depth + 1u > REAPER_UI_RUNTIME_MAX_DEPTH) return REAPER_UI_CAPACITY_EXCEEDED;
    node = &scene->nodes[scene->count];
    memset(node, 0, sizeof *node);
    node->id = (uint32_t)(scene->count + 1u);
    node->parent_id = scene->nodes[parent_index].id;
    node->parent_index = parent_index;
    node->first_child = SIZE_MAX;
    node->last_child = SIZE_MAX;
    node->next_sibling = SIZE_MAX;
    node->depth = scene->nodes[parent_index].depth + 1u;
    node->kind = description->kind;
    node->layout = description->layout;
    node->role = description->role;
    node->style = description->style;
    if (node->style.font_size == 0.0) node->style.font_size = 16.0;
    if (node->style.font_weight == 0u) node->style.font_weight = 400u;
    node->x = description->x;
    node->y = description->y;
    node->width = description->width;
    node->height = description->height;
    node->min_width = description->min_width;
    node->max_width = description->max_width > 0.0 ? description->max_width : REAPER_UI_RUNTIME_GEOMETRY_MAX;
    node->min_height = description->min_height;
    node->max_height = description->max_height > 0.0 ? description->max_height : REAPER_UI_RUNTIME_GEOMETRY_MAX;
    node->gap = description->gap;
    node->padding = description->padding;
    node->grow = description->grow;
    node->grid_columns = description->grid_columns;
    node->visible = description->visible;
    node->enabled = description->enabled;
    node->focusable = description->focusable;
    node->interactive = description->interactive;
    max_width = node->max_width;
    max_height = node->max_height;
    if (node->min_width > max_width || node->min_height > max_height) return REAPER_UI_INVALID_ARGUMENT;
    name = description->name;
    if (name == NULL || name[0] == '\0') {
        (void)snprintf(generated_name, sizeof generated_name, "node-%u", node->id);
        name = generated_name;
    }
    if (!copy_bounded(node->name, sizeof node->name, name) ||
        !copy_bounded(node->text, sizeof node->text, description->text) ||
        !copy_bounded(node->accessible_name, sizeof node->accessible_name, description->accessible_name) ||
        !copy_bounded(node->asset_key, sizeof node->asset_key, description->asset_key)) return REAPER_UI_INVALID_ARGUMENT;
    if (scene->nodes[parent_index].last_child == SIZE_MAX) scene->nodes[parent_index].first_child = scene->count;
    else scene->nodes[scene->nodes[parent_index].last_child].next_sibling = scene->count;
    scene->nodes[parent_index].last_child = scene->count;
    *out_id = node->id;
    ++scene->count;
    damage_set_full(scene);
    return REAPER_UI_OK;
}

ReaperUiResult reaper_ui_scene_get_node(const ReaperUiScene *scene, uint32_t node_id,
                                        ReaperUiNodeInfo *out_node) {
    size_t index;
    if (scene == NULL || out_node == NULL) return REAPER_UI_INVALID_ARGUMENT;
    index = index_for_id(scene, node_id);
    if (index == SIZE_MAX) return REAPER_UI_NODE_NOT_FOUND;
    copy_node_info(&scene->nodes[index], out_node);
    return REAPER_UI_OK;
}

ReaperUiResult reaper_ui_scene_set_text(ReaperUiScene *scene, uint32_t node_id, const char *text) {
    size_t index;
    if (scene == NULL || text == NULL) return REAPER_UI_INVALID_ARGUMENT;
    index = index_for_id(scene, node_id);
    if (index == SIZE_MAX) return REAPER_UI_NODE_NOT_FOUND;
    if (strcmp(scene->nodes[index].text, text) == 0) return REAPER_UI_OK;
    if (!copy_bounded(scene->nodes[index].text, sizeof scene->nodes[index].text, text)) return REAPER_UI_CAPACITY_EXCEEDED;
    if (scene->nodes[index].bounds.width <= 0.0 || scene->nodes[index].bounds.height <= 0.0)
        damage_set_full(scene);
    else
        damage_add_rect(scene, &scene->nodes[index].bounds);
    return REAPER_UI_OK;
}

ReaperUiResult reaper_ui_scene_set_visible(ReaperUiScene *scene, uint32_t node_id, int visible) {
    size_t index;
    if (scene == NULL || !valid_boolean(visible)) return REAPER_UI_INVALID_ARGUMENT;
    index = index_for_id(scene, node_id);
    if (index == SIZE_MAX) return REAPER_UI_NODE_NOT_FOUND;
    if (scene->nodes[index].visible == visible) return REAPER_UI_OK;
    {
        size_t before = scene->damage_count;
        damage_add_subtree(scene, index, 0u);
        if (!scene->damage_full && before == 0u && scene->damage_count == 0u)
            damage_set_full(scene);
    }
    scene->nodes[index].visible = visible;
    {
        size_t before = scene->damage_count;
        damage_add_subtree(scene, index, 0u);
        if (!scene->damage_full && before == 0u && scene->damage_count == 0u)
            damage_set_full(scene);
    }
    return REAPER_UI_OK;
}

ReaperUiResult reaper_ui_scene_set_enabled(ReaperUiScene *scene, uint32_t node_id, int enabled) {
    size_t index;
    if (scene == NULL || !valid_boolean(enabled)) return REAPER_UI_INVALID_ARGUMENT;
    index = index_for_id(scene, node_id);
    if (index == SIZE_MAX) return REAPER_UI_NODE_NOT_FOUND;
    if (scene->nodes[index].enabled == enabled) return REAPER_UI_OK;
    if (scene->nodes[index].bounds.width <= 0.0 || scene->nodes[index].bounds.height <= 0.0)
        damage_set_full(scene);
    else
        damage_add_rect(scene, &scene->nodes[index].bounds);
    scene->nodes[index].enabled = enabled;
    return REAPER_UI_OK;
}

ReaperUiResult reaper_ui_scene_layout(ReaperUiScene *scene, double width, double height) {
    size_t parent_index;
    if (scene == NULL || !finite_between(width, 1.0, REAPER_UI_RUNTIME_GEOMETRY_MAX) ||
        !finite_between(height, 1.0, REAPER_UI_RUNTIME_GEOMETRY_MAX)) return REAPER_UI_INVALID_ARGUMENT;
    scene->width = width;
    scene->height = height;
    scene->nodes[0].bounds = (ReaperUiRect){0.0, 0.0, width, height};

    for (parent_index = 0u; parent_index < scene->count; ++parent_index) {
        ReaperUiNode *parent = &scene->nodes[parent_index];
        size_t count = child_count(scene, parent_index);
        size_t child_index;
        double content_width = parent->bounds.width - parent->padding * 2.0;
        double content_height = parent->bounds.height - parent->padding * 2.0;
        if (content_width < 0.0) content_width = 0.0;
        if (content_height < 0.0) content_height = 0.0;
        if (count == 0u) continue;

        if (parent->layout == REAPER_UI_LAYOUT_ROW || parent->layout == REAPER_UI_LAYOUT_COLUMN) {
            int horizontal = parent->layout == REAPER_UI_LAYOUT_ROW;
            double available_main = horizontal ? content_width : content_height;
            double spacing = parent->gap * (double)(count - 1u);
            double fixed_main = 0.0;
            double total_grow = 0.0;
            double remaining;
            size_t child = parent->first_child;
            if (spacing > available_main) spacing = available_main;
            available_main -= spacing;
            while (child != SIZE_MAX) {
                const ReaperUiNode *item = &scene->nodes[child];
                double preferred = horizontal ? item->width : item->height;
                double minimum = horizontal ? item->min_width : item->min_height;
                fixed_main += preferred > 0.0 ? preferred : minimum;
                if (item->grow > 0.0) total_grow += item->grow;
                child = item->next_sibling;
            }
            remaining = available_main - fixed_main;
            if (remaining < 0.0) remaining = 0.0;
            child_index = parent->first_child;
            {
                double cursor = horizontal ? parent->bounds.x + parent->padding : parent->bounds.y + parent->padding;
                while (child_index != SIZE_MAX) {
                    ReaperUiNode *item = &scene->nodes[child_index];
                    double preferred_main = horizontal ? item->width : item->height;
                    double minimum_main = horizontal ? item->min_width : item->min_height;
                    double maximum_main = horizontal ? item->max_width : item->max_height;
                    double available_cross = horizontal ? content_height : content_width;
                    double preferred_cross = horizontal ? item->height : item->width;
                    double minimum_cross = horizontal ? item->min_height : item->min_width;
                    double maximum_cross = horizontal ? item->max_height : item->max_width;
                    double main_size;
                    double cross_size;
                    double preferred = preferred_main > 0.0 ? preferred_main : minimum_main;
                    double consumed = horizontal ? cursor - (parent->bounds.x + parent->padding)
                                                  : cursor - (parent->bounds.y + parent->padding);
                    double available_for_item = available_main - consumed;
                    if (available_for_item < 0.0) available_for_item = 0.0;
                    if (total_grow > 0.0 && item->grow > 0.0) preferred += remaining * (item->grow / total_grow);
                    main_size = clamp_dimension(preferred, minimum_main, maximum_main, available_for_item);
                    if (preferred_cross == 0.0) preferred_cross = available_cross;
                    cross_size = clamp_dimension(preferred_cross, minimum_cross, maximum_cross, available_cross);
                    if (horizontal) {
                        item->bounds.x = cursor;
                        item->bounds.y = parent->bounds.y + parent->padding;
                        item->bounds.width = main_size;
                        item->bounds.height = cross_size;
                    } else {
                        item->bounds.x = parent->bounds.x + parent->padding;
                        item->bounds.y = cursor;
                        item->bounds.width = cross_size;
                        item->bounds.height = main_size;
                    }
                    cursor += main_size + parent->gap;
                    child_index = item->next_sibling;
                }
            }
        } else if (parent->layout == REAPER_UI_LAYOUT_GRID) {
            uint32_t columns = parent->grid_columns == 0u ? 1u : parent->grid_columns;
            double spacing = parent->gap * (double)(columns - 1u);
            double cell_width;
            size_t row_count = (count + (size_t)columns - 1u) / (size_t)columns;
            size_t ordinal = 0u;
            size_t row;
            double row_heights[REAPER_UI_RUNTIME_MAX_NODES] = {0.0};
            double row_y = parent->bounds.y + parent->padding;
            if (spacing > content_width) spacing = content_width;
            cell_width = (content_width - spacing) / (double)columns;
            child_index = parent->first_child;
            while (child_index != SIZE_MAX) {
                ReaperUiNode *item = &scene->nodes[child_index];
                double preferred_height = item->height > 0.0 ? item->height : 64.0;
                item->bounds.height = clamp_dimension(preferred_height, item->min_height, item->max_height, REAPER_UI_RUNTIME_GEOMETRY_MAX);
                if (item->bounds.height > row_heights[ordinal / (size_t)columns])
                    row_heights[ordinal / (size_t)columns] = item->bounds.height;
                ++ordinal;
                child_index = item->next_sibling;
            }
            child_index = parent->first_child;
            ordinal = 0u;
            for (row = 0u; row < row_count; ++row) {
                row_y += row == 0u ? 0.0 : row_heights[row - 1u] + parent->gap;
                while (child_index != SIZE_MAX && ordinal / (size_t)columns == row) {
                    ReaperUiNode *item = &scene->nodes[child_index];
                    size_t column = ordinal % (size_t)columns;
                    double preferred_width = item->width > 0.0 ? item->width : cell_width;
                    item->bounds.x = parent->bounds.x + parent->padding + (double)column * (cell_width + parent->gap);
                    item->bounds.y = row_y;
                    item->bounds.width = clamp_dimension(preferred_width, item->min_width, item->max_width, cell_width);
                    ++ordinal;
                    child_index = item->next_sibling;
                }
            }
        } else {
            child_index = parent->first_child;
            while (child_index != SIZE_MAX) {
                ReaperUiNode *item = &scene->nodes[child_index];
                double available_width = content_width - item->x;
                double available_height = content_height - item->y;
                double preferred_width = item->width > 0.0 ? item->width : available_width;
                double preferred_height = item->height > 0.0 ? item->height : available_height;
                if (available_width < 0.0) available_width = 0.0;
                if (available_height < 0.0) available_height = 0.0;
                item->bounds.x = parent->bounds.x + parent->padding + item->x;
                item->bounds.y = parent->bounds.y + parent->padding + item->y;
                item->bounds.width = clamp_dimension(preferred_width, item->min_width, item->max_width, available_width);
                item->bounds.height = clamp_dimension(preferred_height, item->min_height, item->max_height, available_height);
                child_index = item->next_sibling;
            }
        }
    }
    damage_set_full(scene);
    return REAPER_UI_OK;
}

ReaperUiResult reaper_ui_scene_set_device_scale(ReaperUiScene *scene, double scale_x, double scale_y) {
    if (scene == NULL ||
        !finite_between(scale_x, REAPER_UI_RUNTIME_MIN_DEVICE_SCALE, REAPER_UI_RUNTIME_MAX_DEVICE_SCALE) ||
        !finite_between(scale_y, REAPER_UI_RUNTIME_MIN_DEVICE_SCALE, REAPER_UI_RUNTIME_MAX_DEVICE_SCALE))
        return REAPER_UI_INVALID_ARGUMENT;
    if (scene->scale_x != scale_x || scene->scale_y != scale_y) {
        scene->scale_x = scale_x;
        scene->scale_y = scale_y;
        damage_set_full(scene);
    }
    return REAPER_UI_OK;
}

ReaperUiResult reaper_ui_scene_get_device_scale(const ReaperUiScene *scene,
                                                 double *scale_x, double *scale_y) {
    if (scene == NULL || scale_x == NULL || scale_y == NULL) return REAPER_UI_INVALID_ARGUMENT;
    *scale_x = scene->scale_x;
    *scale_y = scene->scale_y;
    return REAPER_UI_OK;
}

ReaperUiResult reaper_ui_scene_logical_to_device(const ReaperUiScene *scene,
                                                  const ReaperUiRect *logical_rect,
                                                  ReaperUiDeviceRect *out_device) {
    double left;
    double top;
    double right;
    double bottom;
    double width;
    double height;
    if (scene == NULL || logical_rect == NULL || out_device == NULL ||
        !finite_between(logical_rect->x, -REAPER_UI_RUNTIME_GEOMETRY_MAX, REAPER_UI_RUNTIME_GEOMETRY_MAX) ||
        !finite_between(logical_rect->y, -REAPER_UI_RUNTIME_GEOMETRY_MAX, REAPER_UI_RUNTIME_GEOMETRY_MAX) ||
        !finite_between(logical_rect->width, 0.0, REAPER_UI_RUNTIME_GEOMETRY_MAX) ||
        !finite_between(logical_rect->height, 0.0, REAPER_UI_RUNTIME_GEOMETRY_MAX))
        return REAPER_UI_INVALID_ARGUMENT;

    left = floor(logical_rect->x * scene->scale_x);
    top = floor(logical_rect->y * scene->scale_y);
    right = ceil((logical_rect->x + logical_rect->width) * scene->scale_x);
    bottom = ceil((logical_rect->y + logical_rect->height) * scene->scale_y);
    width = right - left;
    height = bottom - top;
    if (!isfinite(left) || !isfinite(top) || !isfinite(right) || !isfinite(bottom) ||
        left < (double)INT32_MIN || left > (double)INT32_MAX ||
        top < (double)INT32_MIN || top > (double)INT32_MAX ||
        width < 0.0 || width > (double)INT32_MAX ||
        height < 0.0 || height > (double)INT32_MAX ||
        right > (double)INT32_MAX || bottom > (double)INT32_MAX ||
        right < (double)INT32_MIN || bottom < (double)INT32_MIN)
        return REAPER_UI_INVALID_ARGUMENT;

    out_device->x = (int32_t)left;
    out_device->y = (int32_t)top;
    out_device->width = (int32_t)width;
    out_device->height = (int32_t)height;
    return REAPER_UI_OK;
}

size_t reaper_ui_scene_damage_count(const ReaperUiScene *scene) {
    return scene == NULL ? 0u : scene->damage_count;
}

ReaperUiResult reaper_ui_scene_damage_at(const ReaperUiScene *scene, size_t index,
                                          ReaperUiRect *out_rect) {
    if (scene == NULL || out_rect == NULL || index >= scene->damage_count)
        return REAPER_UI_INVALID_ARGUMENT;
    *out_rect = scene->damage[index];
    return REAPER_UI_OK;
}

ReaperUiResult reaper_ui_scene_damage_is_full(const ReaperUiScene *scene, int *out_full) {
    if (scene == NULL || out_full == NULL) return REAPER_UI_INVALID_ARGUMENT;
    *out_full = scene->damage_full;
    return REAPER_UI_OK;
}

ReaperUiResult reaper_ui_scene_damage_clear(ReaperUiScene *scene) {
    if (scene == NULL) return REAPER_UI_INVALID_ARGUMENT;
    scene->damage_count = 0u;
    scene->damage_full = 0;
    return REAPER_UI_OK;
}

ReaperUiResult reaper_ui_scene_validate_accessibility(const ReaperUiScene *scene) {
    size_t index;
    if (scene == NULL || scene->count == 0u) return REAPER_UI_INVALID_ARGUMENT;
    for (index = 1u; index < scene->count; ++index) {
        const ReaperUiNode *node = &scene->nodes[index];
        if ((node->interactive || node->focusable) &&
            (node->role == REAPER_UI_ROLE_GENERIC || node->accessible_name[0] == '\0' || !node->focusable))
            return REAPER_UI_ACCESSIBILITY_ERROR;
    }
    return REAPER_UI_OK;
}

size_t reaper_ui_scene_accessibility_count(const ReaperUiScene *scene) {
    size_t index;
    size_t count = 0u;
    if (scene == NULL) return 0u;
    for (index = 0u; index < scene->count; ++index) {
        const ReaperUiNode *node = &scene->nodes[index];
        if (ancestor_visible(scene, index) &&
            (node->interactive || node->focusable || node->role != REAPER_UI_ROLE_GENERIC)) ++count;
    }
    return count;
}

ReaperUiResult reaper_ui_scene_accessibility_at(const ReaperUiScene *scene, size_t requested_index,
                                                 ReaperUiNodeInfo *out_node) {
    size_t index;
    size_t current = 0u;
    if (scene == NULL || out_node == NULL) return REAPER_UI_INVALID_ARGUMENT;
    for (index = 0u; index < scene->count; ++index) {
        const ReaperUiNode *node = &scene->nodes[index];
        if (ancestor_visible(scene, index) &&
            (node->interactive || node->focusable || node->role != REAPER_UI_ROLE_GENERIC)) {
            if (current == requested_index) {
                copy_node_info(node, out_node);
                return REAPER_UI_OK;
            }
            ++current;
        }
    }
    return REAPER_UI_NODE_NOT_FOUND;
}

ReaperUiResult reaper_ui_scene_hit_test(const ReaperUiScene *scene, double x, double y,
                                        uint32_t *out_node_id) {
    size_t current;
    uint32_t hit = 0u;
    if (scene == NULL || out_node_id == NULL ||
        !finite_between(x, -REAPER_UI_RUNTIME_GEOMETRY_MAX, REAPER_UI_RUNTIME_GEOMETRY_MAX) ||
        !finite_between(y, -REAPER_UI_RUNTIME_GEOMETRY_MAX, REAPER_UI_RUNTIME_GEOMETRY_MAX))
        return REAPER_UI_INVALID_ARGUMENT;

    /* Walk the same depth-first paint order as render_node. The last painted
       matching interactive node is the one visually on top, even when a
       child was attached after a later-created sibling. */
    current = 0u;
    for (;;) {
        const ReaperUiNode *node = &scene->nodes[current];
        double right = node->bounds.x + node->bounds.width;
        double bottom = node->bounds.y + node->bounds.height;
        if (current != 0u && node->interactive && node->enabled && ancestor_visible(scene, current) &&
            x >= node->bounds.x && x < right && y >= node->bounds.y && y < bottom)
            hit = node->id;

        if (node->first_child != SIZE_MAX) {
            current = node->first_child;
            continue;
        }
        while (current != 0u && scene->nodes[current].next_sibling == SIZE_MAX)
            current = scene->nodes[current].parent_index;
        if (current == 0u) break;
        current = scene->nodes[current].next_sibling;
    }
    *out_node_id = hit;
    return REAPER_UI_OK;
}

ReaperUiResult reaper_ui_scene_focus_next(const ReaperUiScene *scene, uint32_t current_id,
                                          int backwards, uint32_t *out_node_id) {
    size_t current_index;
    size_t step;
    if (scene == NULL || out_node_id == NULL || !valid_boolean(backwards)) return REAPER_UI_INVALID_ARGUMENT;
    if (scene->count <= 1u) {
        *out_node_id = 0u;
        return REAPER_UI_OK;
    }
    if (current_id == 0u) current_index = backwards ? 1u : scene->count - 1u;
    else {
        current_index = index_for_id(scene, current_id);
        if (current_index == SIZE_MAX) return REAPER_UI_NODE_NOT_FOUND;
    }
    for (step = 1u; step < scene->count; ++step) {
        size_t candidate;
        if (backwards) candidate = (current_index + scene->count - (step % scene->count)) % scene->count;
        else candidate = (current_index + step) % scene->count;
        if (candidate == 0u) continue;
        if (scene->nodes[candidate].focusable && scene->nodes[candidate].enabled &&
            ancestor_visible(scene, candidate)) {
            *out_node_id = scene->nodes[candidate].id;
            return REAPER_UI_OK;
        }
    }
    *out_node_id = 0u;
    return REAPER_UI_OK;
}

static ReaperUiColor rgb(uint8_t r, uint8_t g, uint8_t b) {
    ReaperUiColor color = {r, g, b, 255u};
    return color;
}

ReaperUiResult reaper_ui_theme_get(ReaperUiThemeMode mode, ReaperUiTheme *out_theme) {
    if (out_theme == NULL || (mode != REAPER_UI_THEME_DARK && mode != REAPER_UI_THEME_LIGHT))
        return REAPER_UI_INVALID_ARGUMENT;
    if (mode == REAPER_UI_THEME_DARK) {
        out_theme->page = rgb(5u, 5u, 5u);
        out_theme->surface = rgb(20u, 20u, 20u);
        out_theme->elevated = rgb(31u, 31u, 31u);
        out_theme->text = rgb(255u, 255u, 255u);
        out_theme->secondary_text = rgb(245u, 238u, 214u);
        out_theme->muted_text = rgb(163u, 163u, 163u);
        out_theme->border = rgb(74u, 74u, 74u);
        out_theme->accent = rgb(255u, 230u, 0u);
        out_theme->accent_hover = rgb(224u, 159u, 0u);
        out_theme->selection = rgb(59u, 48u, 0u);
    } else {
        out_theme->page = rgb(252u, 251u, 247u);
        out_theme->surface = rgb(255u, 255u, 255u);
        out_theme->elevated = rgb(242u, 242u, 240u);
        out_theme->text = rgb(5u, 5u, 5u);
        out_theme->secondary_text = rgb(74u, 74u, 74u);
        out_theme->muted_text = rgb(115u, 115u, 115u);
        out_theme->border = rgb(212u, 212u, 212u);
        out_theme->accent = rgb(255u, 230u, 0u);
        out_theme->accent_hover = rgb(255u, 196u, 0u);
        out_theme->selection = rgb(255u, 249u, 176u);
    }
    out_theme->danger = rgb(180u, 35u, 24u);
    out_theme->success = rgb(19u, 117u, 71u);
    out_theme->info = rgb(23u, 78u, 166u);
    return REAPER_UI_OK;
}

static int render_node(const ReaperUiScene *scene, size_t index, const ReaperUiRenderer *renderer,
                       size_t depth) {
    const ReaperUiNode *node = &scene->nodes[index];
    size_t child;
    if (depth > REAPER_UI_RUNTIME_MAX_DEPTH) return 0;
    if (!ancestor_visible(scene, index)) return 1;
    if (node->visible && node->style.opacity > 0.0) {
        int status = 0;
        switch (node->kind) {
            case REAPER_UI_NODE_CONTAINER:
                if (node->style.fill.a != 0u || node->style.stroke.a != 0u) {
                    if (renderer->draw_rect == NULL) return 0;
                    status = renderer->draw_rect(renderer->context, &node->bounds, &node->style);
                }
                break;
            case REAPER_UI_NODE_RECT:
            case REAPER_UI_NODE_ROUNDED_RECT:
                if (renderer->draw_rect == NULL) return 0;
                status = renderer->draw_rect(renderer->context, &node->bounds, &node->style);
                break;
            case REAPER_UI_NODE_ELLIPSE:
                if (renderer->draw_ellipse == NULL) return 0;
                status = renderer->draw_ellipse(renderer->context, &node->bounds, &node->style);
                break;
            case REAPER_UI_NODE_LINE:
                if (renderer->draw_line == NULL) return 0;
                status = renderer->draw_line(renderer->context, &node->bounds, &node->style);
                break;
            case REAPER_UI_NODE_TEXT:
                if (renderer->draw_text == NULL) return 0;
                status = renderer->draw_text(renderer->context, &node->bounds, &node->style, node->text);
                break;
            case REAPER_UI_NODE_IMAGE:
                if (renderer->draw_image == NULL) return 0;
                status = renderer->draw_image(renderer->context, &node->bounds, &node->style, node->asset_key);
                break;
            default:
                return 0;
        }
        if (status != 0) return 0;
    }
    child = node->first_child;
    while (child != SIZE_MAX) {
        if (!render_node(scene, child, renderer, depth + 1u)) return 0;
        child = scene->nodes[child].next_sibling;
    }
    return 1;
}


static int rect_intersects(const ReaperUiRect *first, const ReaperUiRect *second) {
    return first->x < second->x + second->width &&
           first->x + first->width > second->x &&
           first->y < second->y + second->height &&
           first->y + first->height > second->y;
}

static int render_node_region(const ReaperUiScene *scene, size_t index,
                              const ReaperUiRenderer *renderer,
                              const ReaperUiRect *clip, size_t depth) {
    const ReaperUiNode *node = &scene->nodes[index];
    size_t child;
    if (depth > REAPER_UI_RUNTIME_MAX_DEPTH) return 0;
    if (!ancestor_visible(scene, index)) return 1;
    if (node->visible && node->style.opacity > 0.0 &&
        rect_intersects(&node->bounds, clip)) {
        int status = 0;
        switch (node->kind) {
            case REAPER_UI_NODE_CONTAINER:
                if (node->style.fill.a != 0u || node->style.stroke.a != 0u) {
                    if (renderer->draw_rect == NULL) return 0;
                    status = renderer->draw_rect(renderer->context, &node->bounds, &node->style);
                }
                break;
            case REAPER_UI_NODE_RECT:
            case REAPER_UI_NODE_ROUNDED_RECT:
                if (renderer->draw_rect == NULL) return 0;
                status = renderer->draw_rect(renderer->context, &node->bounds, &node->style);
                break;
            case REAPER_UI_NODE_ELLIPSE:
                if (renderer->draw_ellipse == NULL) return 0;
                status = renderer->draw_ellipse(renderer->context, &node->bounds, &node->style);
                break;
            case REAPER_UI_NODE_LINE:
                if (renderer->draw_line == NULL) return 0;
                status = renderer->draw_line(renderer->context, &node->bounds, &node->style);
                break;
            case REAPER_UI_NODE_TEXT:
                if (renderer->draw_text == NULL) return 0;
                status = renderer->draw_text(renderer->context, &node->bounds, &node->style, node->text);
                break;
            case REAPER_UI_NODE_IMAGE:
                if (renderer->draw_image == NULL) return 0;
                status = renderer->draw_image(renderer->context, &node->bounds, &node->style, node->asset_key);
                break;
            default:
                return 0;
        }
        if (status != 0) return 0;
    }
    /* A child may extend beyond its parent; never prune the subtree solely
       because the parent bounds miss this damage region. */
    child = node->first_child;
    while (child != SIZE_MAX) {
        if (!render_node_region(scene, child, renderer, clip, depth + 1u)) return 0;
        child = scene->nodes[child].next_sibling;
    }
    return 1;
}

ReaperUiResult reaper_ui_scene_render_partial(ReaperUiScene *scene,
                                               const ReaperUiPartialRenderer *partial) {
    const ReaperUiRenderer *renderer;
    size_t index;
    int frame_started = 0;
    int failed = 0;
    if (scene == NULL || partial == NULL ||
        partial->abi_version != REAPER_UI_PARTIAL_RENDERER_ABI_V1 ||
        partial->renderer.abi_version != REAPER_UI_RUNTIME_ABI_V1 ||
        partial->renderer.begin == NULL || partial->renderer.end == NULL ||
        partial->clear_region == NULL || partial->push_clip == NULL || partial->pop_clip == NULL)
        return REAPER_UI_INVALID_ARGUMENT;
    if (scene->damage_count == 0u) return REAPER_UI_OK;
    renderer = &partial->renderer;
    if (renderer->begin(renderer->context, scene->width, scene->height) != 0)
        return REAPER_UI_RENDERER_ERROR;
    frame_started = 1;

    for (index = 0u; index < scene->damage_count; ++index) {
        const ReaperUiRect *region = &scene->damage[index];
        int clip_started = 0;
        if (partial->clear_region(renderer->context, region) != 0) {
            failed = 1;
            break;
        }
        if (partial->push_clip(renderer->context, region) != 0) {
            failed = 1;
            break;
        }
        clip_started = 1;
        if (!render_node_region(scene, 0u, renderer, region, 0u)) failed = 1;
        if (clip_started && partial->pop_clip(renderer->context) != 0) failed = 1;
        if (failed) break;
    }

    if (frame_started && renderer->end(renderer->context) != 0) failed = 1;
    if (failed) return REAPER_UI_RENDERER_ERROR;
    return reaper_ui_scene_damage_clear(scene);
}

ReaperUiResult reaper_ui_scene_render(const ReaperUiScene *scene, const ReaperUiRenderer *renderer) {
    if (scene == NULL || renderer == NULL || renderer->abi_version != REAPER_UI_RUNTIME_ABI_V1 ||
        renderer->begin == NULL || renderer->end == NULL) return REAPER_UI_INVALID_ARGUMENT;
    if (renderer->begin(renderer->context, scene->width, scene->height) != 0) return REAPER_UI_RENDERER_ERROR;
    if (!render_node(scene, 0u, renderer, 0u)) {
        (void)renderer->end(renderer->context);
        return REAPER_UI_RENDERER_ERROR;
    }
    if (renderer->end(renderer->context) != 0) return REAPER_UI_RENDERER_ERROR;
    return REAPER_UI_OK;
}

typedef struct {
    char *buffer;
    size_t capacity;
    size_t length;
    ReaperUiResult error;
} SvgContext;

static int svg_append(SvgContext *svg, const char *format, ...) {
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

static int svg_escape(SvgContext *svg, const char *value) {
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
            if (!svg_append(svg, "%s", replacement)) return 0;
        } else if (*cursor < 0x20u && *cursor != '\n' && *cursor != '\r' && *cursor != '\t') {
            if (!svg_append(svg, "&#xFFFD;")) return 0;
        } else {
            if (!svg_append(svg, "%c", (int)*cursor)) return 0;
        }
        ++cursor;
    }
    return 1;
}

static int svg_color(SvgContext *svg, const char *property, ReaperUiColor color, double opacity) {
    if (color.a == 0u) return svg_append(svg, "%s=\"none\"", property);
    return svg_append(svg, "%s=\"#%02x%02x%02x\" %s-opacity=\"%.3f\"",
                      property, (unsigned int)color.r, (unsigned int)color.g,
                      (unsigned int)color.b, property, ((double)color.a / 255.0) * opacity);
}

static int svg_style(SvgContext *svg, const ReaperUiStyle *style) {
    if (!svg_color(svg, "fill", style->fill, style->opacity)) return 0;
    if (!svg_append(svg, " ")) return 0;
    if (!svg_color(svg, "stroke", style->stroke, style->opacity)) return 0;
    if (style->stroke.a != 0u) {
        if (!svg_append(svg, " stroke-width=\"%.3f\"", style->stroke_width > 0.0 ? style->stroke_width : 1.0)) return 0;
    }
    return 1;
}

static int svg_begin(void *context, double width, double height) {
    SvgContext *svg = (SvgContext *)context;
    return svg_append(svg, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%.3f\" height=\"%.3f\" viewBox=\"0 0 %.3f %.3f\">",
                      width, height, width, height) ? 0 : 1;
}

static int svg_rect(void *context, const ReaperUiRect *bounds, const ReaperUiStyle *style) {
    SvgContext *svg = (SvgContext *)context;
    double radius = style->corner_radius;
    if (radius < 0.0) radius = 0.0;
    if (radius > bounds->width / 2.0) radius = bounds->width / 2.0;
    if (radius > bounds->height / 2.0) radius = bounds->height / 2.0;
    if (!svg_append(svg, "<rect x=\"%.3f\" y=\"%.3f\" width=\"%.3f\" height=\"%.3f\" rx=\"%.3f\" ",
                    bounds->x, bounds->y, bounds->width, bounds->height, radius)) return 1;
    if (!svg_style(svg, style)) return 1;
    return svg_append(svg, "/>\n") ? 0 : 1;
}

static int svg_ellipse(void *context, const ReaperUiRect *bounds, const ReaperUiStyle *style) {
    SvgContext *svg = (SvgContext *)context;
    if (!svg_append(svg, "<ellipse cx=\"%.3f\" cy=\"%.3f\" rx=\"%.3f\" ry=\"%.3f\" ",
                    bounds->x + bounds->width / 2.0, bounds->y + bounds->height / 2.0,
                    bounds->width / 2.0, bounds->height / 2.0)) return 1;
    if (!svg_style(svg, style)) return 1;
    return svg_append(svg, "/>\n") ? 0 : 1;
}

static int svg_line(void *context, const ReaperUiRect *bounds, const ReaperUiStyle *style) {
    SvgContext *svg = (SvgContext *)context;
    if (!svg_append(svg, "<line x1=\"%.3f\" y1=\"%.3f\" x2=\"%.3f\" y2=\"%.3f\" ",
                    bounds->x, bounds->y, bounds->x + bounds->width, bounds->y + bounds->height)) return 1;
    if (!svg_color(svg, "stroke", style->stroke, style->opacity)) return 1;
    return svg_append(svg, " stroke-width=\"%.3f\"/>\n", style->stroke_width > 0.0 ? style->stroke_width : 1.0) ? 0 : 1;
}

static int svg_text(void *context, const ReaperUiRect *bounds, const ReaperUiStyle *style,
                    const char *text) {
    SvgContext *svg = (SvgContext *)context;
    const char *anchor = "start";
    if (style->text_align == REAPER_UI_ALIGN_CENTER) anchor = "middle";
    else if (style->text_align == REAPER_UI_ALIGN_END) anchor = "end";
    if (!svg_append(svg, "<text x=\"%.3f\" y=\"%.3f\" font-family=\"system-ui, sans-serif\" font-size=\"%.3f\" font-weight=\"%u\" text-anchor=\"%s\" ",
                    style->text_align == REAPER_UI_ALIGN_START ? bounds->x :
                    style->text_align == REAPER_UI_ALIGN_CENTER ? bounds->x + bounds->width / 2.0 : bounds->x + bounds->width,
                    bounds->y + style->font_size, style->font_size,
                    (unsigned int)style->font_weight, anchor)) return 1;
    if (!svg_color(svg, "fill", style->fill, style->opacity)) return 1;
    if (!svg_append(svg, ">")) return 1;
    if (!svg_escape(svg, text)) return 1;
    return svg_append(svg, "</text>\n") ? 0 : 1;
}

static int svg_image(void *context, const ReaperUiRect *bounds, const ReaperUiStyle *style,
                     const char *asset_key) {
    SvgContext *svg = (SvgContext *)context;
    if (!svg_append(svg, "<image x=\"%.3f\" y=\"%.3f\" width=\"%.3f\" height=\"%.3f\" preserveAspectRatio=\"xMidYMid meet\" href=\"",
                    bounds->x, bounds->y, bounds->width, bounds->height)) return 1;
    if (!svg_escape(svg, asset_key)) return 1;
    if (!svg_append(svg, "\" opacity=\"%.3f\"/>\n", style->opacity)) return 1;
    return 0;
}

static int svg_end(void *context) {
    SvgContext *svg = (SvgContext *)context;
    return svg_append(svg, "</svg>") ? 0 : 1;
}

ReaperUiResult reaper_ui_scene_render_svg(const ReaperUiScene *scene, char *buffer,
                                          size_t buffer_capacity, size_t *out_bytes) {
    SvgContext svg;
    ReaperUiRenderer renderer;
    ReaperUiResult result;
    if (scene == NULL || buffer == NULL || buffer_capacity == 0u || out_bytes == NULL)
        return REAPER_UI_INVALID_ARGUMENT;
    buffer[0] = '\0';
    svg.buffer = buffer;
    svg.capacity = buffer_capacity;
    svg.length = 0u;
    svg.error = REAPER_UI_OK;
    renderer.abi_version = REAPER_UI_RUNTIME_ABI_V1;
    renderer.context = &svg;
    renderer.begin = svg_begin;
    renderer.draw_rect = svg_rect;
    renderer.draw_ellipse = svg_ellipse;
    renderer.draw_line = svg_line;
    renderer.draw_text = svg_text;
    renderer.draw_image = svg_image;
    renderer.end = svg_end;
    result = reaper_ui_scene_render(scene, &renderer);
    if (result != REAPER_UI_OK) return svg.error != REAPER_UI_OK ? svg.error : result;
    if (svg.length >= buffer_capacity) return REAPER_UI_BUFFER_TOO_SMALL;
    buffer[svg.length] = '\0';
    *out_bytes = svg.length;
    return REAPER_UI_OK;
}

const char *reaper_ui_result_name(ReaperUiResult result) {
    switch (result) {
        case REAPER_UI_OK: return "ok";
        case REAPER_UI_INVALID_ARGUMENT: return "invalid_argument";
        case REAPER_UI_CAPACITY_EXCEEDED: return "capacity_exceeded";
        case REAPER_UI_NODE_NOT_FOUND: return "node_not_found";
        case REAPER_UI_INVALID_TREE: return "invalid_tree";
        case REAPER_UI_ACCESSIBILITY_ERROR: return "accessibility_error";
        case REAPER_UI_BUFFER_TOO_SMALL: return "buffer_too_small";
        case REAPER_UI_RENDERER_ERROR: return "renderer_error";
        default: return "unknown";
    }
}
