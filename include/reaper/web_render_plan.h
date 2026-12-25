#ifndef REAPER_WEB_RENDER_PLAN_H
#define REAPER_WEB_RENDER_PLAN_H

#include "reaper/web_frontend.h"

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_WEB_RENDER_PLAN_ABI_VERSION 1u
#define REAPER_WEB_PLAN_MAX_NODES 16384u
#define REAPER_WEB_PLAN_MAX_DEPTH 128u
#define REAPER_WEB_PLAN_MAX_PROPERTIES 32u
#define REAPER_WEB_PLAN_MAX_STYLES 32u
#define REAPER_WEB_PLAN_MAX_EVENTS 16u
#define REAPER_WEB_PLAN_MAX_TEXT_BYTES 65535u
#define REAPER_WEB_PLAN_MAX_INSTRUCTIONS 262144u

typedef enum {
    REAPER_WEB_ROLE_SCREEN = 1,
    REAPER_WEB_ROLE_STACK, REAPER_WEB_ROLE_ROW, REAPER_WEB_ROLE_GRID,
    REAPER_WEB_ROLE_TEXT, REAPER_WEB_ROLE_HEADING, REAPER_WEB_ROLE_BUTTON,
    REAPER_WEB_ROLE_INPUT, REAPER_WEB_ROLE_FORM, REAPER_WEB_ROLE_IMAGE,
    REAPER_WEB_ROLE_LINK, REAPER_WEB_ROLE_LIST, REAPER_WEB_ROLE_LIST_ITEM,
    REAPER_WEB_ROLE_CANVAS, REAPER_WEB_ROLE_COMPONENT, REAPER_WEB_ROLE_SLOT,
    REAPER_WEB_ROLE_DIVIDER, REAPER_WEB_ROLE_MODAL, REAPER_WEB_ROLE_MENU,
    REAPER_WEB_ROLE_MENU_ITEM, REAPER_WEB_ROLE_TABLE, REAPER_WEB_ROLE_TABLE_ROW,
    REAPER_WEB_ROLE_TABLE_CELL
} ReaperWebRole;

typedef enum {
    REAPER_WEB_PROPERTY_TEXT = 1,
    REAPER_WEB_PROPERTY_LABEL, REAPER_WEB_PROPERTY_VALUE,
    REAPER_WEB_PROPERTY_PLACEHOLDER, REAPER_WEB_PROPERTY_ALT,
    REAPER_WEB_PROPERTY_URL, REAPER_WEB_PROPERTY_NAME,
    REAPER_WEB_PROPERTY_INPUT_TYPE, REAPER_WEB_PROPERTY_DISABLED,
    REAPER_WEB_PROPERTY_CHECKED, REAPER_WEB_PROPERTY_REQUIRED,
    REAPER_WEB_PROPERTY_MULTIPLE, REAPER_WEB_PROPERTY_SELECTED,
    REAPER_WEB_PROPERTY_VISIBLE, REAPER_WEB_PROPERTY_COMPONENT,
    REAPER_WEB_PROPERTY_ACCESSIBLE_NAME, REAPER_WEB_PROPERTY_ROLE,
    REAPER_WEB_PROPERTY_MIN, REAPER_WEB_PROPERTY_MAX, REAPER_WEB_PROPERTY_STEP,
    REAPER_WEB_PROPERTY_TAB_INDEX, REAPER_WEB_PROPERTY_BUSY,
    REAPER_WEB_PROPERTY_EXPANDED, REAPER_WEB_PROPERTY_PRESSED,
    REAPER_WEB_PROPERTY_TITLE, REAPER_WEB_PROPERTY_READ_ONLY,
    REAPER_WEB_PROPERTY_AUTOFOCUS
} ReaperWebPropertyKey;

typedef enum {
    REAPER_WEB_VALUE_BOOLEAN = 1,
    REAPER_WEB_VALUE_INTEGER, REAPER_WEB_VALUE_NUMBER, REAPER_WEB_VALUE_TEXT
} ReaperWebValueKind;

typedef struct { const char *data; size_t length; } ReaperWebString;

typedef union {
    uint8_t boolean;
    int64_t integer;
    double number;
    ReaperWebString text;
} ReaperWebPropertyValue;

typedef struct {
    uint16_t key;
    uint16_t value_kind;
    ReaperWebPropertyValue value;
} ReaperWebProperty;

