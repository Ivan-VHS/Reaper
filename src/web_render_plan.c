#include "reaper/web_render_plan.h"

#include <math.h>
#include <string.h>

#define REAPER_WEB_MAX_NUMERIC_STYLE 1000000.0

static void set_diagnostic(
    ReaperWebPlanDiagnostic *diagnostic,
    ReaperWebPlanStatus status,
    size_t node_index,
    uint16_t field
) {
    if (diagnostic != NULL) {
        diagnostic->status = status;
        diagnostic->node_index = node_index;
        diagnostic->field = field;
    }
}

static int role_valid(uint16_t role) {
    return role >= REAPER_WEB_ROLE_SCREEN && role <= REAPER_WEB_ROLE_TABLE_CELL;
}

static int role_can_contain(uint16_t role) {
    switch (role) {
        case REAPER_WEB_ROLE_SCREEN:
        case REAPER_WEB_ROLE_STACK:
        case REAPER_WEB_ROLE_ROW:
        case REAPER_WEB_ROLE_GRID:
        case REAPER_WEB_ROLE_HEADING:
        case REAPER_WEB_ROLE_BUTTON:
        case REAPER_WEB_ROLE_FORM:
        case REAPER_WEB_ROLE_LINK:
        case REAPER_WEB_ROLE_LIST:
        case REAPER_WEB_ROLE_LIST_ITEM:
        case REAPER_WEB_ROLE_COMPONENT:
        case REAPER_WEB_ROLE_SLOT:
        case REAPER_WEB_ROLE_MODAL:
        case REAPER_WEB_ROLE_MENU:
        case REAPER_WEB_ROLE_MENU_ITEM:
        case REAPER_WEB_ROLE_TABLE:
        case REAPER_WEB_ROLE_TABLE_ROW:
        case REAPER_WEB_ROLE_TABLE_CELL:
            return 1;
        default:
            return 0;
    }
}

static int child_role_allowed(uint16_t parent, uint16_t child) {
    if (parent == REAPER_WEB_ROLE_LIST) return child == REAPER_WEB_ROLE_LIST_ITEM;
    if (parent == REAPER_WEB_ROLE_TABLE) return child == REAPER_WEB_ROLE_TABLE_ROW;
    if (parent == REAPER_WEB_ROLE_TABLE_ROW) return child == REAPER_WEB_ROLE_TABLE_CELL;
    if (parent == REAPER_WEB_ROLE_MENU) return child == REAPER_WEB_ROLE_MENU_ITEM;
    return role_can_contain(parent);
}

static int utf8_text_valid(ReaperWebString text) {
    size_t index = 0u;

    if ((text.data == NULL && text.length != 0u) ||
        text.length > REAPER_WEB_PLAN_MAX_TEXT_BYTES) {
        return 0;
    }

    while (index < text.length) {
        const unsigned char first = (unsigned char)text.data[index];
        size_t width;
        unsigned char second;

        if (first == 0u || (first < 0x20u && first != '\t' && first != '\n' && first != '\r')) {
            return 0;
        }
        if (first <= 0x7fu) {
            index += 1u;
            continue;
        }
        if (first >= 0xc2u && first <= 0xdfu) {
            width = 2u;
        } else if (first >= 0xe0u && first <= 0xefu) {
            width = 3u;
        } else if (first >= 0xf0u && first <= 0xf4u) {
            width = 4u;
        } else {
            return 0;
        }
        if (text.length - index < width) return 0;
        second = (unsigned char)text.data[index + 1u];
        if ((second & 0xc0u) != 0x80u) return 0;
        if (first == 0xe0u && second < 0xa0u) return 0;
        if (first == 0xedu && second >= 0xa0u) return 0;
        if (first == 0xf0u && second < 0x90u) return 0;
        if (first == 0xf4u && second >= 0x90u) return 0;
        for (size_t offset = 2u; offset < width; ++offset) {
            if (((unsigned char)text.data[index + offset] & 0xc0u) != 0x80u) return 0;
        }
        index += width;
    }
    return 1;
}

static int ascii_prefix_equal(const char *text, size_t length, const char *prefix) {
    size_t index = 0u;
    while (prefix[index] != '\0') {
        unsigned char left;
        unsigned char right;
        if (index >= length) return 0;
        left = (unsigned char)text[index];
        right = (unsigned char)prefix[index];
        if (left >= 'A' && left <= 'Z') left = (unsigned char)(left + ('a' - 'A'));
        if (right >= 'A' && right <= 'Z') right = (unsigned char)(right + ('a' - 'A'));
        if (left != right) return 0;
        index += 1u;
    }
    return 1;
}

