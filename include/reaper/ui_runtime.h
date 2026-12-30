#ifndef REAPER_UI_RUNTIME_H
#define REAPER_UI_RUNTIME_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_UI_RUNTIME_ABI_V1 1u
#define REAPER_UI_RUNTIME_MAX_NODES 4096u
#define REAPER_UI_RUNTIME_MAX_DEPTH 64u
#define REAPER_UI_RUNTIME_ID_BYTES 64u
#define REAPER_UI_RUNTIME_LABEL_BYTES 256u
#define REAPER_UI_RUNTIME_TEXT_BYTES 4096u
#define REAPER_UI_RUNTIME_ASSET_BYTES 256u
#define REAPER_UI_RUNTIME_MAX_DAMAGE_RECTS 64u
#define REAPER_UI_RUNTIME_MIN_DEVICE_SCALE 0.5
#define REAPER_UI_RUNTIME_MAX_DEVICE_SCALE 4.0
#define REAPER_UI_RUNTIME_GEOMETRY_MAX 1000000.0

typedef enum {
    REAPER_UI_OK = 0,
    REAPER_UI_INVALID_ARGUMENT,
    REAPER_UI_CAPACITY_EXCEEDED,
    REAPER_UI_NODE_NOT_FOUND,
    REAPER_UI_INVALID_TREE,
    REAPER_UI_ACCESSIBILITY_ERROR,
    REAPER_UI_BUFFER_TOO_SMALL,
    REAPER_UI_RENDERER_ERROR
} ReaperUiResult;

typedef enum {
    REAPER_UI_NODE_CONTAINER = 0,
    REAPER_UI_NODE_RECT,
    REAPER_UI_NODE_ROUNDED_RECT,
    REAPER_UI_NODE_ELLIPSE,
    REAPER_UI_NODE_LINE,
    REAPER_UI_NODE_TEXT,
    REAPER_UI_NODE_IMAGE
} ReaperUiNodeKind;

typedef enum {
    REAPER_UI_LAYOUT_ABSOLUTE = 0,
    REAPER_UI_LAYOUT_ROW,
    REAPER_UI_LAYOUT_COLUMN,
    REAPER_UI_LAYOUT_GRID
} ReaperUiLayout;

typedef enum {
    REAPER_UI_ROLE_GENERIC = 0,
    REAPER_UI_ROLE_WINDOW,
    REAPER_UI_ROLE_GROUP,
    REAPER_UI_ROLE_HEADING,
    REAPER_UI_ROLE_TEXT,
    REAPER_UI_ROLE_BUTTON,
    REAPER_UI_ROLE_LINK,
    REAPER_UI_ROLE_TEXTBOX,
    REAPER_UI_ROLE_CHECKBOX,
    REAPER_UI_ROLE_IMAGE
} ReaperUiRole;

typedef enum {
    REAPER_UI_THEME_DARK = 0,
    REAPER_UI_THEME_LIGHT
} ReaperUiThemeMode;

typedef enum {
    REAPER_UI_ALIGN_START = 0,
    REAPER_UI_ALIGN_CENTER,
    REAPER_UI_ALIGN_END
} ReaperUiTextAlign;

typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t a;
} ReaperUiColor;

typedef struct {
    ReaperUiColor fill;
    ReaperUiColor stroke;
    double stroke_width;
    double corner_radius;
    double opacity;
    double font_size;
    uint16_t font_weight;
    ReaperUiTextAlign text_align;
} ReaperUiStyle;

typedef struct {
    double x;
    double y;
    double width;
    double height;
} ReaperUiRect;

/* Conservative integer-pixel bounds. Width and height are non-negative. */
typedef struct {
    int32_t x;
    int32_t y;
    int32_t width;
    int32_t height;
} ReaperUiDeviceRect;

typedef struct {
    const char *name;
    const char *text;
    const char *accessible_name;
    const char *asset_key;
    uint32_t parent_id;
    ReaperUiNodeKind kind;
    ReaperUiLayout layout;
    ReaperUiRole role;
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
} ReaperUiNodeDesc;

typedef struct {
    uint32_t id;
    uint32_t parent_id;
    ReaperUiNodeKind kind;
    ReaperUiLayout layout;
    ReaperUiRole role;
    ReaperUiRect bounds;
    ReaperUiStyle style;
    int visible;
    int enabled;
    int focusable;
    int interactive;
    char name[REAPER_UI_RUNTIME_ID_BYTES];
    char text[REAPER_UI_RUNTIME_TEXT_BYTES];
    char accessible_name[REAPER_UI_RUNTIME_LABEL_BYTES];
    char asset_key[REAPER_UI_RUNTIME_ASSET_BYTES];
} ReaperUiNodeInfo;

typedef struct {
    ReaperUiColor page;
    ReaperUiColor surface;
    ReaperUiColor elevated;
    ReaperUiColor text;
    ReaperUiColor secondary_text;
    ReaperUiColor muted_text;
    ReaperUiColor border;
    ReaperUiColor accent;
    ReaperUiColor accent_hover;
    ReaperUiColor selection;
    ReaperUiColor danger;
    ReaperUiColor success;
    ReaperUiColor info;
} ReaperUiTheme;

typedef struct ReaperUiScene ReaperUiScene;
typedef struct ReaperUiDamageList ReaperUiDamageList;

/* A renderer consumes already-laid-out primitives. It never owns application state. */
typedef struct {
    uint32_t abi_version;
    void *context;
    int (*begin)(void *context, double width, double height);
    int (*draw_rect)(void *context, const ReaperUiRect *bounds, const ReaperUiStyle *style);
    int (*draw_ellipse)(void *context, const ReaperUiRect *bounds, const ReaperUiStyle *style);
    int (*draw_line)(void *context, const ReaperUiRect *bounds, const ReaperUiStyle *style);
    int (*draw_text)(void *context, const ReaperUiRect *bounds, const ReaperUiStyle *style, const char *text);
    int (*draw_image)(void *context, const ReaperUiRect *bounds, const ReaperUiStyle *style, const char *asset_key);
    int (*end)(void *context);
} ReaperUiRenderer;

