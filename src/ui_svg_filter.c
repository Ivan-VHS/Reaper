#include "reaper/ui_svg_filter.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char name[48];
    int32_t node_index;
} SvgResult;

static int contains(const char *text, const char *needle) {
    return strstr(text, needle) != NULL;
}

static int tag_end(const char *start, const char **out_end) {
    char quote = 0;
    const char *p;
    for (p = start; *p != '\0'; ++p) {
        if (quote != 0) {
            if (*p == quote) quote = 0;
        } else if (*p == '"' || *p == '\'') {
            quote = *p;
        } else if (*p == '>') {
            *out_end = p;
            return 1;
        }
    }
    return 0;
}

static int attribute(const char *tag, size_t length, const char *key,
                     char *out, size_t capacity) {
    size_t key_length = strlen(key), i;
    if (capacity == 0u) return 0;
    for (i = 0u; i + key_length < length; ++i) {
        size_t p, n;
        char quote;
        if (memcmp(tag + i, key, key_length) != 0 ||
            (i > 0u && !isspace((unsigned char)tag[i - 1u]))) continue;
        p = i + key_length;
        while (p < length && isspace((unsigned char)tag[p])) ++p;
        if (p >= length || tag[p++] != '=') continue;
        while (p < length && isspace((unsigned char)tag[p])) ++p;
        if (p >= length || (tag[p] != '"' && tag[p] != '\'')) return 0;
        quote = tag[p++];
        n = p;
        while (p < length && tag[p] != quote) ++p;
        if (p >= length || p - n >= capacity) return 0;
        memcpy(out, tag + n, p - n);
        out[p - n] = '\0';
        return 1;
    }
    return 0;
}

static int number(const char *text, double *out) {
    char *end;
    double value;
    if (text == NULL || text[0] == '\0') return 0;
    value = strtod(text, &end);
    if (end == text || *end != '\0' || !isfinite(value)) return 0;
    *out = value;
    return 1;
}

static int parse_color(const char *text, uint8_t *r, uint8_t *g, uint8_t *b) {
    unsigned value;
    if (text == NULL || text[0] != '#') return 0;
    if (strlen(text) == 7u) {
        if (sscanf(text + 1, "%6x", &value) != 1) return 0;
        *r = (uint8_t)(value >> 16u);
        *g = (uint8_t)(value >> 8u);
        *b = (uint8_t)value;
        return 1;
    }
    if (strlen(text) == 4u) {
        unsigned rr, gg, bb;
        if (sscanf(text + 1, "%1x%1x%1x", &rr, &gg, &bb) != 3) return 0;
        *r = (uint8_t)(rr * 17u);
        *g = (uint8_t)(gg * 17u);
        *b = (uint8_t)(bb * 17u);
        return 1;
    }
    return 0;
}

static int resolve_reference(const char *name, SvgResult *results, size_t result_count,
                             ReaperUiFilterGraph *graph, int32_t *out_index) {
    size_t i;
    if (strcmp(name, "SourceGraphic") == 0 || name[0] == '\0') {
        *out_index = -1;
        return 1;
    }
    if (strcmp(name, "SourceAlpha") == 0) {
        ReaperUiFilterPrimitive node;
        memset(&node, 0, sizeof node);
        node.kind = REAPER_UI_FILTER_SOURCE_ALPHA;
        node.input_a = -1;
        if (reaper_ui_filter_graph_add(graph, &node) != REAPER_UI_FILTER_OK) return 0;
        *out_index = (int32_t)(graph->count - 1u);
        return 1;
    }
    for (i = 0u; i < result_count; ++i) {
        if (strcmp(results[i].name, name) == 0) {
            *out_index = results[i].node_index;
            return 1;
        }
    }
    return 0;
}

