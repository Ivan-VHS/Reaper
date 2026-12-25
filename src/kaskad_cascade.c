#include "reaper/kaskad_cascade.h"

#include <stdio.h>
#include <string.h>

static int fail(
    ReaperKaskadError *error,
    ReaperKaskadStatus code,
    size_t item_index,
    const char *message
) {
    if (error != NULL) {
        error->code = code;
        error->item_index = item_index;
        (void)snprintf(error->message, sizeof error->message, "%s", message);
    }
    return 0;
}

static void clear_error(ReaperKaskadError *error) {
    if (error != NULL) {
        error->code = REAPER_KASKAD_OK;
        error->item_index = 0u;
        error->message[0] = '\0';
    }
}

static uint64_t add_mod(uint64_t left, uint64_t right, uint64_t modulus) {
    const uint64_t distance_to_wrap = modulus - right;
    return left >= distance_to_wrap
        ? left - distance_to_wrap
        : left + right;
}

static uint64_t multiply_mod(uint64_t left, uint64_t right, uint64_t modulus) {
    uint64_t result = 0u;
    left %= modulus;
    while (right != 0u) {
        if ((right & UINT64_C(1)) != 0u) {
            result = add_mod(result, left, modulus);
        }
        right >>= 1u;
        if (right != 0u) {
            left = add_mod(left, left, modulus);
        }
    }
    return result;
}

static uint64_t power_mod(uint64_t base, uint64_t exponent, uint64_t modulus) {
    uint64_t result = UINT64_C(1);
    base %= modulus;
    while (exponent != 0u) {
        if ((exponent & UINT64_C(1)) != 0u) {
            result = multiply_mod(result, base, modulus);
        }
        exponent >>= 1u;
        if (exponent != 0u) {
            base = multiply_mod(base, base, modulus);
        }
    }
    return result;
}

/* Deterministic Miller-Rabin bases for the complete uint64_t range. */
static int is_prime_u64(uint64_t value) {
    static const uint64_t small_primes[] = {
        UINT64_C(2), UINT64_C(3), UINT64_C(5), UINT64_C(7),
        UINT64_C(11), UINT64_C(13), UINT64_C(17), UINT64_C(19),
        UINT64_C(23), UINT64_C(29), UINT64_C(31), UINT64_C(37)
    };
    static const uint64_t witnesses[] = {
        UINT64_C(2), UINT64_C(325), UINT64_C(9375), UINT64_C(28178),
        UINT64_C(450775), UINT64_C(9780504), UINT64_C(1795265022)
    };

    if (value < UINT64_C(2)) {
        return 0;
    }
    for (size_t index = 0u;
         index < sizeof small_primes / sizeof small_primes[0];
         ++index) {
        const uint64_t prime = small_primes[index];
        if (value == prime) {
            return 1;
        }
        if (value % prime == 0u) {
            return 0;
        }
    }

    uint64_t odd_part = value - UINT64_C(1);
    uint32_t powers_of_two = 0u;
    while ((odd_part & UINT64_C(1)) == 0u) {
        odd_part >>= 1u;
        ++powers_of_two;
    }

    for (size_t index = 0u;
         index < sizeof witnesses / sizeof witnesses[0];
         ++index) {
        const uint64_t base = witnesses[index] % value;
        if (base == 0u) {
            continue;
        }

        uint64_t residue = power_mod(base, odd_part, value);
        if (residue == UINT64_C(1) || residue == value - UINT64_C(1)) {
            continue;
        }

        int reached_minus_one = 0;
        for (uint32_t round = 1u; round < powers_of_two; ++round) {
            residue = multiply_mod(residue, residue, value);
            if (residue == value - UINT64_C(1)) {
                reached_minus_one = 1;
                break;
            }
        }
        if (reached_minus_one == 0) {
            return 0;
        }
    }
    return 1;
}

