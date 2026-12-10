#ifndef REAPER_MODULE_EXTENSIONS_H
#define REAPER_MODULE_EXTENSIONS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_EXT_NAME_MAX 128u
#define REAPER_EXT_MAX_NODES 128u
#define REAPER_EXT_MAX_EDGES 512u
#define REAPER_EXT_ID_MAX 64u

typedef struct {
    char base_name[REAPER_EXT_NAME_MAX];
    char suffix[5];
    char part_a[3];
    char part_b[3];
    bool is_rpr;
    bool recognized;
    bool is_composite;
    bool has_neuro;
    bool has_cascade;
    bool has_compose;
} ReaperExtensionName;

typedef struct {
    size_t total_semantic_items;
    size_t neuro_declarations;
    size_t neuro_flows;
    size_t neuro_parameters;
    size_t explicit_markers;
} ReaperNeuroFeatures;

typedef struct {
    char id[REAPER_EXT_ID_MAX];
    uint32_t stage;
} ReaperExtensionNode;

typedef struct {
    uint16_t from;
    uint16_t to;
} ReaperExtensionEdge;

typedef struct {
    ReaperExtensionNode nodes[REAPER_EXT_MAX_NODES];
    ReaperExtensionEdge edges[REAPER_EXT_MAX_EDGES];
    size_t node_count;
    size_t edge_count;
} ReaperExtensionGraph;

/* Returns false for non-.rpr paths or names that exceed the fixed bound. */
bool reaper_ext_parse_filename(const char *path, ReaperExtensionName *out_name);
bool reaper_ext_compose_quad(const char *part_a, const char *part_b, char out_suffix[5]);

/* A weighted, deterministic score in [0, 1]. */
double reaper_ext_neuro_score(const ReaperNeuroFeatures *features);

void reaper_ext_graph_init(ReaperExtensionGraph *graph);
bool reaper_ext_graph_add_node(
    ReaperExtensionGraph *graph,
    const char *id,
    uint32_t stage,
    uint16_t *out_index
);
bool reaper_ext_graph_add_edge(
    ReaperExtensionGraph *graph,
    const char *from_id,
    const char *to_id
);

/* Stable Kahn topological order; ties use stage then identifier. */
bool reaper_ext_graph_toposort(
    const ReaperExtensionGraph *graph,
    uint16_t *out_order,
    size_t order_capacity,
    size_t *out_count
);

#ifdef __cplusplus
}
#endif

#endif /* REAPER_MODULE_EXTENSIONS_H */