static int safe_url(ReaperWebString url) {
    size_t index;
    size_t boundary;

    if (!utf8_text_valid(url) || url.length == 0u) return 0;
    for (index = 0u; index < url.length; ++index) {
        const unsigned char character = (unsigned char)url.data[index];
        if (character <= 0x20u || character == 0x7fu || character == '\\') return 0;
    }
    if (ascii_prefix_equal(url.data, url.length, "https://") ||
        ascii_prefix_equal(url.data, url.length, "http://")) {
        const size_t prefix_length = ascii_prefix_equal(url.data, url.length, "https://") ? 8u : 7u;
        return url.length > prefix_length && url.data[prefix_length] != '/' &&
               url.data[prefix_length] != '?' && url.data[prefix_length] != '#';
    }
    if (ascii_prefix_equal(url.data, url.length, "mailto:") ||
        ascii_prefix_equal(url.data, url.length, "tel:")) {
        return url.length > (ascii_prefix_equal(url.data, url.length, "mailto:") ? 7u : 4u);
    }
    if (url.data[0] == '/') return url.length > 1u && url.data[1] != '/';
    if (url.data[0] == '#' || url.data[0] == '?') return 1;
    if (ascii_prefix_equal(url.data, url.length, "./") ||
        ascii_prefix_equal(url.data, url.length, "../")) {
        return 1;
    }

    boundary = url.length;
    for (index = 0u; index < url.length; ++index) {
        if (url.data[index] == '/' || url.data[index] == '?' || url.data[index] == '#') {
            boundary = index;
            break;
        }
        if (url.data[index] == ':') return 0;
    }
    return boundary > 0u;
}

static int input_type_valid(ReaperWebString value) {
    static const char *const allowed[] = {
        "text", "search", "email", "password", "number", "tel", "url",
        "checkbox", "radio", "date", "time", "submit", "reset", "button"
    };
    size_t option;
    for (option = 0u; option < sizeof(allowed) / sizeof(allowed[0]); ++option) {
        const size_t length = strlen(allowed[option]);
        if (value.length == length && memcmp(value.data, allowed[option], length) == 0) return 1;
    }
    return 0;
}

static int text_property(uint16_t key) {
    switch (key) {
        case REAPER_WEB_PROPERTY_TEXT:
        case REAPER_WEB_PROPERTY_LABEL:
        case REAPER_WEB_PROPERTY_PLACEHOLDER:
        case REAPER_WEB_PROPERTY_ALT:
        case REAPER_WEB_PROPERTY_URL:
        case REAPER_WEB_PROPERTY_NAME:
        case REAPER_WEB_PROPERTY_INPUT_TYPE:
        case REAPER_WEB_PROPERTY_COMPONENT:
        case REAPER_WEB_PROPERTY_ACCESSIBLE_NAME:
        case REAPER_WEB_PROPERTY_ROLE:
        case REAPER_WEB_PROPERTY_TITLE:
            return 1;
        default:
            return 0;
    }
}

static int boolean_property(uint16_t key) {
    switch (key) {
        case REAPER_WEB_PROPERTY_DISABLED:
        case REAPER_WEB_PROPERTY_CHECKED:
        case REAPER_WEB_PROPERTY_REQUIRED:
        case REAPER_WEB_PROPERTY_MULTIPLE:
        case REAPER_WEB_PROPERTY_SELECTED:
        case REAPER_WEB_PROPERTY_VISIBLE:
        case REAPER_WEB_PROPERTY_BUSY:
        case REAPER_WEB_PROPERTY_EXPANDED:
        case REAPER_WEB_PROPERTY_PRESSED:
        case REAPER_WEB_PROPERTY_READ_ONLY:
        case REAPER_WEB_PROPERTY_AUTOFOCUS:
            return 1;
        default:
            return 0;
    }
}

static int numeric_property(uint16_t key) {
    return key == REAPER_WEB_PROPERTY_MIN || key == REAPER_WEB_PROPERTY_MAX ||
           key == REAPER_WEB_PROPERTY_STEP || key == REAPER_WEB_PROPERTY_TAB_INDEX;
}

