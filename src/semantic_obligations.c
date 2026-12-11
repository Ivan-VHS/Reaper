#include "reaper/semantic_obligations.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define REAPER_SEMANTIC_MAX_FUNCTIONS 4096u
#define REAPER_SEMANTIC_MAX_CALL_EDGES 65536u
#define REAPER_SEMANTIC_MAX_REGIONS 16384u
#define REAPER_SEMANTIC_MAX_RESOURCES 16384u
#define REAPER_SEMANTIC_MAX_OWNERSHIP_EVENTS 65536u

typedef struct {
    uint32_t id;
    uint32_t resource_id;
    uint32_t region_id;
    uint8_t is_mutable;
    uint8_t active;
} BorrowRecord;

static int reject(
    ReaperSemanticError *error,
    ReaperSemanticErrorCode code,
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

static void clear_error(ReaperSemanticError *error) {
    if (error != NULL) {
        error->code = REAPER_SEMANTIC_ERROR_NONE;
        error->item_index = 0u;
        error->message[0] = '\0';
    }
}

static int bounded_count(size_t count, size_t maximum, size_t element_size) {
    return count <= maximum && (count == 0u || count <= SIZE_MAX / element_size);
}

static size_t find_function_index(
    const ReaperSemanticContract *contract,
    uint32_t function_id
) {
    for (size_t index = 0u; index < contract->function_count; ++index) {
        if (contract->functions[index].id == function_id) return index;
    }
    return SIZE_MAX;
}

static size_t find_region_index(
    const ReaperSemanticContract *contract,
    uint32_t region_id
) {
    for (size_t index = 0u; index < contract->region_count; ++index) {
        if (contract->regions[index].id == region_id) return index;
    }
    return SIZE_MAX;
}

static size_t find_resource_index(
    const ReaperSemanticContract *contract,
    uint32_t resource_id
) {
    for (size_t index = 0u; index < contract->resource_count; ++index) {
        if (contract->resources[index].id == resource_id) return index;
    }
    return SIZE_MAX;
}

static int contains_ascii_case_insensitive(const char *text, const char *needle) {
    if (text == NULL || needle == NULL || needle[0] == '\0') return 0;
    const size_t needle_length = strlen(needle);
    for (const char *start = text; *start != '\0'; ++start) {
        size_t offset = 0u;
        while (offset < needle_length && start[offset] != '\0') {
            char left = start[offset];
            char right = needle[offset];
            if (left >= 'A' && left <= 'Z') left = (char)(left - 'A' + 'a');
            if (right >= 'A' && right <= 'Z') right = (char)(right - 'A' + 'a');
            if (left != right) break;
            ++offset;
        }
        if (offset == needle_length) return 1;
    }
    return 0;
}

static int verify_target(
    const ReaperSemanticTarget *target,
    ReaperSemanticError *error
) {
    if (target->target_triple == NULL || target->target_triple[0] == '\0' ||
        strlen(target->target_triple) > 256u ||
        target->abi_version != REAPER_SEMANTIC_OBLIGATIONS_VERSION ||
        (target->pointer_size != 4u && target->pointer_size != 8u && target->pointer_size != 16u) ||
        target->pointer_alignment == 0u ||
        (target->pointer_alignment & (target->pointer_alignment - 1u)) != 0u ||
        target->pointer_alignment > target->pointer_size) {
        return reject(error, REAPER_SEMANTIC_ERROR_TARGET, 0u,
                      "target ABI version, pointer size or pointer alignment is invalid");
    }
    if (target->calling_convention == REAPER_SEMANTIC_ABI_DABI64) {
        if (target->pointer_size != 8u || target->pointer_alignment != 8u ||
            (!contains_ascii_case_insensitive(target->target_triple, "x86_64") &&
             !contains_ascii_case_insensitive(target->target_triple, "amd64"))) {
            return reject(error, REAPER_SEMANTIC_ERROR_TARGET, 0u,
                          "DABI64 v1 requires x86-64 with 8-byte pointers and alignment");
        }
    } else if (target->calling_convention != REAPER_SEMANTIC_ABI_HOST_C) {
        return reject(error, REAPER_SEMANTIC_ERROR_TARGET, 0u,
                      "unsupported target calling convention");
    }
    return 1;
}

static int verify_budget(
    const ReaperSemanticBudget *budget,
    ReaperSemanticError *error
) {
    if (budget->estimated_steps > budget->max_steps ||
        budget->estimated_memory_bytes > budget->max_memory_bytes ||
        budget->estimated_wall_time_ms > budget->max_wall_time_ms ||
        budget->estimated_child_processes > budget->max_child_processes) {
        return reject(error, REAPER_SEMANTIC_ERROR_BUDGET, 0u,
                      "estimated resource usage exceeds a declared budget ceiling");
    }
    return 1;
}

static int verify_call_graph(
    const ReaperSemanticContract *contract,
    uint32_t *inferred,
    ReaperSemanticError *error
) {
    size_t total_edges = 0u;
    for (size_t index = 0u; index < contract->function_count; ++index) {
        const ReaperSemanticFunction *function = &contract->functions[index];
        if (function->id == REAPER_SEMANTIC_NO_ID) {
            return reject(error, REAPER_SEMANTIC_ERROR_MODULE, index,
                          "function identifier uses the reserved no-ID value");
        }
        if ((function->direct_effects & ~((uint32_t)REAPER_EFFECT_ALL)) != 0u ||
            (function->declared_effects & ~((uint32_t)REAPER_EFFECT_ALL)) != 0u) {
            return reject(error, REAPER_SEMANTIC_ERROR_EFFECT, index,
                          "function contains an unknown effect bit");
        }
        if (function->callee_count != 0u && function->callees == NULL) {
            return reject(error, REAPER_SEMANTIC_ERROR_CALL, index,
                          "non-empty call list requires a callee array");
        }
        if (function->callee_count > REAPER_SEMANTIC_MAX_CALL_EDGES - total_edges) {
            return reject(error, REAPER_SEMANTIC_ERROR_CALL, index,
                          "call graph exceeds its bounded edge count");
        }
        total_edges += function->callee_count;
        inferred[index] = function->direct_effects;
        for (size_t prior = 0u; prior < index; ++prior) {
            if (contract->functions[prior].id == function->id) {
                return reject(error, REAPER_SEMANTIC_ERROR_MODULE, index,
                              "function identifiers must be unique");
            }
        }
        for (size_t edge = 0u; edge < function->callee_count; ++edge) {
            if (find_function_index(contract, function->callees[edge]) == SIZE_MAX) {
                return reject(error, REAPER_SEMANTIC_ERROR_CALL, edge,
                              "call graph references an unknown function");
            }
            for (size_t earlier = 0u; earlier < edge; ++earlier) {
                if (function->callees[earlier] == function->callees[edge]) {
                    return reject(error, REAPER_SEMANTIC_ERROR_CALL, edge,
                                  "duplicate call edge is not canonical");
                }
            }
        }
    }

    /* Effects only grow; a finite 8-bit lattice converges within 8*V rounds. */
    const size_t maximum_rounds = contract->function_count * 8u + 1u;
    int changed = 1;
    size_t rounds = 0u;
    while (changed && rounds < maximum_rounds) {
        changed = 0;
        ++rounds;
        for (size_t index = 0u; index < contract->function_count; ++index) {
            const ReaperSemanticFunction *function = &contract->functions[index];
            uint32_t expanded = inferred[index];
            for (size_t edge = 0u; edge < function->callee_count; ++edge) {
                const size_t callee_index = find_function_index(contract, function->callees[edge]);
                expanded |= inferred[callee_index];
            }
            if (expanded != inferred[index]) {
                inferred[index] = expanded;
                changed = 1;
            }
        }
    }
    if (changed) {
        return reject(error, REAPER_SEMANTIC_ERROR_CALL, 0u,
                      "transitive effect analysis did not reach its finite fixed point");
    }

    for (size_t index = 0u; index < contract->function_count; ++index) {
        const uint32_t missing = inferred[index] & ~contract->functions[index].declared_effects;
        if (missing != 0u) {
            return reject(error, REAPER_SEMANTIC_ERROR_UNDECLARED_EFFECT, index,
                          "function does not declare all transitive effects");
        }
        if ((inferred[index] & ~contract->granted_effects) != 0u) {
            return reject(error, REAPER_SEMANTIC_ERROR_CAPABILITY, index,
                          "function requires an effect without a granted capability");
        }
    }
    return 1;
}

static int region_is_descendant(
    const ReaperSemanticContract *contract,
    uint32_t ancestor_id,
    uint32_t region_id
) {
    size_t current = find_region_index(contract, region_id);
    for (size_t depth = 0u; current != SIZE_MAX && depth <= contract->region_count; ++depth) {
        const ReaperSemanticRegion *region = &contract->regions[current];
        if (region->id == ancestor_id) return 1;
        if (region->parent_id == REAPER_SEMANTIC_NO_ID) return 0;
        current = find_region_index(contract, region->parent_id);
    }
    return 0;
}

static int verify_regions(
    const ReaperSemanticContract *contract,
    ReaperSemanticError *error
) {
    for (size_t index = 0u; index < contract->region_count; ++index) {
        const ReaperSemanticRegion *region = &contract->regions[index];
        for (size_t prior = 0u; prior < index; ++prior) {
            if (contract->regions[prior].id == region->id) {
                return reject(error, REAPER_SEMANTIC_ERROR_REGION, index,
                              "region identifiers must be unique");
            }
        }
        if (region->id == REAPER_SEMANTIC_NO_ID) {
            return reject(error, REAPER_SEMANTIC_ERROR_REGION, index,
                          "region identifier uses the reserved no-ID value");
        }
        if (region->parent_id != REAPER_SEMANTIC_NO_ID &&
            find_region_index(contract, region->parent_id) == SIZE_MAX) {
            return reject(error, REAPER_SEMANTIC_ERROR_REGION, index,
                          "region references an unknown parent");
        }
        size_t current = index;
        for (size_t depth = 0u; depth <= contract->region_count; ++depth) {
            const uint32_t parent_id = contract->regions[current].parent_id;
            if (parent_id == REAPER_SEMANTIC_NO_ID) break;
            current = find_region_index(contract, parent_id);
            if (current == index) {
                return reject(error, REAPER_SEMANTIC_ERROR_REGION, index,
                              "memory region hierarchy contains a cycle");
            }
            if (current == SIZE_MAX || depth == contract->region_count) {
                return reject(error, REAPER_SEMANTIC_ERROR_REGION, index,
                              "memory region hierarchy is cyclic or incomplete");
            }
        }
    }
    return 1;
}

static size_t find_borrow_index(const BorrowRecord *borrows, size_t count, uint32_t id) {
    for (size_t index = 0u; index < count; ++index) {
        if (borrows[index].id == id) return index;
    }
    return SIZE_MAX;
}

static int resource_has_active_borrow(
    const BorrowRecord *borrows,
    size_t borrow_count,
    uint32_t resource_id,
    int mutable_only
) {
    for (size_t index = 0u; index < borrow_count; ++index) {
        if (borrows[index].active != 0u && borrows[index].resource_id == resource_id &&
            (!mutable_only || borrows[index].is_mutable != 0u)) return 1;
    }
    return 0;
}

static int verify_ownership(
    const ReaperSemanticContract *contract,
    ReaperSemanticError *error
) {
    unsigned char *states = NULL;
    BorrowRecord *borrows = NULL;
    size_t borrow_count = 0u;
    int valid = 0;

    if (!verify_regions(contract, error)) return 0;
    if (contract->resource_count != 0u) {
        states = (unsigned char *)calloc(contract->resource_count, sizeof *states);
        if (states == NULL) {
            return reject(error, REAPER_SEMANTIC_ERROR_MEMORY, 0u,
                          "cannot allocate bounded resource-state table");
        }
    }
    if (contract->ownership_event_count != 0u) {
        borrows = (BorrowRecord *)calloc(contract->ownership_event_count, sizeof *borrows);
        if (borrows == NULL) {
            free(states);
            return reject(error, REAPER_SEMANTIC_ERROR_MEMORY, 0u,
                          "cannot allocate bounded borrow-state table");
        }
    }

    for (size_t index = 0u; index < contract->resource_count; ++index) {
        const ReaperSemanticResource *resource = &contract->resources[index];
        if (resource->id == REAPER_SEMANTIC_NO_ID ||
            resource->region_id == REAPER_SEMANTIC_NO_ID) {
            (void)reject(error, REAPER_SEMANTIC_ERROR_OWNERSHIP, index,
                         "resource identifier or region uses the reserved no-ID value");
            goto cleanup;
        }
        if (resource->ownership != REAPER_SEMANTIC_OWNED &&
            resource->ownership != REAPER_SEMANTIC_BORROWED) {
            (void)reject(error, REAPER_SEMANTIC_ERROR_OWNERSHIP, index,
                         "resource ownership must be owned or borrowed");
            goto cleanup;
        }
        if (resource->must_consume > 1u || resource->mutable_access > 1u ||
            (resource->ownership == REAPER_SEMANTIC_BORROWED && resource->must_consume != 0u)) {
            (void)reject(error, REAPER_SEMANTIC_ERROR_OWNERSHIP, index,
                         "borrowed resources cannot carry an owner drop obligation");
            goto cleanup;
        }
        if (find_region_index(contract, resource->region_id) == SIZE_MAX) {
            (void)reject(error, REAPER_SEMANTIC_ERROR_REGION, index,
                         "resource references an unknown memory region");
            goto cleanup;
        }
        for (size_t prior = 0u; prior < index; ++prior) {
            if (contract->resources[prior].id == resource->id) {
                (void)reject(error, REAPER_SEMANTIC_ERROR_OWNERSHIP, index,
                             "resource identifiers must be unique");
                goto cleanup;
            }
        }
    }

    for (size_t index = 0u; index < contract->ownership_event_count; ++index) {
        const ReaperSemanticOwnershipEvent *event = &contract->ownership_events[index];
        const size_t resource_index = find_resource_index(contract, event->resource_id);
        if (resource_index == SIZE_MAX) {
            (void)reject(error, REAPER_SEMANTIC_ERROR_OWNERSHIP, index,
                         "ownership event references an unknown resource");
            goto cleanup;
        }
        const ReaperSemanticResource *resource = &contract->resources[resource_index];
        if (states[resource_index] != 0u) {
            (void)reject(error, REAPER_SEMANTIC_ERROR_OWNERSHIP, index,
                         states[resource_index] == 1u ? "resource is used after move" :
                         "resource is used after drop");
            goto cleanup;
        }

        switch (event->operation) {
        case REAPER_SEMANTIC_BORROW_READ:
        case REAPER_SEMANTIC_BORROW_WRITE: {
            if (event->borrow_id == REAPER_SEMANTIC_NO_ID ||
                event->region_id != REAPER_SEMANTIC_NO_ID) {
                (void)reject(error, REAPER_SEMANTIC_ERROR_OWNERSHIP, index,
                             "borrow access requires only an active borrow identifier");
                goto cleanup;
            }
            const size_t borrow_index = find_borrow_index(borrows, borrow_count, event->borrow_id);
            if (borrow_index == SIZE_MAX || borrows[borrow_index].active == 0u ||
                borrows[borrow_index].resource_id != resource->id) {
                (void)reject(error, REAPER_SEMANTIC_ERROR_OWNERSHIP, index,
                             "borrow access requires an active borrow of this resource");
                goto cleanup;
            }
            if (event->operation == REAPER_SEMANTIC_BORROW_WRITE &&
                borrows[borrow_index].is_mutable == 0u) {
                (void)reject(error, REAPER_SEMANTIC_ERROR_OWNERSHIP, index,
                             "borrow write requires an exclusive mutable borrow");
                goto cleanup;
            }
            break;
        }
        case REAPER_SEMANTIC_BORROW_SHARED:
        case REAPER_SEMANTIC_BORROW_MUT: {
            if (event->borrow_id == REAPER_SEMANTIC_NO_ID ||
                event->region_id == REAPER_SEMANTIC_NO_ID) {
                (void)reject(error, REAPER_SEMANTIC_ERROR_OWNERSHIP, index,
                             "borrow event requires a borrow identifier and region");
                goto cleanup;
            }
            if (find_borrow_index(borrows, borrow_count, event->borrow_id) != SIZE_MAX) {
                (void)reject(error, REAPER_SEMANTIC_ERROR_OWNERSHIP, index,
                             "borrow identifiers must never be reused");
                goto cleanup;
            }
            if (!region_is_descendant(contract, resource->region_id, event->region_id)) {
                (void)reject(error, REAPER_SEMANTIC_ERROR_REGION, index,
                             "borrow region must be nested inside the resource region");
                goto cleanup;
            }
            if (event->operation == REAPER_SEMANTIC_BORROW_MUT) {
                if (resource->ownership == REAPER_SEMANTIC_BORROWED &&
                    resource->mutable_access == 0u) {
                    (void)reject(error, REAPER_SEMANTIC_ERROR_OWNERSHIP, index,
                                 "shared borrowed resource cannot be mutably reborrowed");
                    goto cleanup;
                }
                if (resource_has_active_borrow(borrows, borrow_count, resource->id, 0)) {
                    (void)reject(error, REAPER_SEMANTIC_ERROR_OWNERSHIP, index,
                                 "mutable borrow requires exclusive access");
                    goto cleanup;
                }
            } else if (resource_has_active_borrow(borrows, borrow_count, resource->id, 1)) {
                (void)reject(error, REAPER_SEMANTIC_ERROR_OWNERSHIP, index,
                             "shared borrow conflicts with an active mutable borrow");
                goto cleanup;
            }
            borrows[borrow_count].id = event->borrow_id;
            borrows[borrow_count].resource_id = resource->id;
            borrows[borrow_count].region_id = event->region_id;
            borrows[borrow_count].is_mutable =
                (uint8_t)(event->operation == REAPER_SEMANTIC_BORROW_MUT);
            borrows[borrow_count].active = 1u;
            ++borrow_count;
            break;
        }
        case REAPER_SEMANTIC_END_BORROW: {
            if (event->borrow_id == REAPER_SEMANTIC_NO_ID ||
                event->region_id != REAPER_SEMANTIC_NO_ID) {
                (void)reject(error, REAPER_SEMANTIC_ERROR_OWNERSHIP, index,
                             "end-borrow event requires only an existing borrow identifier");
                goto cleanup;
            }
            const size_t borrow_index = find_borrow_index(borrows, borrow_count, event->borrow_id);
            if (borrow_index == SIZE_MAX || borrows[borrow_index].active == 0u ||
                borrows[borrow_index].resource_id != resource->id) {
                (void)reject(error, REAPER_SEMANTIC_ERROR_OWNERSHIP, index,
                             "borrow is unknown, already ended or belongs to another resource");
                goto cleanup;
            }
            borrows[borrow_index].active = 0u;
            break;
        }
        case REAPER_SEMANTIC_READ:
        case REAPER_SEMANTIC_WRITE:
        case REAPER_SEMANTIC_MOVE:
        case REAPER_SEMANTIC_DROP: {
            if (event->borrow_id != REAPER_SEMANTIC_NO_ID ||
                event->region_id != REAPER_SEMANTIC_NO_ID) {
                (void)reject(error, REAPER_SEMANTIC_ERROR_OWNERSHIP, index,
                             "non-borrow event cannot carry borrow or region identifiers");
                goto cleanup;
            }
            const int any_borrow = resource_has_active_borrow(borrows, borrow_count, resource->id, 0);
            const int mutable_borrow = resource_has_active_borrow(borrows, borrow_count, resource->id, 1);
            if (event->operation == REAPER_SEMANTIC_READ && mutable_borrow) {
                (void)reject(error, REAPER_SEMANTIC_ERROR_OWNERSHIP, index,
                             "owner read conflicts with an active mutable borrow");
                goto cleanup;
            }
            if (event->operation == REAPER_SEMANTIC_WRITE &&
                resource->ownership == REAPER_SEMANTIC_BORROWED &&
                resource->mutable_access == 0u) {
                (void)reject(error, REAPER_SEMANTIC_ERROR_OWNERSHIP, index,
                             "shared borrowed resource cannot be written");
                goto cleanup;
            }
            if (event->operation == REAPER_SEMANTIC_WRITE && any_borrow) {
                (void)reject(error, REAPER_SEMANTIC_ERROR_OWNERSHIP, index,
                             "write conflicts with an active borrow");
                goto cleanup;
            }
            if (event->operation == REAPER_SEMANTIC_MOVE || event->operation == REAPER_SEMANTIC_DROP) {
                if (resource->ownership != REAPER_SEMANTIC_OWNED) {
                    (void)reject(error, REAPER_SEMANTIC_ERROR_OWNERSHIP, index,
                                 "borrowed resource cannot be moved or dropped");
                    goto cleanup;
                }
                if (any_borrow) {
                    (void)reject(error, REAPER_SEMANTIC_ERROR_OWNERSHIP, index,
                                 "resource cannot be moved or dropped while borrows are active");
                    goto cleanup;
                }
                states[resource_index] = (unsigned char)(
                    event->operation == REAPER_SEMANTIC_MOVE ? 1u : 2u
                );
            }
            break;
        }
        default:
            (void)reject(error, REAPER_SEMANTIC_ERROR_OWNERSHIP, index,
                         "unknown ownership operation");
            goto cleanup;
        }
    }

    for (size_t index = 0u; index < borrow_count; ++index) {
        if (borrows[index].active != 0u) {
            (void)reject(error, REAPER_SEMANTIC_ERROR_OWNERSHIP, index,
                         "borrow remains active at the end of the ownership trace");
            goto cleanup;
        }
    }
    for (size_t index = 0u; index < contract->resource_count; ++index) {
        const ReaperSemanticResource *resource = &contract->resources[index];
        if (resource->ownership == REAPER_SEMANTIC_OWNED && resource->must_consume != 0u &&
            states[index] == 0u) {
            (void)reject(error, REAPER_SEMANTIC_ERROR_OWNERSHIP, index,
                         "owned resource must be moved or dropped exactly once");
            goto cleanup;
        }
    }
    valid = 1;

cleanup:
    free(borrows);
    free(states);
    return valid;
}

int reaper_semantic_contract_verify(
    const ReaperSemanticContract *contract,
    uint32_t *inferred_effects,
    size_t inferred_capacity,
    ReaperSemanticError *error
) {
    uint32_t *inferred = NULL;
    int valid = 0;
    clear_error(error);
    if (contract == NULL || contract->version != REAPER_SEMANTIC_OBLIGATIONS_VERSION ||
        (contract->granted_effects & ~((uint32_t)REAPER_EFFECT_ALL)) != 0u) {
        return reject(error, REAPER_SEMANTIC_ERROR_MODULE, 0u,
                      "semantic contract version or granted effect mask is invalid");
    }
    if (!bounded_count(contract->function_count, REAPER_SEMANTIC_MAX_FUNCTIONS,
                       sizeof *contract->functions) ||
        !bounded_count(contract->region_count, REAPER_SEMANTIC_MAX_REGIONS,
                       sizeof *contract->regions) ||
        !bounded_count(contract->resource_count, REAPER_SEMANTIC_MAX_RESOURCES,
                       sizeof *contract->resources) ||
        !bounded_count(contract->ownership_event_count, REAPER_SEMANTIC_MAX_OWNERSHIP_EVENTS,
                       sizeof *contract->ownership_events) ||
        (contract->function_count != 0u && contract->functions == NULL) ||
        (contract->region_count != 0u && contract->regions == NULL) ||
        (contract->resource_count != 0u && contract->resources == NULL) ||
        (contract->ownership_event_count != 0u && contract->ownership_events == NULL)) {
        return reject(error, REAPER_SEMANTIC_ERROR_MODULE, 0u,
                      "semantic contract contains a missing array or exceeds a bounded count");
    }
    if (inferred_effects != NULL && inferred_capacity < contract->function_count) {
        return reject(error, REAPER_SEMANTIC_ERROR_MEMORY, 0u,
                      "inferred-effect output buffer is smaller than the function table");
    }
    if (!verify_target(&contract->target, error) ||
        !verify_budget(&contract->budget, error)) return 0;

    if (contract->function_count != 0u) {
        inferred = (uint32_t *)calloc(contract->function_count, sizeof *inferred);
        if (inferred == NULL) {
            return reject(error, REAPER_SEMANTIC_ERROR_MEMORY, 0u,
                          "cannot allocate bounded transitive-effect table");
        }
    }
    if (!verify_call_graph(contract, inferred, error)) goto cleanup;
    if (!verify_ownership(contract, error)) goto cleanup;
    if (inferred_effects != NULL && contract->function_count != 0u) {
        memcpy(inferred_effects, inferred, contract->function_count * sizeof *inferred);
    }
    valid = 1;

cleanup:
    free(inferred);
    return valid;
}

const char *reaper_semantic_error_name(ReaperSemanticErrorCode code) {
    switch (code) {
    case REAPER_SEMANTIC_ERROR_NONE: return "none";
    case REAPER_SEMANTIC_ERROR_MODULE: return "module";
    case REAPER_SEMANTIC_ERROR_TARGET: return "target";
    case REAPER_SEMANTIC_ERROR_EFFECT: return "effect";
    case REAPER_SEMANTIC_ERROR_CALL: return "call";
    case REAPER_SEMANTIC_ERROR_UNDECLARED_EFFECT: return "undeclared-effect";
    case REAPER_SEMANTIC_ERROR_CAPABILITY: return "capability";
    case REAPER_SEMANTIC_ERROR_BUDGET: return "budget";
    case REAPER_SEMANTIC_ERROR_REGION: return "region";
    case REAPER_SEMANTIC_ERROR_OWNERSHIP: return "ownership";
    case REAPER_SEMANTIC_ERROR_MEMORY: return "memory";
    default: return "unknown";
    }
}