#define REAPER_UI_PARTIAL_RENDERER_ABI_V1 1u

/* Separate ABI: old ReaperUiRenderer callers keep their original layout.
 * clear_region must clear exactly the supplied logical region; push/pop clip
 * constrain subsequent primitive callbacks to that region. */
typedef struct {
    uint32_t abi_version;
    ReaperUiRenderer renderer;
    int (*clear_region)(void *context, const ReaperUiRect *region);
    int (*push_clip)(void *context, const ReaperUiRect *region);
    int (*pop_clip)(void *context);
} ReaperUiPartialRenderer;

/* Creation allocates a bounded scene. Node zero is reserved; root id is always 1. */
ReaperUiResult reaper_ui_scene_create(double width, double height, size_t node_capacity,
                                      ReaperUiScene **out_scene);
void reaper_ui_scene_destroy(ReaperUiScene *scene);
uint32_t reaper_ui_scene_root_id(const ReaperUiScene *scene);
size_t reaper_ui_scene_node_count(const ReaperUiScene *scene);

/* Damage is tracked in logical scene coordinates. Clearing damage acknowledges
 * the frame and resets every node's dirty bit. */
ReaperUiResult reaper_ui_scene_get_damage(
    const ReaperUiScene *scene, ReaperUiDamageList *out_damage);
ReaperUiResult reaper_ui_scene_clear_damage(ReaperUiScene *scene);
ReaperUiResult reaper_ui_scene_node_is_dirty(
    const ReaperUiScene *scene, uint32_t node_id, int *out_dirty);

/* Strings are copied into scene-owned bounded storage. parent_id=0 means the root. */
ReaperUiResult reaper_ui_scene_add_node(ReaperUiScene *scene, const ReaperUiNodeDesc *description,
                                        uint32_t *out_id);
ReaperUiResult reaper_ui_scene_get_node(const ReaperUiScene *scene, uint32_t node_id,
                                        ReaperUiNodeInfo *out_node);
ReaperUiResult reaper_ui_scene_set_text(ReaperUiScene *scene, uint32_t node_id, const char *text);
ReaperUiResult reaper_ui_scene_set_visible(ReaperUiScene *scene, uint32_t node_id, int visible);
ReaperUiResult reaper_ui_scene_set_enabled(ReaperUiScene *scene, uint32_t node_id, int enabled);

/* Layout is deterministic and uses logical pixels. Re-run after viewport/DPI changes. */
ReaperUiResult reaper_ui_scene_layout(ReaperUiScene *scene, double width, double height);

/* Per-window device scale. Scene geometry remains in logical pixels. */
ReaperUiResult reaper_ui_scene_set_device_scale(ReaperUiScene *scene, double scale_x, double scale_y);
ReaperUiResult reaper_ui_scene_get_device_scale(const ReaperUiScene *scene, double *scale_x, double *scale_y);
/* Convert a logical rect to conservative physical bounds: floor origin, ceil far edges. */
ReaperUiResult reaper_ui_scene_logical_to_device(const ReaperUiScene *scene,
                                                  const ReaperUiRect *logical_rect,
                                                  ReaperUiDeviceRect *out_device);

/* Damage is stored in logical pixels, clipped to the scene viewport and coalesced.
 * Queue overflow collapses to one full-viewport region. Rendering remains host-owned. */
size_t reaper_ui_scene_damage_count(const ReaperUiScene *scene);
ReaperUiResult reaper_ui_scene_damage_at(const ReaperUiScene *scene, size_t index,
                                          ReaperUiRect *out_rect);
ReaperUiResult reaper_ui_scene_damage_is_full(const ReaperUiScene *scene, int *out_full);
ReaperUiResult reaper_ui_scene_damage_clear(ReaperUiScene *scene);

ReaperUiResult reaper_ui_scene_validate_accessibility(const ReaperUiScene *scene);
size_t reaper_ui_scene_accessibility_count(const ReaperUiScene *scene);
ReaperUiResult reaper_ui_scene_accessibility_at(const ReaperUiScene *scene, size_t index,
                                                 ReaperUiNodeInfo *out_node);

/* Hit-testing returns the topmost enabled interactive node, or id=0 when none matches. */
ReaperUiResult reaper_ui_scene_hit_test(const ReaperUiScene *scene, double x, double y,
                                        uint32_t *out_node_id);
ReaperUiResult reaper_ui_scene_focus_next(const ReaperUiScene *scene, uint32_t current_id,
                                          int backwards, uint32_t *out_node_id);

/* Theme values follow IVHS Triad 22 semantic roles. */
ReaperUiResult reaper_ui_theme_get(ReaperUiThemeMode mode, ReaperUiTheme *out_theme);

/* Generic backend entry point and a dependency-free SVG reference renderer. */
ReaperUiResult reaper_ui_scene_render(const ReaperUiScene *scene, const ReaperUiRenderer *renderer);
/* Renders only queued damage regions. Dirty regions are retained on any failure. */
ReaperUiResult reaper_ui_scene_render_partial(ReaperUiScene *scene,
                                               const ReaperUiPartialRenderer *renderer);
ReaperUiResult reaper_ui_scene_render_svg(const ReaperUiScene *scene, char *buffer,
                                          size_t buffer_capacity, size_t *out_bytes);
const char *reaper_ui_result_name(ReaperUiResult result);

#ifdef __cplusplus
}
#endif
#endif