static ReaperWebPlanStatus validate_property(const ReaperWebProperty *property) {
    if (property == NULL || property->key < REAPER_WEB_PROPERTY_TEXT ||
        property->key > REAPER_WEB_PROPERTY_AUTOFOCUS) return REAPER_WEB_PLAN_INVALID_PROPERTY;

    if (text_property(property->key)) {
        if (property->value_kind != REAPER_WEB_VALUE_TEXT ||
            !utf8_text_valid(property->value.text)) return REAPER_WEB_PLAN_INVALID_PROPERTY;
        if (property->key == REAPER_WEB_PROPERTY_URL && !safe_url(property->value.text)) {
            return REAPER_WEB_PLAN_UNSAFE_URL;
        }
        if (property->key == REAPER_WEB_PROPERTY_INPUT_TYPE && !input_type_valid(property->value.text)) {
            return REAPER_WEB_PLAN_INVALID_PROPERTY;
        }
        return REAPER_WEB_PLAN_OK;
    }
    if (boolean_property(property->key)) {
        return property->value_kind == REAPER_WEB_VALUE_BOOLEAN &&
               property->value.boolean <= 1u ? REAPER_WEB_PLAN_OK : REAPER_WEB_PLAN_INVALID_PROPERTY;
    }
    if (property->key == REAPER_WEB_PROPERTY_VALUE) {
        if (property->value_kind == REAPER_WEB_VALUE_TEXT && utf8_text_valid(property->value.text)) {
            return REAPER_WEB_PLAN_OK;
        }
        if (property->value_kind == REAPER_WEB_VALUE_INTEGER) return REAPER_WEB_PLAN_OK;
        if (property->value_kind == REAPER_WEB_VALUE_NUMBER && isfinite(property->value.number)) {
            return REAPER_WEB_PLAN_OK;
        }
        return REAPER_WEB_PLAN_INVALID_PROPERTY;
    }
    if (numeric_property(property->key)) {
        if (property->value_kind == REAPER_WEB_VALUE_INTEGER) {
            if (property->key == REAPER_WEB_PROPERTY_STEP && property->value.integer <= 0) {
                return REAPER_WEB_PLAN_INVALID_PROPERTY;
            }
            return REAPER_WEB_PLAN_OK;
        }
        if (property->value_kind == REAPER_WEB_VALUE_NUMBER && isfinite(property->value.number) &&
            (property->key != REAPER_WEB_PROPERTY_STEP || property->value.number > 0.0)) {
            return REAPER_WEB_PLAN_OK;
        }
    }
    return REAPER_WEB_PLAN_INVALID_PROPERTY;
}

static int token_in_range(uint16_t token, uint16_t first, uint16_t last) {
    return token >= first && token <= last;
}