int reaper_kaskad_domain_validate(
    const ReaperKaskadDomain *domain,
    ReaperKaskadError *error
) {
    clear_error(error);
    if (domain == NULL || domain->domain_id == 0u) {
        return fail(error, REAPER_KASKAD_ERROR_ARGUMENT, 0u,
                    "a non-null domain with a non-zero ID is required");
    }
    if (domain->max_cascade_iter == 0u) {
        return fail(error, REAPER_KASKAD_ERROR_DOMAIN, 0u,
                    "max_cascade_iter must be greater than zero");
    }

    switch (domain->kind) {
        case REAPER_KASKAD_DOMAIN_RING_ZM:
            if (domain->modulus < UINT64_C(2)) {
                return fail(error, REAPER_KASKAD_ERROR_DOMAIN, 0u,
                            "Z/mZ requires modulus >= 2");
            }
            return 1;

        case REAPER_KASKAD_DOMAIN_FIELD_GF:
            if (domain->degree != 1u) {
                return fail(error, REAPER_KASKAD_ERROR_UNSUPPORTED, 0u,
                            "GF(p^k) extension fields are not implemented in this slice");
            }
            if (!is_prime_u64(domain->modulus)) {
                return fail(error, REAPER_KASKAD_ERROR_DOMAIN, 0u,
                            "GF(p) requires a prime modulus");
            }
            return 1;

        case REAPER_KASKAD_DOMAIN_CUSTOM_NT:
            if (domain->axiom_hash == 0u) {
                return fail(error, REAPER_KASKAD_ERROR_DOMAIN, 0u,
                            "custom number theories require a non-zero axiom hash");
            }
            return 1;

        default:
            return fail(error, REAPER_KASKAD_ERROR_DOMAIN, 0u,
                        "unknown algebraic domain kind");
    }
}

int reaper_kaskad_domain_add(
    const ReaperKaskadDomain *domain,
    uint64_t left,
    uint64_t right,
    uint64_t *result,
    ReaperKaskadError *error
) {
    clear_error(error);
    if (result != NULL) {
        *result = 0u;
    }
    if (result == NULL) {
        return fail(error, REAPER_KASKAD_ERROR_ARGUMENT, 0u,
                    "result output is required");
    }
    if (!reaper_kaskad_domain_validate(domain, error)) {
        return 0;
    }
    if (domain->kind == REAPER_KASKAD_DOMAIN_CUSTOM_NT) {
        return fail(error, REAPER_KASKAD_ERROR_UNSUPPORTED, 0u,
                    "custom number-theory evaluators are not registered");
    }

    const uint64_t modulus = domain->modulus;
    *result = add_mod(left % modulus, right % modulus, modulus);
    clear_error(error);
    return 1;
}

int reaper_kaskad_domain_compatible(
    const ReaperKaskadDomain *source,
    const ReaperKaskadDomain *target,
    ReaperKaskadTransfer *transfer,
    ReaperKaskadError *error
) {
    clear_error(error);
    if (transfer != NULL) {
        *transfer = REAPER_KASKAD_TRANSFER_IDENTITY;
    }
    if (transfer == NULL) {
        return fail(error, REAPER_KASKAD_ERROR_ARGUMENT, 0u,
                    "transfer output is required");
    }
    if (!reaper_kaskad_domain_validate(source, error) ||
        !reaper_kaskad_domain_validate(target, error)) {
        return 0;
    }

    if (source->kind == REAPER_KASKAD_DOMAIN_CUSTOM_NT ||
        target->kind == REAPER_KASKAD_DOMAIN_CUSTOM_NT) {
        if (source->kind == target->kind &&
            source->domain_id == target->domain_id &&
            source->axiom_hash == target->axiom_hash) {
            *transfer = REAPER_KASKAD_TRANSFER_CUSTOM_IDENTITY;
            return 1;
        }
        return fail(error, REAPER_KASKAD_ERROR_DOMAIN_INCOMPATIBLE, 0u,
                    "custom domains require the same ID and axiom hash");
    }

    if (source->kind != target->kind) {
        return fail(error, REAPER_KASKAD_ERROR_DOMAIN_INCOMPATIBLE, 0u,
                    "ring and field domains require an explicit conversion");
    }
    if (source->modulus == target->modulus) {
        *transfer = REAPER_KASKAD_TRANSFER_IDENTITY;
        return 1;
    }
    if (target->modulus % source->modulus == 0u) {
        *transfer = REAPER_KASKAD_TRANSFER_LIFT;
        return 1;
    }
    if (source->modulus % target->modulus == 0u) {
        *transfer = REAPER_KASKAD_TRANSFER_PROJECT;
        return 1;
    }
    return fail(error, REAPER_KASKAD_ERROR_DOMAIN_INCOMPATIBLE, 0u,
                "moduli require divisibility or an explicit conversion");
}

static size_t find_node_index(
    const ReaperKaskadGraph *graph,
    uint64_t node_uid
) {
    for (size_t index = 0u; index < graph->node_count; ++index) {
        if (graph->nodes[index].node_uid == node_uid) {
            return index;
        }
    }
    return SIZE_MAX;
}