static int parse_matrix(const char *text, double values[20]) {
    size_t i;
    const char *p = text;
    if (text == NULL) return 0;
    for (i = 0u; i < 20u; ++i) {
        char *end;
        while (*p != '\0' && (isspace((unsigned char)*p) || *p == ',')) ++p;
        values[i] = strtod(p, &end);
        if (end == p || !isfinite(values[i]) || values[i] < -64.0 || values[i] > 64.0)
            return 0;
        p = end;
    }
    while (*p != '\0' && (isspace((unsigned char)*p) || *p == ',')) ++p;
    return *p == '\0';
}

static int parse_pair(const char *text, double *x, double *y) {
    char *end;
    *x = strtod(text, &end);
    if (end == text || !isfinite(*x)) return 0;
    while (*end == ' ' || *end == '\t' || *end == ',') ++end;
    if (*end == '\0') { *y = *x; return 1; }
    {
        char *last;
        *y = strtod(end, &last);
        if (last == end || !isfinite(*y)) return 0;
        while (*last == ' ' || *last == '\t' || *last == ',') ++last;
        return *last == '\0';
    }
}

static int add_result(SvgResult *results, size_t *count, const char *name, int32_t index) {
    size_t i;
    if (name == NULL || name[0] == '\0') return 1;
    if (strlen(name) >= sizeof results[0].name || *count >= REAPER_UI_FILTER_MAX_NODES)
        return 0;
    for (i = 0u; i < *count; ++i)
        if (strcmp(results[i].name, name) == 0) return 0;
    (void)snprintf(results[*count].name, sizeof results[*count].name, "%s", name);
    results[*count].node_index = index;
    ++*count;
    return 1;
}