static int style_key_uses_token(uint16_t key, uint16_t token) {
    switch (key) {
        case REAPER_WEB_STYLE_LAYOUT:
            return token_in_range(token, REAPER_WEB_TOKEN_LAYOUT_FLOW, REAPER_WEB_TOKEN_LAYOUT_GRID);
        case REAPER_WEB_STYLE_DIRECTION:
            return token_in_range(token, REAPER_WEB_TOKEN_DIRECTION_ROW, REAPER_WEB_TOKEN_DIRECTION_COLUMN);
        case REAPER_WEB_STYLE_ALIGN:
            return token_in_range(token, REAPER_WEB_TOKEN_ALIGN_START, REAPER_WEB_TOKEN_ALIGN_BASELINE);
        case REAPER_WEB_STYLE_JUSTIFY:
            return token_in_range(token, REAPER_WEB_TOKEN_JUSTIFY_START, REAPER_WEB_TOKEN_JUSTIFY_SPACE_EVENLY);
        case REAPER_WEB_STYLE_SURFACE:
            return token_in_range(token, REAPER_WEB_TOKEN_SURFACE_CANVAS, REAPER_WEB_TOKEN_SURFACE_ACTION_SECONDARY);
        case REAPER_WEB_STYLE_INK:
            return token_in_range(token, REAPER_WEB_TOKEN_INK_PRIMARY, REAPER_WEB_TOKEN_INK_ON_ACTION);
        case REAPER_WEB_STYLE_BORDER:
            return token_in_range(token, REAPER_WEB_TOKEN_BORDER_NONE, REAPER_WEB_TOKEN_BORDER_FOCUS);
        case REAPER_WEB_STYLE_OVERFLOW:
            return token_in_range(token, REAPER_WEB_TOKEN_OVERFLOW_VISIBLE, REAPER_WEB_TOKEN_OVERFLOW_SCROLL);
        case REAPER_WEB_STYLE_MOTION:
            return token_in_range(token, REAPER_WEB_TOKEN_MOTION_NONE, REAPER_WEB_TOKEN_MOTION_EMPHASIZED);
        case REAPER_WEB_STYLE_DISPLAY:
            return token_in_range(token, REAPER_WEB_TOKEN_DISPLAY_BLOCK, REAPER_WEB_TOKEN_DISPLAY_NONE);
        case REAPER_WEB_STYLE_POSITION:
            return token_in_range(token, REAPER_WEB_TOKEN_POSITION_STATIC, REAPER_WEB_TOKEN_POSITION_STICKY);
        case REAPER_WEB_STYLE_OVERFLOW_X:
        case REAPER_WEB_STYLE_OVERFLOW_Y:
            return token_in_range(token, REAPER_WEB_TOKEN_OVERFLOW_VISIBLE, REAPER_WEB_TOKEN_OVERFLOW_SCROLL);
        case REAPER_WEB_STYLE_TEXT_ALIGN:
            return token_in_range(token, REAPER_WEB_TOKEN_TEXT_ALIGN_START, REAPER_WEB_TOKEN_TEXT_ALIGN_JUSTIFY);
        case REAPER_WEB_STYLE_FONT_STYLE:
            return token_in_range(token, REAPER_WEB_TOKEN_FONT_STYLE_NORMAL, REAPER_WEB_TOKEN_FONT_STYLE_ITALIC);
        case REAPER_WEB_STYLE_TEXT_DECORATION:
            return token_in_range(token, REAPER_WEB_TOKEN_TEXT_DECORATION_NONE, REAPER_WEB_TOKEN_TEXT_DECORATION_OVERLINE);
        case REAPER_WEB_STYLE_WHITE_SPACE:
            return token_in_range(token, REAPER_WEB_TOKEN_WHITE_SPACE_NORMAL, REAPER_WEB_TOKEN_WHITE_SPACE_PRE_LINE);
        case REAPER_WEB_STYLE_FLEX_WRAP:
            return token_in_range(token, REAPER_WEB_TOKEN_FLEX_WRAP_NOWRAP, REAPER_WEB_TOKEN_FLEX_WRAP_WRAP_REVERSE);
        case REAPER_WEB_STYLE_OBJECT_FIT:
            return token_in_range(token, REAPER_WEB_TOKEN_OBJECT_FIT_CONTAIN, REAPER_WEB_TOKEN_OBJECT_FIT_SCALE_DOWN);
        case REAPER_WEB_STYLE_BORDER_STYLE:
            return token_in_range(token, REAPER_WEB_TOKEN_BORDER_STYLE_NONE, REAPER_WEB_TOKEN_BORDER_STYLE_DOUBLE);
        case REAPER_WEB_STYLE_CURSOR:
            return token_in_range(token, REAPER_WEB_TOKEN_CURSOR_DEFAULT, REAPER_WEB_TOKEN_CURSOR_NOT_ALLOWED);
        case REAPER_WEB_STYLE_VISIBILITY:
            return token_in_range(token, REAPER_WEB_TOKEN_VISIBILITY_VISIBLE, REAPER_WEB_TOKEN_VISIBILITY_HIDDEN);
        case REAPER_WEB_STYLE_USER_SELECT:
            return token_in_range(token, REAPER_WEB_TOKEN_USER_SELECT_AUTO, REAPER_WEB_TOKEN_USER_SELECT_TEXT);
        case REAPER_WEB_STYLE_POINTER_EVENTS:
            return token_in_range(token, REAPER_WEB_TOKEN_POINTER_EVENTS_AUTO, REAPER_WEB_TOKEN_POINTER_EVENTS_NONE);
        case REAPER_WEB_STYLE_TEXT_TRANSFORM:
            return token_in_range(token, REAPER_WEB_TOKEN_TEXT_TRANSFORM_NONE, REAPER_WEB_TOKEN_TEXT_TRANSFORM_CAPITALIZE);
        case REAPER_WEB_STYLE_FONT_FAMILY:
            return token_in_range(token, REAPER_WEB_TOKEN_FONT_FAMILY_UI_SANS, REAPER_WEB_TOKEN_FONT_FAMILY_UI_MONO);
        default:
            return 0;
    }
}