static const ReaperKaskadDomain *find_domain(
    const ReaperKaskadGraph *graph,
    uint64_t domain_id
) {
    for (size_t index = 0u; index < graph->domain_count; ++index) {
        if (graph->domains[index].domain_id == domain_id) {
            return &graph->domains[index];
        }
    }
    return NULL;
}

static int node_before(
    const ReaperKaskadNode *left,
    const ReaperKaskadNode *right
) {
    if (left->strata != right->strata) {
        return left->strata < right->strata;
    }
    return left->node_uid < right->node_uid;
}

static int edges_equal(
    const ReaperKaskadEdge *left,
    const ReaperKaskadEdge *right
) {
    return left->from_uid == right->from_uid &&
           left->to_uid == right->to_uid &&
           left->kind == right->kind &&
           left->domain_id == right->domain_id &&
           left->modulus == right->modulus &&
           left->residue == right->residue;
}

static void strong_connect(
    const ReaperKaskadGraph *graph,
    ReaperKaskadWorkspace *workspace,
    size_t vertex,
    size_t *next_index
) {
    const size_t count = graph->node_count;
    workspace->discovery_index[vertex] = *next_index;
    workspace->lowlink[vertex] = *next_index;
    ++(*next_index);
    workspace->stack[workspace->stack_size++] = vertex;
    workspace->on_stack[vertex] = 1u;

    for (size_t order_index = 0u; order_index < count; ++order_index) {
        const size_t target = workspace->canonical_order[order_index];
        if (workspace->adjacency[vertex * count + target] == 0u) {
            continue;
        }

        if (workspace->discovery_index[target] == SIZE_MAX) {
            strong_connect(graph, workspace, target, next_index);
            if (workspace->lowlink[target] < workspace->lowlink[vertex]) {
                workspace->lowlink[vertex] = workspace->lowlink[target];
            }
        } else if (workspace->on_stack[target] != 0u &&
                   workspace->discovery_index[target] < workspace->lowlink[vertex]) {
            workspace->lowlink[vertex] = workspace->discovery_index[target];
        }
    }

    if (workspace->lowlink[vertex] == workspace->discovery_index[vertex]) {
        const size_t component = workspace->component_count++;
        for (;;) {
            const size_t member = workspace->stack[--workspace->stack_size];
            workspace->on_stack[member] = 0u;
            workspace->component_of[member] = component;
            ++workspace->component_size[component];
            if (member == vertex) {
                break;
            }
        }
    }
}

static int validate_graph_shape(
    const ReaperKaskadGraph *graph,
    ReaperKaskadError *error
) {
    if (graph == NULL || graph->nodes == NULL || graph->node_count == 0u) {
        return fail(error, REAPER_KASKAD_ERROR_ARGUMENT, 0u,
                    "graph and a non-empty node array are required");
    }
    if (graph->node_count > REAPER_KASKAD_MAX_NODES ||
        graph->edge_count > REAPER_KASKAD_MAX_EDGES ||
        graph->domain_count > REAPER_KASKAD_MAX_DOMAINS) {
        return fail(error, REAPER_KASKAD_ERROR_CAPACITY, 0u,
                    "graph exceeds a fixed Kaskad capacity");
    }
    if ((graph->edge_count != 0u && graph->edges == NULL) ||
        (graph->domain_count != 0u && graph->domains == NULL)) {
        return fail(error, REAPER_KASKAD_ERROR_ARGUMENT, 0u,
                    "non-empty edge and domain arrays require storage");
    }
    return 1;
}