ReaperUiSvgFilterResult reaper_ui_svg_filter_parse(const char *markup, size_t bytes,
                                                    ReaperUiFilterGraph *out_graph) {
    SvgResult results[REAPER_UI_FILTER_MAX_NODES];
    size_t result_count = 0u;
    const char *cursor, *root;
    if (markup == NULL || out_graph == NULL || bytes == 0u ||
        bytes > REAPER_UI_SVG_FILTER_MAX_BYTES || memchr(markup, '\0', bytes) != NULL)
        return REAPER_UI_SVG_FILTER_INVALID_ARGUMENT;
    {
        char *copy = (char *)malloc(bytes + 1u);
        if (copy == NULL) return REAPER_UI_SVG_FILTER_CAPACITY_EXCEEDED;
        memcpy(copy, markup, bytes); copy[bytes] = '\0';
        if (contains(copy, "<!") || contains(copy, "<?") || contains(copy, "&") ||
            contains(copy, "SYSTEM") || contains(copy, "PUBLIC") ||
            contains(copy, "href=") || contains(copy, "url(") || contains(copy, "<script")) {
            free(copy);
            return REAPER_UI_SVG_FILTER_EXTERNAL_CONTENT;
        }
        root = strstr(copy, "<filter");
        if (root == NULL || strstr(root, "</filter>") == NULL) {
            free(copy);
            return REAPER_UI_SVG_FILTER_MALFORMED_XML;
        }
        reaper_ui_filter_graph_init(out_graph);
        cursor = root + 7;
        while ((cursor = strchr(cursor, '<')) != NULL) {
            const char *end;
            char tag[2048], element[48], in[48] = "SourceGraphic", in2[48] = "SourceGraphic";
            char result_name[48] = "", value[1024], mode[32];
            size_t length, name_length = 0u;
            ReaperUiFilterPrimitive node;
            int32_t index_a, index_b = -1;
            if (strncmp(cursor, "</filter", 8u) == 0) break;
            if (strncmp(cursor, "<fe", 3u) != 0) { ++cursor; continue; }
            if (!tag_end(cursor, &end)) { free(copy); return REAPER_UI_SVG_FILTER_MALFORMED_XML; }
            length = (size_t)(end - cursor + 1);
            if (length >= sizeof tag) { free(copy); return REAPER_UI_SVG_FILTER_CAPACITY_EXCEEDED; }
            memcpy(tag, cursor, length); tag[length] = '\0';
            while (3u + name_length < length &&
                   !isspace((unsigned char)tag[3u + name_length]) &&
                   tag[3u + name_length] != '/' && tag[3u + name_length] != '>') ++name_length;
            if (name_length == 0u || name_length >= sizeof element) {
                free(copy); return REAPER_UI_SVG_FILTER_MALFORMED_XML;
            }
            memcpy(element, tag + 1u, name_length + 2u);
            element[name_length + 2u] = '\0';
            memset(&node, 0, sizeof node);
            node.input_a = -1; node.input_b = -1;
            (void)attribute(tag, length, "in", in, sizeof in);
            (void)attribute(tag, length, "in2", in2, sizeof in2);
            if (strcmp(element, "feFlood") != 0 &&
                !resolve_reference(in, results, result_count, out_graph, &index_a)) {
                free(copy); return REAPER_UI_SVG_FILTER_INVALID_REFERENCE;
            }
            if (strcmp(element, "feFlood") != 0) node.input_a = index_a;
            if (strcmp(element, "feComposite") == 0 || strcmp(element, "feBlend") == 0 ||
                strcmp(element, "feImage") == 0) {
                if (!resolve_reference(in2, results, result_count, out_graph, &index_b)) {
                    free(copy); return REAPER_UI_SVG_FILTER_INVALID_REFERENCE;
                }
                node.input_b = index_b;
            }
            if (strcmp(element, "feGaussianBlur") == 0) {
                double sx = 0.0, sy = 0.0;
                if (!attribute(tag, length, "stdDeviation", value, sizeof value) ||
                    !parse_pair(value, &sx, &sy)) { free(copy); return REAPER_UI_SVG_FILTER_MALFORMED_XML; }
                node.kind = REAPER_UI_FILTER_GAUSSIAN_BLUR;
                node.parameters.blur.sigma_x = sx; node.parameters.blur.sigma_y = sy;
            } else if (strcmp(element, "feColorMatrix") == 0) {
                if (!attribute(tag, length, "type", mode, sizeof mode) || strcmp(mode, "matrix") != 0 ||
                    !attribute(tag, length, "values", value, sizeof value) ||
                    !parse_matrix(value, node.parameters.color_matrix.values)) {
                    free(copy); return REAPER_UI_SVG_FILTER_UNSUPPORTED_ELEMENT;
                }
                node.kind = REAPER_UI_FILTER_COLOR_MATRIX;
            } else if (strcmp(element, "feOffset") == 0) {
                double dx = 0.0, dy = 0.0;
                if (attribute(tag, length, "dx", value, sizeof value) && !number(value, &dx)) {
                    free(copy); return REAPER_UI_SVG_FILTER_MALFORMED_XML;
                }
                if (attribute(tag, length, "dy", value, sizeof value) && !number(value, &dy)) {
                    free(copy); return REAPER_UI_SVG_FILTER_MALFORMED_XML;
                }
                node.kind = REAPER_UI_FILTER_OFFSET;
                node.parameters.offset.dx = dx; node.parameters.offset.dy = dy;
            } else if (strcmp(element, "feFlood") == 0) {
                uint8_t r, g, b;
                double opacity = 1.0;
                if (!attribute(tag, length, "flood-color", value, sizeof value) ||
                    !parse_color(value, &r, &g, &b)) { free(copy); return REAPER_UI_SVG_FILTER_MALFORMED_XML; }
                if (attribute(tag, length, "flood-opacity", value, sizeof value) &&
                    (!number(value, &opacity) || opacity < 0.0 || opacity > 1.0)) {
                    free(copy); return REAPER_UI_SVG_FILTER_MALFORMED_XML;
                }
                node.kind = REAPER_UI_FILTER_FLOOD;
                node.parameters.flood.r = r; node.parameters.flood.g = g; node.parameters.flood.b = b;
                node.parameters.flood.a = (uint8_t)floor(opacity * 255.0 + 0.5);
            } else if (strcmp(element, "feComposite") == 0) {
                if (!attribute(tag, length, "operator", mode, sizeof mode)) strcpy(mode, "over");
                if (strcmp(mode, "over") == 0) node.parameters.composite.operation = REAPER_UI_COMPOSITE_OVER;
                else if (strcmp(mode, "in") == 0) node.parameters.composite.operation = REAPER_UI_COMPOSITE_IN;
                else if (strcmp(mode, "out") == 0) node.parameters.composite.operation = REAPER_UI_COMPOSITE_OUT;
                else if (strcmp(mode, "atop") == 0) node.parameters.composite.operation = REAPER_UI_COMPOSITE_ATOP;
                else if (strcmp(mode, "xor") == 0) node.parameters.composite.operation = REAPER_UI_COMPOSITE_XOR;
                else { free(copy); return REAPER_UI_SVG_FILTER_UNSUPPORTED_ELEMENT; }
                node.kind = REAPER_UI_FILTER_COMPOSITE;
            } else if (strcmp(element, "feBlend") == 0) {
                if (!attribute(tag, length, "mode", mode, sizeof mode)) strcpy(mode, "normal");
                if (strcmp(mode, "normal") == 0) node.parameters.blend.mode = REAPER_UI_BLEND_NORMAL;
                else if (strcmp(mode, "multiply") == 0) node.parameters.blend.mode = REAPER_UI_BLEND_MULTIPLY;
                else if (strcmp(mode, "screen") == 0) node.parameters.blend.mode = REAPER_UI_BLEND_SCREEN;
                else if (strcmp(mode, "overlay") == 0) node.parameters.blend.mode = REAPER_UI_BLEND_OVERLAY;
                else if (strcmp(mode, "darken") == 0) node.parameters.blend.mode = REAPER_UI_BLEND_DARKEN;
                else if (strcmp(mode, "lighten") == 0) node.parameters.blend.mode = REAPER_UI_BLEND_LIGHTEN;
                else if (strcmp(mode, "difference") == 0) node.parameters.blend.mode = REAPER_UI_BLEND_DIFFERENCE;
                else { free(copy); return REAPER_UI_SVG_FILTER_UNSUPPORTED_ELEMENT; }
                node.kind = REAPER_UI_FILTER_BLEND;
            } else {
                free(copy); return REAPER_UI_SVG_FILTER_UNSUPPORTED_ELEMENT;
            }
            if (reaper_ui_filter_graph_add(out_graph, &node) != REAPER_UI_FILTER_OK) {
                free(copy); return REAPER_UI_SVG_FILTER_CAPACITY_EXCEEDED;
            }
            if (attribute(tag, length, "result", result_name, sizeof result_name) &&
                !add_result(results, &result_count, result_name, (int32_t)(out_graph->count - 1u))) {
                free(copy); return REAPER_UI_SVG_FILTER_INVALID_REFERENCE;
            }
            cursor = end + 1;
        }
        free(copy);
    }
    return out_graph->count == 0u ? REAPER_UI_SVG_FILTER_MALFORMED_XML : REAPER_UI_SVG_FILTER_OK;
}

const char *reaper_ui_svg_filter_result_name(ReaperUiSvgFilterResult result) {
    switch (result) {
        case REAPER_UI_SVG_FILTER_OK: return "ok";
        case REAPER_UI_SVG_FILTER_INVALID_ARGUMENT: return "invalid-argument";
        case REAPER_UI_SVG_FILTER_MALFORMED_XML: return "malformed-xml";
        case REAPER_UI_SVG_FILTER_EXTERNAL_CONTENT: return "external-content";
        case REAPER_UI_SVG_FILTER_INVALID_REFERENCE: return "invalid-reference";
        case REAPER_UI_SVG_FILTER_UNSUPPORTED_ELEMENT: return "unsupported-element";
        case REAPER_UI_SVG_FILTER_CAPACITY_EXCEEDED: return "capacity-exceeded";
        default: return "unknown";
    }
}