static int numeric_style(uint16_t key) {
    return key == REAPER_WEB_STYLE_GAP || key == REAPER_WEB_STYLE_PADDING ||
           key == REAPER_WEB_STYLE_WIDTH || key == REAPER_WEB_STYLE_HEIGHT ||
           key == REAPER_WEB_STYLE_MIN_WIDTH || key == REAPER_WEB_STYLE_MAX_WIDTH ||
           key == REAPER_WEB_STYLE_FONT_SCALE || key == REAPER_WEB_STYLE_FONT_WEIGHT ||
           key == REAPER_WEB_STYLE_CORNER || key == REAPER_WEB_STYLE_OPACITY ||
           key == REAPER_WEB_STYLE_GRID_COLUMNS || key == REAPER_WEB_STYLE_GRID_ROWS ||
           key == REAPER_WEB_STYLE_Z_INDEX || key == REAPER_WEB_STYLE_MARGIN ||
           key == REAPER_WEB_STYLE_BORDER_WIDTH || key == REAPER_WEB_STYLE_LINE_HEIGHT ||
           key == REAPER_WEB_STYLE_LETTER_SPACING || key == REAPER_WEB_STYLE_FLEX_GROW ||
           key == REAPER_WEB_STYLE_FLEX_SHRINK || key == REAPER_WEB_STYLE_GRID_COLUMN_GAP ||
           key == REAPER_WEB_STYLE_GRID_ROW_GAP || key == REAPER_WEB_STYLE_ASPECT_RATIO ||
           key == REAPER_WEB_STYLE_ORDER || key == REAPER_WEB_STYLE_OUTLINE_WIDTH;
}

static ReaperWebPlanStatus validate_style(const ReaperWebStyle *style) {
    double value;
    if (style == NULL || style->key < REAPER_WEB_STYLE_LAYOUT ||
        style->key > REAPER_WEB_STYLE_FONT_FAMILY) return REAPER_WEB_PLAN_INVALID_STYLE;
    if (style->value_kind == REAPER_WEB_STYLE_TOKEN) {
        return style_key_uses_token(style->key, style->value.token)
            ? REAPER_WEB_PLAN_OK : REAPER_WEB_PLAN_INVALID_STYLE;
    }
    if (!numeric_style(style->key) || style->value_kind != REAPER_WEB_STYLE_NUMBER) {
        return REAPER_WEB_PLAN_INVALID_STYLE;
    }
    value = style->value.number;
    if (!isfinite(value) ||
        (style->key != REAPER_WEB_STYLE_ORDER &&
         style->key != REAPER_WEB_STYLE_MARGIN &&
         style->key != REAPER_WEB_STYLE_LETTER_SPACING && value < 0.0) ||
        value > REAPER_WEB_MAX_NUMERIC_STYLE) {
        return REAPER_WEB_PLAN_INVALID_STYLE;
    }
    if (style->key == REAPER_WEB_STYLE_ORDER &&
        (value < -1000.0 || value > 1000.0 || floor(value) != value)) {
        return REAPER_WEB_PLAN_INVALID_STYLE;
    }
    if (style->key == REAPER_WEB_STYLE_LINE_HEIGHT && (value < 0.8 || value > 4.0)) {
        return REAPER_WEB_PLAN_INVALID_STYLE;
    }
    if (style->key == REAPER_WEB_STYLE_ASPECT_RATIO && value <= 0.0) {
        return REAPER_WEB_PLAN_INVALID_STYLE;
    }
    if ((style->key == REAPER_WEB_STYLE_FLEX_GROW ||
         style->key == REAPER_WEB_STYLE_FLEX_SHRINK) && value > 1000.0) {
        return REAPER_WEB_PLAN_INVALID_STYLE;
    }
    if ((style->key == REAPER_WEB_STYLE_BORDER_WIDTH ||
         style->key == REAPER_WEB_STYLE_OUTLINE_WIDTH) && value > 64.0) {
        return REAPER_WEB_PLAN_INVALID_STYLE;
    }
    if (style->key == REAPER_WEB_STYLE_OPACITY && value > 1.0) return REAPER_WEB_PLAN_INVALID_STYLE;
    if (style->key == REAPER_WEB_STYLE_FONT_SCALE && value > 8.0) return REAPER_WEB_PLAN_INVALID_STYLE;
    if (style->key == REAPER_WEB_STYLE_FONT_WEIGHT &&
        (value < 100.0 || value > 900.0 || fmod(value, 100.0) != 0.0)) {
        return REAPER_WEB_PLAN_INVALID_STYLE;
    }
    if ((style->key == REAPER_WEB_STYLE_GRID_COLUMNS || style->key == REAPER_WEB_STYLE_GRID_ROWS) &&
        (value < 1.0 || value > 64.0 || floor(value) != value)) {
        return REAPER_WEB_PLAN_INVALID_STYLE;
    }
    if (style->key == REAPER_WEB_STYLE_Z_INDEX && floor(value) != value) {
        return REAPER_WEB_PLAN_INVALID_STYLE;
    }
    return REAPER_WEB_PLAN_OK;
}