typedef enum {
    REAPER_WEB_STYLE_LAYOUT = 1,
    REAPER_WEB_STYLE_DIRECTION, REAPER_WEB_STYLE_ALIGN, REAPER_WEB_STYLE_JUSTIFY,
    REAPER_WEB_STYLE_GAP, REAPER_WEB_STYLE_PADDING, REAPER_WEB_STYLE_WIDTH,
    REAPER_WEB_STYLE_HEIGHT, REAPER_WEB_STYLE_MIN_WIDTH, REAPER_WEB_STYLE_MAX_WIDTH,
    REAPER_WEB_STYLE_SURFACE, REAPER_WEB_STYLE_INK, REAPER_WEB_STYLE_FONT_SCALE,
    REAPER_WEB_STYLE_FONT_WEIGHT, REAPER_WEB_STYLE_CORNER, REAPER_WEB_STYLE_BORDER,
    REAPER_WEB_STYLE_OVERFLOW, REAPER_WEB_STYLE_MOTION, REAPER_WEB_STYLE_OPACITY,
    REAPER_WEB_STYLE_DISPLAY, REAPER_WEB_STYLE_POSITION, REAPER_WEB_STYLE_GRID_COLUMNS,
    REAPER_WEB_STYLE_GRID_ROWS, REAPER_WEB_STYLE_Z_INDEX
} ReaperWebStyleKey;

typedef enum { REAPER_WEB_STYLE_NUMBER = 1, REAPER_WEB_STYLE_TOKEN } ReaperWebStyleValueKind;

typedef enum {
    REAPER_WEB_TOKEN_LAYOUT_FLOW = 1, REAPER_WEB_TOKEN_LAYOUT_BLOCK,
    REAPER_WEB_TOKEN_LAYOUT_FLEX, REAPER_WEB_TOKEN_LAYOUT_GRID,
    REAPER_WEB_TOKEN_DIRECTION_ROW = 10, REAPER_WEB_TOKEN_DIRECTION_COLUMN,
    REAPER_WEB_TOKEN_ALIGN_START = 20, REAPER_WEB_TOKEN_ALIGN_CENTER,
    REAPER_WEB_TOKEN_ALIGN_END, REAPER_WEB_TOKEN_ALIGN_STRETCH,
    REAPER_WEB_TOKEN_ALIGN_BASELINE,
    REAPER_WEB_TOKEN_JUSTIFY_START = 30, REAPER_WEB_TOKEN_JUSTIFY_CENTER,
    REAPER_WEB_TOKEN_JUSTIFY_END, REAPER_WEB_TOKEN_JUSTIFY_SPACE_BETWEEN,
    REAPER_WEB_TOKEN_JUSTIFY_SPACE_AROUND, REAPER_WEB_TOKEN_JUSTIFY_SPACE_EVENLY,
    REAPER_WEB_TOKEN_SURFACE_CANVAS = 40, REAPER_WEB_TOKEN_SURFACE_PANEL,
    REAPER_WEB_TOKEN_SURFACE_RAISED, REAPER_WEB_TOKEN_SURFACE_INSET,
    REAPER_WEB_TOKEN_SURFACE_ACTION_PRIMARY, REAPER_WEB_TOKEN_SURFACE_ACTION_SECONDARY,
    REAPER_WEB_TOKEN_INK_PRIMARY = 60, REAPER_WEB_TOKEN_INK_SECONDARY,
    REAPER_WEB_TOKEN_INK_MUTED, REAPER_WEB_TOKEN_INK_INVERSE,
    REAPER_WEB_TOKEN_INK_ON_ACTION,
    REAPER_WEB_TOKEN_BORDER_NONE = 80, REAPER_WEB_TOKEN_BORDER_SUBTLE,
    REAPER_WEB_TOKEN_BORDER_STRONG, REAPER_WEB_TOKEN_BORDER_FOCUS,
    REAPER_WEB_TOKEN_OVERFLOW_VISIBLE = 100, REAPER_WEB_TOKEN_OVERFLOW_HIDDEN,
    REAPER_WEB_TOKEN_OVERFLOW_CLIP, REAPER_WEB_TOKEN_OVERFLOW_AUTO,
    REAPER_WEB_TOKEN_OVERFLOW_SCROLL,
    REAPER_WEB_TOKEN_MOTION_NONE = 120, REAPER_WEB_TOKEN_MOTION_STANDARD,
    REAPER_WEB_TOKEN_MOTION_EMPHASIZED,
    REAPER_WEB_TOKEN_DISPLAY_BLOCK = 140, REAPER_WEB_TOKEN_DISPLAY_INLINE,
    REAPER_WEB_TOKEN_DISPLAY_FLEX, REAPER_WEB_TOKEN_DISPLAY_GRID,
    REAPER_WEB_TOKEN_DISPLAY_NONE,
    REAPER_WEB_TOKEN_POSITION_STATIC = 160, REAPER_WEB_TOKEN_POSITION_RELATIVE,
    REAPER_WEB_TOKEN_POSITION_ABSOLUTE, REAPER_WEB_TOKEN_POSITION_FIXED,
    REAPER_WEB_TOKEN_POSITION_STICKY
} ReaperWebStyleToken;