int reaper_kaskad_graph_analyze(
    const ReaperKaskadGraph *graph,
    ReaperKaskadWorkspace *workspace,
    ReaperKaskadError *error
) {
    clear_error(error);
    if (workspace != NULL) {
        (void)memset(workspace, 0, sizeof *workspace);
    }
    if (workspace == NULL) {
        return fail(error, REAPER_KASKAD_ERROR_WORKSPACE, 0u,
                    "caller-owned cascade workspace is required");
    }
    if (!validate_graph_shape(graph, error)) {
        return 0;
    }

    for (size_t index = 0u; index < graph->domain_count; ++index) {
        if (!reaper_kaskad_domain_validate(&graph->domains[index], error)) {
            if (error != NULL) {
                error->item_index = index;
            }
            return 0;
        }
        for (size_t prior = 0u; prior < index; ++prior) {
            if (graph->domains[prior].domain_id == graph->domains[index].domain_id) {
                return fail(error, REAPER_KASKAD_ERROR_DOMAIN, index,
                            "domain identifiers must be unique");
            }
        }
    }

    for (size_t index = 0u; index < graph->node_count; ++index) {
        const ReaperKaskadNode *node = &graph->nodes[index];
        if (node->node_uid == 0u) {
            return fail(error, REAPER_KASKAD_ERROR_ARGUMENT, index,
                        "node_uid must be non-zero");
        }
        if (node->domain_id != 0u && find_domain(graph, node->domain_id) == NULL) {
            return fail(error, REAPER_KASKAD_ERROR_DOMAIN, index,
                        "node references an unknown algebraic domain");
        }
        for (size_t prior = 0u; prior < index; ++prior) {
            if (graph->nodes[prior].node_uid == node->node_uid) {
                return fail(error, REAPER_KASKAD_ERROR_DUPLICATE_NODE, index,
                            "node identifiers must be unique");
            }
        }
        workspace->canonical_order[index] = index;
        workspace->discovery_index[index] = SIZE_MAX;
        workspace->component_of[index] = SIZE_MAX;
    }

    const size_t count = graph->node_count;
    for (size_t index = 1u; index < count; ++index) {
        const size_t key = workspace->canonical_order[index];
        size_t position = index;
        while (position > 0u &&
               node_before(&graph->nodes[key],
                           &graph->nodes[workspace->canonical_order[position - 1u]])) {
            workspace->canonical_order[position] =
                workspace->canonical_order[position - 1u];
            --position;
        }
        workspace->canonical_order[position] = key;
    }

    for (size_t index = 0u; index < graph->edge_count; ++index) {
        const ReaperKaskadEdge *edge = &graph->edges[index];
        if (edge->kind < REAPER_KASKAD_EDGE_DATA ||
            edge->kind > REAPER_KASKAD_EDGE_FALLBACK) {
            return fail(error, REAPER_KASKAD_ERROR_EDGE_KIND, index,
                        "edge kind is outside the versioned edge set");
        }

        const size_t from_index = find_node_index(graph, edge->from_uid);
        const size_t to_index = find_node_index(graph, edge->to_uid);
        if (from_index == SIZE_MAX || to_index == SIZE_MAX) {
            return fail(error, REAPER_KASKAD_ERROR_EDGE_ENDPOINT, index,
                        "edge endpoint references an unknown node");
        }

        for (size_t prior = 0u; prior < index; ++prior) {
            if (edges_equal(&graph->edges[prior], edge)) {
                return fail(error, REAPER_KASKAD_ERROR_DUPLICATE_EDGE, index,
                            "duplicate edge records are not canonical");
            }
        }

        if (edge->kind == REAPER_KASKAD_EDGE_MOD_RESIDUE) {
            const ReaperKaskadDomain *domain = find_domain(graph, edge->domain_id);
            if (domain == NULL ||
                graph->nodes[from_index].domain_id != edge->domain_id ||
                graph->nodes[to_index].domain_id != edge->domain_id ||
                (domain->kind != REAPER_KASKAD_DOMAIN_RING_ZM &&
                 !(domain->kind == REAPER_KASKAD_DOMAIN_FIELD_GF &&
                   domain->degree == 1u))) {
                return fail(error, REAPER_KASKAD_ERROR_DOMAIN, index,
                            "MOD_RESIDUE endpoints must share a finite modular domain");
            }
            if (edge->modulus < UINT64_C(2) ||
                domain->modulus % edge->modulus != 0u ||
                edge->residue >= edge->modulus) {
                return fail(error, REAPER_KASKAD_ERROR_RESIDUE, index,
                            "residue must be canonical under a divisor of the domain modulus");
            }
        } else if (edge->domain_id != 0u || edge->modulus != 0u ||
                   edge->residue != 0u) {
            return fail(error, REAPER_KASKAD_ERROR_RESIDUE, index,
                        "only MOD_RESIDUE edges may carry modular constraints");
        }

        workspace->adjacency[from_index * count + to_index] = 1u;
    }

    size_t next_index = 0u;
    for (size_t order_index = 0u; order_index < count; ++order_index) {
        const size_t node_index = workspace->canonical_order[order_index];
        if (workspace->discovery_index[node_index] == SIZE_MAX) {
            strong_connect(graph, workspace, node_index, &next_index);
        }
    }

    for (size_t component = 0u;
         component < workspace->component_count;
         ++component) {
        int cyclic = workspace->component_size[component] > 1u;
        if (cyclic == 0) {
            for (size_t index = 0u; index < count; ++index) {
                if (workspace->component_of[index] == component &&
                    workspace->adjacency[index * count + index] != 0u) {
                    cyclic = 1;
                    break;
                }
            }
        }
        if (cyclic == 0) {
            continue;
        }

        ++workspace->cyclic_component_count;
        for (size_t index = 0u; index < count; ++index) {
            if (workspace->component_of[index] != component) {
                continue;
            }
            const ReaperKaskadNode *node = &graph->nodes[index];
            const ReaperKaskadDomain *domain = find_domain(graph, node->domain_id);
            if (domain == NULL ||
                (domain->kind != REAPER_KASKAD_DOMAIN_RING_ZM &&
                 !(domain->kind == REAPER_KASKAD_DOMAIN_FIELD_GF &&
                   domain->degree == 1u)) ||
                node->step_budget == 0u ||
                node->step_budget > domain->max_cascade_iter ||
                node->convergence_modulus != domain->modulus ||
                node->convergence_modulus < UINT64_C(2)) {
                return fail(error, REAPER_KASKAD_ERROR_UNBOUNDED_CYCLE, index,
                            "cyclic SCC needs a bounded step budget and matching modular convergence domain");
            }
        }
    }

    for (size_t component = 0u;
         component < workspace->component_count;
         ++component) {
        workspace->component_min_node[component] = SIZE_MAX;
    }
    for (size_t index = 0u; index < count; ++index) {
        const size_t component = workspace->component_of[index];
        const size_t current_min = workspace->component_min_node[component];
        if (current_min == SIZE_MAX ||
            node_before(&graph->nodes[index], &graph->nodes[current_min])) {
            workspace->component_min_node[component] = index;
        }
    }

    for (size_t index = 0u; index < graph->edge_count; ++index) {
        const size_t from_index = find_node_index(graph, graph->edges[index].from_uid);
        const size_t to_index = find_node_index(graph, graph->edges[index].to_uid);
        const size_t from_component = workspace->component_of[from_index];
        const size_t to_component = workspace->component_of[to_index];
        if (from_component != to_component) {
            ++workspace->component_indegree[to_component];
        }
    }

    for (size_t emitted = 0u;
         emitted < workspace->component_count;
         ++emitted) {
        size_t selected = SIZE_MAX;
        for (size_t component = 0u;
             component < workspace->component_count;
             ++component) {
            if (workspace->component_emitted[component] != 0u ||
                workspace->component_indegree[component] != 0u) {
                continue;
            }
            if (selected == SIZE_MAX ||
                node_before(
                    &graph->nodes[workspace->component_min_node[component]],
                    &graph->nodes[workspace->component_min_node[selected]])) {
                selected = component;
            }
        }
        if (selected == SIZE_MAX) {
            return fail(error, REAPER_KASKAD_ERROR_WORKSPACE, emitted,
                        "SCC condensation graph could not be topologically ordered");
        }

        workspace->component_emitted[selected] = 1u;
        for (size_t order_index = 0u; order_index < count; ++order_index) {
            const size_t node_index = workspace->canonical_order[order_index];
            if (workspace->component_of[node_index] == selected) {
                workspace->execution_order[workspace->execution_count++] = node_index;
            }
        }

        for (size_t edge_index = 0u; edge_index < graph->edge_count; ++edge_index) {
            const size_t from_index =
                find_node_index(graph, graph->edges[edge_index].from_uid);
            const size_t to_index =
                find_node_index(graph, graph->edges[edge_index].to_uid);
            const size_t from_component = workspace->component_of[from_index];
            const size_t to_component = workspace->component_of[to_index];
            if (from_component == selected && to_component != selected) {
                --workspace->component_indegree[to_component];
            }
        }
    }

    workspace->verified_epoch = graph->epoch;
    workspace->verified_graph = graph;
    clear_error(error);
    return 1;
}