static int hash_insert(uint32_t *slots, size_t capacity, uint32_t node_id) {
    size_t index = ((size_t)node_id * (size_t)2654435761u) % capacity;
    size_t attempt;
    for (attempt = 0u; attempt < capacity; ++attempt) {
        if (slots[index] == node_id) return 0;
        if (slots[index] == 0u) {
            slots[index] = node_id;
            return 1;
        }
        index = index + 1u == capacity ? 0u : index + 1u;
    }
    return 0;
}

static int event_kind_valid(uint16_t kind) {
    return kind >= REAPER_WEB_EVENT_CLICK && kind <= REAPER_WEB_EVENT_POINTER_UP;
}

static ReaperWebPlanStatus validate_node(
    const ReaperWebNode *node,
    size_t node_index,
    uint32_t *seen_ids,
    size_t seen_capacity,
    uint32_t *ancestor_ids,
    uint16_t *ancestor_roles,
    uint16_t previous_depth,
    size_t *instruction_count_out,
    ReaperWebPlanDiagnostic *diagnostic
) {
    size_t index;
    size_t instruction_count = 1u;
    ReaperWebPlanStatus status;

    if (!role_valid(node->role)) return REAPER_WEB_PLAN_INVALID_ROLE;
    if (node->source_end < node->source_start) return REAPER_WEB_PLAN_INVALID_SOURCE_SPAN;
    if (node->node_id == 0u || !hash_insert(seen_ids, seen_capacity, node->node_id)) {
        return REAPER_WEB_PLAN_DUPLICATE_NODE_ID;
    }
    if (node->depth >= REAPER_WEB_PLAN_MAX_DEPTH) return REAPER_WEB_PLAN_DEPTH_LIMIT;
    if (node_index == 0u) {
        if (node->depth != 0u || node->parent_id != 0u || node->role != REAPER_WEB_ROLE_SCREEN) {
            return REAPER_WEB_PLAN_INVALID_TREE;
        }
    } else {
        if (node->depth == 0u || node->depth > (uint16_t)(previous_depth + 1u) ||
            node->parent_id == 0u || ancestor_ids[node->depth - 1u] != node->parent_id ||
            !child_role_allowed(ancestor_roles[node->depth - 1u], node->role)) {
            return REAPER_WEB_PLAN_INVALID_TREE;
        }
    }
    ancestor_ids[node->depth] = node->node_id;
    ancestor_roles[node->depth] = node->role;

    if ((node->properties == NULL && node->property_count != 0u) ||
        (node->styles == NULL && node->style_count != 0u) ||
        (node->handlers == NULL && node->handler_count != 0u) ||
        node->property_count > REAPER_WEB_PLAN_MAX_PROPERTIES ||
        node->style_count > REAPER_WEB_PLAN_MAX_STYLES ||
        node->handler_count > REAPER_WEB_PLAN_MAX_EVENTS) {
        return REAPER_WEB_PLAN_INVALID_ARGUMENT;
    }
    if (node->text.length != 0u || node->text.data != NULL) {
        if (node->role != REAPER_WEB_ROLE_TEXT && node->role != REAPER_WEB_ROLE_HEADING) {
            return REAPER_WEB_PLAN_INVALID_TEXT;
        }
        if (!utf8_text_valid(node->text)) return REAPER_WEB_PLAN_INVALID_TEXT;
        instruction_count += 1u;
    } else if (node->role == REAPER_WEB_ROLE_TEXT) {
        return REAPER_WEB_PLAN_INVALID_TEXT;
    }

    for (index = 0u; index < node->property_count; ++index) {
        size_t prior;
        status = validate_property(&node->properties[index]);
        if (status != REAPER_WEB_PLAN_OK) {
            set_diagnostic(diagnostic, status, node_index, node->properties[index].key);
            return status;
        }
        for (prior = 0u; prior < index; ++prior) {
            if (node->properties[prior].key == node->properties[index].key) {
                return REAPER_WEB_PLAN_DUPLICATE_PROPERTY;
            }
        }
    }
    for (index = 0u; index < node->style_count; ++index) {
        size_t prior;
        status = validate_style(&node->styles[index]);
        if (status != REAPER_WEB_PLAN_OK) {
            set_diagnostic(diagnostic, status, node_index, node->styles[index].key);
            return status;
        }
        for (prior = 0u; prior < index; ++prior) {
            if (node->styles[prior].key == node->styles[index].key) {
                return REAPER_WEB_PLAN_DUPLICATE_STYLE;
            }
        }
    }
    for (index = 0u; index < node->handler_count; ++index) {
        size_t prior;
        if (!event_kind_valid(node->handlers[index].event_kind) || node->handlers[index].handler_id == 0u) {
            return REAPER_WEB_PLAN_INVALID_EVENT;
        }
        for (prior = 0u; prior < index; ++prior) {
            if (node->handlers[prior].event_kind == node->handlers[index].event_kind) {
                return REAPER_WEB_PLAN_DUPLICATE_EVENT;
            }
        }
    }

    instruction_count += node->property_count + node->style_count + node->handler_count;
    if (node->parent_id != 0u) instruction_count += 1u;
    if (instruction_count > REAPER_WEB_PLAN_MAX_INSTRUCTIONS) return REAPER_WEB_PLAN_INSTRUCTION_LIMIT;
    *instruction_count_out = instruction_count;
    return REAPER_WEB_PLAN_OK;
}

