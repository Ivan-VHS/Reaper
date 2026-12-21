#include "reaper/module_extensions.h"

#include <ctype.h>
#include <string.h>

static char ascii_lower(char value) {
    return (char)tolower((unsigned char)value);
}

static bool token_is_known(const char token[3]) {
    static const char *const known[] = {"ne", "ka", "cp"};
    size_t index;

    for (index = 0u; index < sizeof(known) / sizeof(known[0]); ++index) {
        if (token[0] == known[index][0] && token[1] == known[index][1]) {
            return true;
        }
    }
    return false;
}

static void copy_lower(char *destination, const char *source, size_t length) {
    size_t index;
    for (index = 0u; index < length; ++index) {
        destination[index] = ascii_lower(source[index]);
    }
    destination[length] = '\0';
}

bool reaper_ext_compose_quad(const char *part_a, const char *part_b, char out_suffix[5]) {
    char left[3];
    char right[3];

    if (part_a == NULL || part_b == NULL || out_suffix == NULL ||
        strlen(part_a) != 2u || strlen(part_b) != 2u) {
        return false;
    }

    copy_lower(left, part_a, 2u);
    copy_lower(right, part_b, 2u);
    if (!isalpha((unsigned char)left[0]) || !isalpha((unsigned char)left[1]) ||
        !isalpha((unsigned char)right[0]) || !isalpha((unsigned char)right[1]) ||
        !token_is_known(left) || !token_is_known(right)) {
        return false;
    }

    out_suffix[0] = left[0];
    out_suffix[1] = left[1];
    out_suffix[2] = right[0];
    out_suffix[3] = right[1];
    out_suffix[4] = '\0';
    return true;
}

bool reaper_ext_parse_filename(const char *path, ReaperExtensionName *out_name) {
    const char *filename;
    const char *slash;
    const char *backslash;
    const char *rpr_suffix;
    char *last_dot;
    size_t filename_length;
    size_t stem_length;
    size_t tag_length;

    if (path == NULL || out_name == NULL) {
        return false;
    }

    memset(out_name, 0, sizeof(*out_name));
    slash = strrchr(path, '/');
    backslash = strrchr(path, '\\');
    filename = path;
    if (slash != NULL && (backslash == NULL || slash > backslash)) {
        filename = slash + 1;
    } else if (backslash != NULL) {
        filename = backslash + 1;
    }

    filename_length = strlen(filename);
    if (filename_length < 5u || filename_length >= REAPER_EXT_NAME_MAX ||
        filename[filename_length - 4u] != '.') {
        return false;
    }
    rpr_suffix = filename + filename_length - 3u;
    if (ascii_lower(rpr_suffix[0]) != 'r' ||
        ascii_lower(rpr_suffix[1]) != 'p' ||
        ascii_lower(rpr_suffix[2]) != 'r') {
        return false;
    }

    out_name->is_rpr = true;
    stem_length = filename_length - 4u;
    memcpy(out_name->base_name, filename, stem_length);
    out_name->base_name[stem_length] = '\0';
    last_dot = strrchr(out_name->base_name, '.');
    if (last_dot == NULL) {
        return true;
    }

    tag_length = strlen(last_dot + 1);
    if (tag_length == 2u) {
        copy_lower(out_name->part_a, last_dot + 1, 2u);
        if (!token_is_known(out_name->part_a)) {
            out_name->part_a[0] = '\0';
            return true;
        }
        memcpy(out_name->suffix, out_name->part_a, 3u);
        out_name->recognized = true;
    } else if (tag_length == 4u) {
        char left[3];
        char right[3];
        copy_lower(left, last_dot + 1, 2u);
        copy_lower(right, last_dot + 3, 2u);
        if (!token_is_known(left) || !token_is_known(right)) {
            return true;
        }
        memcpy(out_name->part_a, left, sizeof(left));
        memcpy(out_name->part_b, right, sizeof(right));
        out_name->suffix[0] = left[0];
        out_name->suffix[1] = left[1];
        out_name->suffix[2] = right[0];
        out_name->suffix[3] = right[1];
        out_name->suffix[4] = '\0';
        out_name->recognized = true;
        out_name->is_composite = true;
    }

    if (out_name->recognized) {
        /* Remove only the recognized metadata segment from the basename. */
        *last_dot = '\0';
    }
    out_name->has_neuro = strcmp(out_name->part_a, "ne") == 0 ||
        strcmp(out_name->part_b, "ne") == 0;
    out_name->has_cascade = strcmp(out_name->part_a, "ka") == 0 ||
        strcmp(out_name->part_b, "ka") == 0;
    out_name->has_compose = strcmp(out_name->part_a, "cp") == 0 ||
        strcmp(out_name->part_b, "cp") == 0;
    return true;
}