int reaper_kaskad_invalidate(
    const ReaperKaskadGraph *graph,
    ReaperKaskadWorkspace *workspace,
    uint64_t source_uid,
    uint64_t new_epoch,
    uint64_t *out_uids,
    size_t out_capacity,
    size_t *out_count,
    ReaperKaskadError *error
) {
    clear_error(error);
    if (out_count != NULL) {
        *out_count = 0u;
    }
    if (graph == NULL || workspace == NULL || out_count == NULL) {
        return fail(error, REAPER_KASKAD_ERROR_ARGUMENT, 0u,
                    "graph, workspace and output count are required");
    }
    if (workspace->verified_graph != graph ||
        workspace->verified_epoch != graph->epoch) {
        return fail(error, REAPER_KASKAD_ERROR_STALE_WORKSPACE, 0u,
                    "invalidation requires a workspace verified for this graph epoch");
    }
    if (new_epoch <= graph->epoch) {
        return fail(error, REAPER_KASKAD_ERROR_EPOCH, 0u,
                    "invalidation epoch must advance monotonically");
    }

    const size_t start = find_node_index(graph, source_uid);
    if (start == SIZE_MAX) {
        return fail(error, REAPER_KASKAD_ERROR_EDGE_ENDPOINT, 0u,
                    "invalidation source node does not exist");
    }

    (void)memset(workspace->stale, 0, graph->node_count);
    size_t head = 0u;
    size_t tail = 0u;
    workspace->stale[start] = 1u;
    workspace->queue[tail++] = start;

    while (head < tail) {
        const size_t current = workspace->queue[head++];
        const uint64_t current_uid = graph->nodes[current].node_uid;
        for (size_t edge_index = 0u; edge_index < graph->edge_count; ++edge_index) {
            const ReaperKaskadEdge *edge = &graph->edges[edge_index];
            if (edge->kind != REAPER_KASKAD_EDGE_INVALIDATE ||
                edge->from_uid != current_uid) {
                continue;
            }
            const size_t target = find_node_index(graph, edge->to_uid);
            if (target != SIZE_MAX && workspace->stale[target] == 0u) {
                workspace->stale[target] = 1u;
                workspace->queue[tail++] = target;
            }
        }
    }

    size_t required = 0u;
    for (size_t index = 0u; index < graph->node_count; ++index) {
        if (workspace->stale[index] != 0u) {
            ++required;
        }
    }
    *out_count = required;
    if (required > out_capacity || (required != 0u && out_uids == NULL)) {
        return fail(error, REAPER_KASKAD_ERROR_BUFFER, required,
                    "invalidation output buffer is smaller than the closure");
    }

    size_t output_index = 0u;
    for (size_t order_index = 0u;
         order_index < graph->node_count;
         ++order_index) {
        const size_t node_index = workspace->canonical_order[order_index];
        if (workspace->stale[node_index] != 0u) {
            out_uids[output_index++] = graph->nodes[node_index].node_uid;
        }
    }
    clear_error(error);
    return 1;
}