static void set_instruction_source(ReaperWebInstruction *instruction, const ReaperWebNode *node) {
    instruction->source_file_id = node->source_file_id;
    instruction->source_start = node->source_start;
    instruction->source_end = node->source_end;
}

static ReaperWebInstruction *next_instruction(
    ReaperWebInstruction *storage,
    size_t *index,
    uint16_t opcode,
    const ReaperWebNode *node
) {
    ReaperWebInstruction *instruction = &storage[*index];
    memset(instruction, 0, sizeof(*instruction));
    instruction->opcode = opcode;
    instruction->node_id = node->node_id;
    set_instruction_source(instruction, node);
    *index += 1u;
    return instruction;
}

static void emit_node(
    const ReaperWebNode *node,
    ReaperWebInstruction *storage,
    size_t *index
) {
    size_t item;
    ReaperWebInstruction *instruction = next_instruction(storage, index, REAPER_WEB_OP_CREATE_NODE, node);
    instruction->key = node->role;

    if (node->text.data != NULL || node->text.length != 0u) {
        instruction = next_instruction(storage, index, REAPER_WEB_OP_SET_TEXT, node);
        instruction->text = node->text.data;
        instruction->text_length = node->text.length;
    }
    for (item = 0u; item < node->property_count; ++item) {
        const ReaperWebProperty *property = &node->properties[item];
        instruction = next_instruction(storage, index, REAPER_WEB_OP_SET_PROPERTY, node);
        instruction->key = property->key;
        instruction->value_kind = property->value_kind;
        switch (property->value_kind) {
            case REAPER_WEB_VALUE_BOOLEAN: instruction->integer = (int64_t)property->value.boolean; break;
            case REAPER_WEB_VALUE_INTEGER: instruction->integer = property->value.integer; break;
            case REAPER_WEB_VALUE_NUMBER: instruction->number = property->value.number; break;
            case REAPER_WEB_VALUE_TEXT:
                instruction->text = property->value.text.data;
                instruction->text_length = property->value.text.length;
                break;
            default: break;
        }
    }
    for (item = 0u; item < node->style_count; ++item) {
        const ReaperWebStyle *style = &node->styles[item];
        instruction = next_instruction(storage, index, REAPER_WEB_OP_SET_STYLE, node);
        instruction->key = style->key;
        instruction->value_kind = style->value_kind;
        if (style->value_kind == REAPER_WEB_STYLE_TOKEN) {
            instruction->integer = (int64_t)style->value.token;
        } else {
            instruction->number = style->value.number;
        }
    }
    for (item = 0u; item < node->handler_count; ++item) {
        instruction = next_instruction(storage, index, REAPER_WEB_OP_BIND_EVENT, node);
        instruction->key = node->handlers[item].event_kind;
        instruction->handler_id = node->handlers[item].handler_id;
    }
    if (node->parent_id != 0u) {
        instruction = next_instruction(storage, index, REAPER_WEB_OP_APPEND_CHILD, node);
        instruction->node_id = node->parent_id;
        instruction->related_node_id = node->node_id;
    }
}