typedef union { double number; uint16_t token; } ReaperWebStyleValue;

typedef struct {
    uint16_t key;
    uint16_t value_kind;
    ReaperWebStyleValue value;
} ReaperWebStyle;

typedef struct { uint16_t event_kind; uint32_t handler_id; } ReaperWebHandler;

typedef struct {
    uint32_t node_id;
    uint32_t parent_id;
    uint16_t depth;
    uint16_t role;
    ReaperWebString text;
    const ReaperWebProperty *properties;
    size_t property_count;
    const ReaperWebStyle *styles;
    size_t style_count;
    const ReaperWebHandler *handlers;
    size_t handler_count;
    uint32_t source_file_id;
    uint32_t source_start;
    uint32_t source_end;
} ReaperWebNode;

typedef struct { const ReaperWebNode *nodes; size_t node_count; } ReaperWebDocument;

typedef enum {
    REAPER_WEB_OP_CREATE_NODE = 1,
    REAPER_WEB_OP_SET_TEXT, REAPER_WEB_OP_SET_PROPERTY,
    REAPER_WEB_OP_SET_STYLE, REAPER_WEB_OP_BIND_EVENT,
    REAPER_WEB_OP_APPEND_CHILD
} ReaperWebOpcode;

typedef struct {
    uint16_t opcode;
    uint16_t key;
    uint16_t value_kind;
    uint16_t reserved;
    uint32_t node_id;
    uint32_t related_node_id;
    uint32_t handler_id;
    uint32_t source_file_id;
    uint32_t source_start;
    uint32_t source_end;
    int64_t integer;
    double number;
    const char *text;
    size_t text_length;
} ReaperWebInstruction;

typedef struct { uint32_t abi_version; size_t instruction_count; } ReaperWebRenderPlan;

typedef enum {
    REAPER_WEB_PLAN_OK = 0,
    REAPER_WEB_PLAN_INVALID_ARGUMENT,
    REAPER_WEB_PLAN_NODE_LIMIT,
    REAPER_WEB_PLAN_DEPTH_LIMIT,
    REAPER_WEB_PLAN_SCRATCH_TOO_SMALL,
    REAPER_WEB_PLAN_DUPLICATE_NODE_ID,
    REAPER_WEB_PLAN_INVALID_TREE,
    REAPER_WEB_PLAN_INVALID_ROLE,
    REAPER_WEB_PLAN_INVALID_SOURCE_SPAN,
    REAPER_WEB_PLAN_INVALID_TEXT,
    REAPER_WEB_PLAN_INVALID_PROPERTY,
    REAPER_WEB_PLAN_DUPLICATE_PROPERTY,
    REAPER_WEB_PLAN_UNSAFE_URL,
    REAPER_WEB_PLAN_INVALID_STYLE,
    REAPER_WEB_PLAN_DUPLICATE_STYLE,
    REAPER_WEB_PLAN_INVALID_EVENT,
    REAPER_WEB_PLAN_DUPLICATE_EVENT,
    REAPER_WEB_PLAN_INSTRUCTION_LIMIT,
    REAPER_WEB_PLAN_OUTPUT_TOO_SMALL
} ReaperWebPlanStatus;

typedef struct {
    ReaperWebPlanStatus status;
    size_t node_index;
    uint16_t field;
} ReaperWebPlanDiagnostic;

/*
 * Converts a pre-order typed Reaper UI tree into host-neutral render operations.
 * Storage is caller-owned and no allocation occurs. Text pointers in emitted
 * instructions borrow from the input document and must outlive host consumption.
 * scratch_node_ids requires at least node_count * 2 + 1 entries.
 *
 * The complete document and output capacity are validated before any instruction
 * is written. On failure, plan_out is zeroed and instruction_storage is unchanged.
 * This is not a browser renderer and does not execute DOM, CSS or script.
 */
ReaperWebPlanStatus reaper_web_plan_build(
    const ReaperWebDocument *document,
    ReaperWebInstruction *instruction_storage,
    size_t instruction_capacity,
    uint32_t *scratch_node_ids,
    size_t scratch_capacity,
    ReaperWebRenderPlan *plan_out,
    ReaperWebPlanDiagnostic *diagnostic_out
);

#ifdef __cplusplus
}
#endif
#endif