double reaper_ext_neuro_score(const ReaperNeuroFeatures *features) {
    double signal;
    double background;
    double total;

    if (features == NULL) {
        return 0.0;
    }
    signal = 3.0 * (double)features->neuro_declarations +
        2.0 * (double)features->neuro_flows +
        (double)features->neuro_parameters +
        4.0 * (double)features->explicit_markers;
    background = 2.0 * (double)features->total_semantic_items;
    total = signal + background;
    if (total <= 0.0) {
        return 0.0;
    }
    return signal / total;
}

void reaper_ext_graph_init(ReaperExtensionGraph *graph) {
    if (graph != NULL) {
        memset(graph, 0, sizeof(*graph));
    }
}

static size_t find_node(const ReaperExtensionGraph *graph, const char *id) {
    size_t index;
    if (graph == NULL || id == NULL) {
        return REAPER_EXT_MAX_NODES;
    }
    for (index = 0u; index < graph->node_count; ++index) {
        if (strcmp(graph->nodes[index].id, id) == 0) {
            return index;
        }
    }
    return REAPER_EXT_MAX_NODES;
}

bool reaper_ext_graph_add_node(
    ReaperExtensionGraph *graph,
    const char *id,
    uint32_t stage,
    uint16_t *out_index
) {
    size_t length;
    size_t index;

    if (graph == NULL || id == NULL || id[0] == '\0' ||
        graph->node_count >= REAPER_EXT_MAX_NODES) {
        return false;
    }
    length = strlen(id);
    if (length >= REAPER_EXT_ID_MAX || find_node(graph, id) != REAPER_EXT_MAX_NODES) {
        return false;
    }
    index = graph->node_count;
    memcpy(graph->nodes[index].id, id, length + 1u);
    graph->nodes[index].stage = stage;
    graph->node_count += 1u;
    if (out_index != NULL) {
        *out_index = (uint16_t)index;
    }
    return true;
}

bool reaper_ext_graph_add_edge(
    ReaperExtensionGraph *graph,
    const char *from_id,
    const char *to_id
) {
    size_t from;
    size_t to;
    size_t index;

    if (graph == NULL || from_id == NULL || to_id == NULL ||
        graph->edge_count >= REAPER_EXT_MAX_EDGES) {
        return false;
    }
    from = find_node(graph, from_id);
    to = find_node(graph, to_id);
    if (from == REAPER_EXT_MAX_NODES || to == REAPER_EXT_MAX_NODES || from == to) {
        return false;
    }
    for (index = 0u; index < graph->edge_count; ++index) {
        if ((size_t)graph->edges[index].from == from &&
            (size_t)graph->edges[index].to == to) {
            return false;
        }
    }
    graph->edges[graph->edge_count].from = (uint16_t)from;
    graph->edges[graph->edge_count].to = (uint16_t)to;
    graph->edge_count += 1u;
    return true;
}

static bool node_precedes(const ReaperExtensionNode *left, const ReaperExtensionNode *right) {
    if (left->stage != right->stage) {
        return left->stage < right->stage;
    }
    return strcmp(left->id, right->id) < 0;
}

bool reaper_ext_graph_toposort(
    const ReaperExtensionGraph *graph,
    uint16_t *out_order,
    size_t order_capacity,
    size_t *out_count
) {
    size_t indegree[REAPER_EXT_MAX_NODES] = {0u};
    bool emitted[REAPER_EXT_MAX_NODES] = {false};
    size_t index;
    size_t produced = 0u;

    if (out_count != NULL) {
        *out_count = 0u;
    }
    if (graph == NULL || out_order == NULL || order_capacity < graph->node_count ||
        graph->node_count > REAPER_EXT_MAX_NODES || graph->edge_count > REAPER_EXT_MAX_EDGES) {
        return false;
    }
    for (index = 0u; index < graph->edge_count; ++index) {
        size_t to = (size_t)graph->edges[index].to;
        if ((size_t)graph->edges[index].from >= graph->node_count || to >= graph->node_count) {
            return false;
        }
        indegree[to] += 1u;
    }

    while (produced < graph->node_count) {
        size_t candidate = REAPER_EXT_MAX_NODES;
        for (index = 0u; index < graph->node_count; ++index) {
            if (!emitted[index] && indegree[index] == 0u &&
                (candidate == REAPER_EXT_MAX_NODES ||
                 node_precedes(&graph->nodes[index], &graph->nodes[candidate]))) {
                candidate = index;
            }
        }
        if (candidate == REAPER_EXT_MAX_NODES) {
            return false; /* A cycle remains. */
        }
        emitted[candidate] = true;
        out_order[produced] = (uint16_t)candidate;
        produced += 1u;
        for (index = 0u; index < graph->edge_count; ++index) {
            if ((size_t)graph->edges[index].from == candidate) {
                size_t target = (size_t)graph->edges[index].to;
                if (indegree[target] == 0u) {
                    return false;
                }
                indegree[target] -= 1u;
            }
        }
    }
    if (out_count != NULL) {
        *out_count = produced;
    }
    return true;
}