ReaperWebPlanStatus reaper_web_plan_build(
    const ReaperWebDocument *document,
    ReaperWebInstruction *instruction_storage,
    size_t instruction_capacity,
    uint32_t *scratch_node_ids,
    size_t scratch_capacity,
    ReaperWebRenderPlan *plan_out,
    ReaperWebPlanDiagnostic *diagnostic_out
) {
    uint32_t ancestor_ids[REAPER_WEB_PLAN_MAX_DEPTH] = {0u};
    uint16_t ancestor_roles[REAPER_WEB_PLAN_MAX_DEPTH] = {0u};
    size_t required_instructions = 0u;
    size_t index;
    uint16_t previous_depth = 0u;
    ReaperWebPlanStatus status = REAPER_WEB_PLAN_OK;

    if (plan_out != NULL) memset(plan_out, 0, sizeof(*plan_out));
    set_diagnostic(diagnostic_out, REAPER_WEB_PLAN_OK, 0u, 0u);
    if (document == NULL || document->nodes == NULL || document->node_count == 0u ||
        plan_out == NULL || instruction_storage == NULL || scratch_node_ids == NULL) {
        status = REAPER_WEB_PLAN_INVALID_ARGUMENT;
        goto failed;
    }
    if (document->node_count > REAPER_WEB_PLAN_MAX_NODES) {
        status = REAPER_WEB_PLAN_NODE_LIMIT;
        goto failed;
    }
    if (document->node_count > (SIZE_MAX - 1u) / 2u ||
        scratch_capacity < document->node_count * 2u + 1u) {
        status = REAPER_WEB_PLAN_SCRATCH_TOO_SMALL;
        goto failed;
    }
    if (scratch_capacity > SIZE_MAX / sizeof(*scratch_node_ids)) {
        status = REAPER_WEB_PLAN_INVALID_ARGUMENT;
        goto failed;
    }
    memset(scratch_node_ids, 0, scratch_capacity * sizeof(*scratch_node_ids));

    for (index = 0u; index < document->node_count; ++index) {
        size_t node_instructions = 0u;
        status = validate_node(
            &document->nodes[index], index, scratch_node_ids, scratch_capacity,
            ancestor_ids, ancestor_roles, previous_depth, &node_instructions, diagnostic_out
        );
        if (status != REAPER_WEB_PLAN_OK) {
            set_diagnostic(diagnostic_out, status, index, diagnostic_out != NULL ? diagnostic_out->field : 0u);
            goto failed;
        }
        if (required_instructions > REAPER_WEB_PLAN_MAX_INSTRUCTIONS - node_instructions) {
            status = REAPER_WEB_PLAN_INSTRUCTION_LIMIT;
            set_diagnostic(diagnostic_out, status, index, 0u);
            goto failed;
        }
        required_instructions += node_instructions;
        previous_depth = document->nodes[index].depth;
    }
    if (required_instructions > instruction_capacity) {
        status = REAPER_WEB_PLAN_OUTPUT_TOO_SMALL;
        goto failed;
    }

    index = 0u;
    for (size_t node_index = 0u; node_index < document->node_count; ++node_index) {
        emit_node(&document->nodes[node_index], instruction_storage, &index);
    }
    plan_out->abi_version = REAPER_WEB_RENDER_PLAN_ABI_VERSION;
    plan_out->instruction_count = index;
    return REAPER_WEB_PLAN_OK;

failed:
    set_diagnostic(diagnostic_out, status, diagnostic_out != NULL ? diagnostic_out->node_index : 0u,
                   diagnostic_out != NULL ? diagnostic_out->field : 0u);
    return status;
}