static uint64_t hash_byte(uint64_t hash, uint8_t value) {
    hash ^= (uint64_t)value;
    return hash * UINT64_C(1099511628211);
}

static uint64_t hash_u64(uint64_t hash, uint64_t value) {
    for (uint32_t shift = 0u; shift < 64u; shift += 8u) {
        hash = hash_byte(hash, (uint8_t)(value >> shift));
    }
    return hash;
}

int reaper_kaskad_state_hash(
    const ReaperKaskadGraph *graph,
    const ReaperKaskadWorkspace *workspace,
    uint64_t epoch,
    uint64_t *hash_out,
    ReaperKaskadError *error
) {
    clear_error(error);
    if (hash_out != NULL) {
        *hash_out = 0u;
    }
    if (graph == NULL || workspace == NULL || hash_out == NULL) {
        return fail(error, REAPER_KASKAD_ERROR_ARGUMENT, 0u,
                    "graph, verified workspace and hash output are required");
    }
    if (workspace->verified_graph != graph ||
        workspace->verified_epoch != graph->epoch) {
        return fail(error, REAPER_KASKAD_ERROR_STALE_WORKSPACE, 0u,
                    "state hashing requires a workspace verified for this graph epoch");
    }

    uint64_t hash = UINT64_C(14695981039346656037);
    hash = hash_u64(hash, epoch);
    hash = hash_u64(hash, (uint64_t)graph->node_count);
    for (size_t order_index = 0u;
         order_index < graph->node_count;
         ++order_index) {
        const size_t node_index = workspace->canonical_order[order_index];
        const ReaperKaskadNode *node = &graph->nodes[node_index];
        hash = hash_u64(hash, node->node_uid);
        hash = hash_u64(hash, (uint64_t)node->strata);
        hash = hash_u64(hash, node->domain_id);
        hash = hash_u64(hash, node->state_value);
        hash = hash_u64(hash, (uint64_t)node->step_budget);
        hash = hash_u64(hash, node->convergence_modulus);
    }
    *hash_out = hash;
    clear_error(error);
    return 1;
}
