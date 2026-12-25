#ifndef REAPER_KASKAD_CASCADE_H
#define REAPER_KASKAD_CASCADE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_KASKAD_MAX_NODES 256u
#define REAPER_KASKAD_MAX_EDGES 2048u
#define REAPER_KASKAD_MAX_DOMAINS 64u

typedef enum {
    REAPER_KASKAD_OK = 0,
    REAPER_KASKAD_ERROR_ARGUMENT,
    REAPER_KASKAD_ERROR_CAPACITY,
    REAPER_KASKAD_ERROR_DOMAIN,
    REAPER_KASKAD_ERROR_DOMAIN_INCOMPATIBLE,
    REAPER_KASKAD_ERROR_UNSUPPORTED,
    REAPER_KASKAD_ERROR_DUPLICATE_NODE,
    REAPER_KASKAD_ERROR_DUPLICATE_EDGE,
    REAPER_KASKAD_ERROR_EDGE_ENDPOINT,
    REAPER_KASKAD_ERROR_EDGE_KIND,
    REAPER_KASKAD_ERROR_RESIDUE,
    REAPER_KASKAD_ERROR_UNBOUNDED_CYCLE,
    REAPER_KASKAD_ERROR_WORKSPACE,
    REAPER_KASKAD_ERROR_STALE_WORKSPACE,
    REAPER_KASKAD_ERROR_BUFFER,
    REAPER_KASKAD_ERROR_EPOCH
} ReaperKaskadStatus;

typedef enum {
    REAPER_KASKAD_EDGE_DATA = 1,
    REAPER_KASKAD_EDGE_GUARD,
    REAPER_KASKAD_EDGE_INVALIDATE,
    REAPER_KASKAD_EDGE_MOD_RESIDUE,
    REAPER_KASKAD_EDGE_FALLBACK
} ReaperKaskadEdgeKind;

typedef enum {
    REAPER_KASKAD_DOMAIN_RING_ZM = 1,
    REAPER_KASKAD_DOMAIN_FIELD_GF,
    REAPER_KASKAD_DOMAIN_CUSTOM_NT
} ReaperKaskadDomainKind;

typedef enum {
    REAPER_KASKAD_TRANSFER_IDENTITY = 1,
    REAPER_KASKAD_TRANSFER_LIFT,
    REAPER_KASKAD_TRANSFER_PROJECT,
    REAPER_KASKAD_TRANSFER_CUSTOM_IDENTITY
} ReaperKaskadTransfer;

typedef struct {
    uint64_t domain_id;
    ReaperKaskadDomainKind kind;
    uint64_t modulus;
    uint32_t degree;
    uint64_t axiom_hash;
    uint32_t max_cascade_iter;
} ReaperKaskadDomain;

typedef struct {
    uint64_t node_uid;
    uint32_t strata;
    uint64_t domain_id;
    uint64_t state_value;
    uint32_t step_budget;
    uint64_t convergence_modulus;
} ReaperKaskadNode;

typedef struct {
    uint64_t from_uid;
    uint64_t to_uid;
    ReaperKaskadEdgeKind kind;
    uint64_t domain_id;
    uint64_t modulus;
    uint64_t residue;
} ReaperKaskadEdge;

typedef struct {
    const ReaperKaskadDomain *domains;
    size_t domain_count;
    const ReaperKaskadNode *nodes;
    size_t node_count;
    const ReaperKaskadEdge *edges;
    size_t edge_count;
    uint64_t epoch;
} ReaperKaskadGraph;

typedef struct {
    ReaperKaskadStatus code;
    size_t item_index;
    char message[160];
} ReaperKaskadError;

/*
 * Caller-owned fixed-capacity workspace. No allocation or global mutable
 * state is used by the cascade analysis or invalidation routines.
 */
typedef struct {
    size_t discovery_index[REAPER_KASKAD_MAX_NODES];
    size_t lowlink[REAPER_KASKAD_MAX_NODES];
    size_t component_of[REAPER_KASKAD_MAX_NODES];
    size_t component_size[REAPER_KASKAD_MAX_NODES];
    size_t component_indegree[REAPER_KASKAD_MAX_NODES];
    size_t component_min_node[REAPER_KASKAD_MAX_NODES];
    size_t canonical_order[REAPER_KASKAD_MAX_NODES];
    size_t execution_order[REAPER_KASKAD_MAX_NODES];
    size_t stack[REAPER_KASKAD_MAX_NODES];
    size_t queue[REAPER_KASKAD_MAX_NODES];
    uint8_t on_stack[REAPER_KASKAD_MAX_NODES];
    uint8_t component_emitted[REAPER_KASKAD_MAX_NODES];
    uint8_t stale[REAPER_KASKAD_MAX_NODES];
    uint8_t adjacency[REAPER_KASKAD_MAX_NODES * REAPER_KASKAD_MAX_NODES];
    size_t stack_size;
    size_t component_count;
    size_t cyclic_component_count;
    size_t execution_count;
    uint64_t verified_epoch;
    const ReaperKaskadGraph *verified_graph;
} ReaperKaskadWorkspace;

int reaper_kaskad_domain_validate(
    const ReaperKaskadDomain *domain,
    ReaperKaskadError *error
);

int reaper_kaskad_domain_add(
    const ReaperKaskadDomain *domain,
    uint64_t left,
    uint64_t right,
    uint64_t *result,
    ReaperKaskadError *error
);

int reaper_kaskad_domain_compatible(
    const ReaperKaskadDomain *source,
    const ReaperKaskadDomain *target,
    ReaperKaskadTransfer *transfer,
    ReaperKaskadError *error
);

/*
 * Validate graph records, calculate strongly connected components and
 * produce a deterministic component/node execution order. Cycles are
 * accepted only when every member has an explicit step budget bounded by
 * its domain and a matching modular convergence descriptor. This validates
 * the contract; it does not prove arbitrary evaluator monotonicity.
 */
int reaper_kaskad_graph_analyze(
    const ReaperKaskadGraph *graph,
    ReaperKaskadWorkspace *workspace,
    ReaperKaskadError *error
);

/*
 * Return the INVALIDATE-edge closure rooted at source_uid in canonical
 * (strata, node_uid) order. new_epoch must be greater than graph->epoch.
 * On a short output buffer, out_count receives the required item count.
 */
int reaper_kaskad_invalidate(
    const ReaperKaskadGraph *graph,
    ReaperKaskadWorkspace *workspace,
    uint64_t source_uid,
    uint64_t new_epoch,
    uint64_t *out_uids,
    size_t out_capacity,
    size_t *out_count,
    ReaperKaskadError *error
);

/* Stable FNV-1a state fingerprint; this is not a cryptographic proof hash. */
int reaper_kaskad_state_hash(
    const ReaperKaskadGraph *graph,
    const ReaperKaskadWorkspace *workspace,
    uint64_t epoch,
    uint64_t *hash_out,
    ReaperKaskadError *error
);

#ifdef __cplusplus
}
#endif

#endif
