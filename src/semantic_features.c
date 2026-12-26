#include "reaper/semantic_features.h"

#include <string.h>

#define BPS_SCALE UINT64_C(10000)
#define PRICE_INPUT_LIMIT UINT64_C(1000000000000)

static size_t bounded_text_length(const char *value, size_t capacity) {
    size_t length = 0U;
    if (value == NULL) return capacity;
    while (length < capacity && value[length] != '\0') ++length;
    return length;
}

static int valid_bps(uint16_t value) {
    return value <= REAPER_SEMANTIC_BPS_MAX;
}

static int valid_window_state(ReaperSemanticWindowStateKind state) {
    return state >= REAPER_SEMANTIC_WINDOW_CREATED && state <= REAPER_SEMANTIC_WINDOW_CLOSED;
}

static int valid_service_state(ReaperSemanticServiceStateKind state) {
    return state >= REAPER_SEMANTIC_SERVICE_STOPPED && state <= REAPER_SEMANTIC_SERVICE_FAILED;
}

const char *reaper_semantic_status_name(ReaperSemanticStatus status) {
    switch (status) {
        case REAPER_SEMANTIC_OK: return "ok";
        case REAPER_SEMANTIC_INVALID_ARGUMENT: return "invalid argument";
        case REAPER_SEMANTIC_OUT_OF_RANGE: return "out of range";
        case REAPER_SEMANTIC_EMPTY_WEIGHT_SET: return "empty weight set";
        case REAPER_SEMANTIC_PERMISSION_DENIED: return "permission denied";
        case REAPER_SEMANTIC_INVALID_STATE: return "invalid state";
        case REAPER_SEMANTIC_NOT_FOUND: return "not found";
        case REAPER_SEMANTIC_CAPACITY: return "capacity exceeded";
        case REAPER_SEMANTIC_EVIDENCE_REQUIRED: return "evidence required";
        case REAPER_SEMANTIC_TARGET_UNSUPPORTED: return "target unsupported";
        case REAPER_SEMANTIC_INVALID_CONTRACT: return "invalid contract";
    }
    return "unknown semantic status";
}

ReaperSemanticStatus reaper_semantic_window_create(
    const ReaperSemanticWindowSpec *spec,
    ReaperSemanticWindowState *state
) {
    if (spec == NULL || state == NULL ||
        bounded_text_length(spec->identifier, 256U) == 0U ||
        bounded_text_length(spec->identifier, 256U) == 256U ||
        bounded_text_length(spec->title, 512U) == 0U ||
        bounded_text_length(spec->title, 512U) == 512U) {
        return REAPER_SEMANTIC_INVALID_ARGUMENT;
    }
    if (spec->has_create_capability != 1U) return REAPER_SEMANTIC_PERMISSION_DENIED;
    if (spec->minimum_width < 64U || spec->minimum_height < 64U ||
        spec->width < spec->minimum_width || spec->height < spec->minimum_height ||
        spec->width > 16384U || spec->height > 16384U ||
        spec->minimum_width > 16384U || spec->minimum_height > 16384U) {
        return REAPER_SEMANTIC_OUT_OF_RANGE;
    }

    const ReaperSemanticWindowState initial = {
        0U, REAPER_SEMANTIC_WINDOW_CREATED,
        spec->width, spec->height, spec->minimum_width, spec->minimum_height
    };
    *state = initial;
    return REAPER_SEMANTIC_OK;
}

ReaperSemanticStatus reaper_semantic_window_transition(
    const ReaperSemanticWindowState *current,
    ReaperSemanticWindowEvent event,
    uint32_t width,
    uint32_t height,
    ReaperSemanticWindowState *next
) {
    if (current == NULL || next == NULL || !valid_window_state(current->state)) {
        return REAPER_SEMANTIC_INVALID_ARGUMENT;
    }
    if (current->generation == UINT32_MAX) return REAPER_SEMANTIC_OUT_OF_RANGE;
    if (current->minimum_width < 64U || current->minimum_height < 64U ||
        current->width < current->minimum_width || current->height < current->minimum_height ||
        current->width > 16384U || current->height > 16384U) {
        return REAPER_SEMANTIC_OUT_OF_RANGE;
    }

    ReaperSemanticWindowState updated = *current;
    switch (event) {
        case REAPER_SEMANTIC_WINDOW_SHOW:
            if (current->state != REAPER_SEMANTIC_WINDOW_CREATED &&
                current->state != REAPER_SEMANTIC_WINDOW_HIDDEN) {
                return REAPER_SEMANTIC_INVALID_STATE;
            }
            updated.state = REAPER_SEMANTIC_WINDOW_VISIBLE;
            break;
        case REAPER_SEMANTIC_WINDOW_HIDE:
            if (current->state != REAPER_SEMANTIC_WINDOW_VISIBLE) {
                return REAPER_SEMANTIC_INVALID_STATE;
            }
            updated.state = REAPER_SEMANTIC_WINDOW_HIDDEN;
            break;
        case REAPER_SEMANTIC_WINDOW_RESIZE:
            if (current->state == REAPER_SEMANTIC_WINDOW_CLOSED) {
                return REAPER_SEMANTIC_INVALID_STATE;
            }
            if (width < current->minimum_width || height < current->minimum_height ||
                width > 16384U || height > 16384U) {
                return REAPER_SEMANTIC_OUT_OF_RANGE;
            }
            updated.width = width;
            updated.height = height;
            break;
        case REAPER_SEMANTIC_WINDOW_CLOSE:
            if (current->state == REAPER_SEMANTIC_WINDOW_CLOSED) {
                return REAPER_SEMANTIC_INVALID_STATE;
            }
            updated.state = REAPER_SEMANTIC_WINDOW_CLOSED;
            break;
        default:
            return REAPER_SEMANTIC_INVALID_ARGUMENT;
    }

    updated.generation = current->generation + 1U;
    *next = updated;
    return REAPER_SEMANTIC_OK;
}

ReaperSemanticStatus reaper_semantic_service_create(
    const ReaperSemanticServiceSpec *spec,
    ReaperSemanticServiceState *state
) {
    if (spec == NULL || state == NULL ||
        bounded_text_length(spec->name, 256U) == 0U ||
        bounded_text_length(spec->name, 256U) == 256U ||
        bounded_text_length(spec->version, 64U) == 0U ||
        bounded_text_length(spec->version, 64U) == 64U) {
        return REAPER_SEMANTIC_INVALID_ARGUMENT;
    }
    if (spec->has_manager_capability != 1U) return REAPER_SEMANTIC_PERMISSION_DENIED;
    const ReaperSemanticServiceState initial = { 0U, REAPER_SEMANTIC_SERVICE_STOPPED };
    *state = initial;
    return REAPER_SEMANTIC_OK;
}

ReaperSemanticStatus reaper_semantic_service_transition(
    const ReaperSemanticServiceState *current,
    ReaperSemanticServiceEvent event,
    ReaperSemanticServiceState *next
) {
    if (current == NULL || next == NULL || !valid_service_state(current->state)) {
        return REAPER_SEMANTIC_INVALID_ARGUMENT;
    }
    if (current->generation == UINT32_MAX) return REAPER_SEMANTIC_OUT_OF_RANGE;

    ReaperSemanticServiceState updated = *current;
    switch (event) {
        case REAPER_SEMANTIC_SERVICE_START:
            if (current->state != REAPER_SEMANTIC_SERVICE_STOPPED &&
                current->state != REAPER_SEMANTIC_SERVICE_FAILED) {
                return REAPER_SEMANTIC_INVALID_STATE;
            }
            updated.state = REAPER_SEMANTIC_SERVICE_STARTING;
            break;
        case REAPER_SEMANTIC_SERVICE_READY:
            if (current->state != REAPER_SEMANTIC_SERVICE_STARTING) {
                return REAPER_SEMANTIC_INVALID_STATE;
            }
            updated.state = REAPER_SEMANTIC_SERVICE_RUNNING;
            break;
        case REAPER_SEMANTIC_SERVICE_STOP:
            if (current->state != REAPER_SEMANTIC_SERVICE_RUNNING &&
                current->state != REAPER_SEMANTIC_SERVICE_STARTING &&
                current->state != REAPER_SEMANTIC_SERVICE_FAILED) {
                return REAPER_SEMANTIC_INVALID_STATE;
            }
            updated.state = REAPER_SEMANTIC_SERVICE_STOPPING;
            break;
        case REAPER_SEMANTIC_SERVICE_STOPPED_EVENT:
            if (current->state != REAPER_SEMANTIC_SERVICE_STOPPING) {
                return REAPER_SEMANTIC_INVALID_STATE;
            }
            updated.state = REAPER_SEMANTIC_SERVICE_STOPPED;
            break;
        case REAPER_SEMANTIC_SERVICE_FAIL:
            if (current->state == REAPER_SEMANTIC_SERVICE_STOPPED ||
                current->state == REAPER_SEMANTIC_SERVICE_FAILED) {
                return REAPER_SEMANTIC_INVALID_STATE;
            }
            updated.state = REAPER_SEMANTIC_SERVICE_FAILED;
            break;
        default:
            return REAPER_SEMANTIC_INVALID_ARGUMENT;
    }

    updated.generation = current->generation + 1U;
    *next = updated;
    return REAPER_SEMANTIC_OK;
}

ReaperSemanticStatus reaper_semantic_pain_score(
    uint16_t impact_bps,
    uint16_t recurrence_bps,
    uint16_t repair_cost_bps,
    uint16_t *score_bps
) {
    if (score_bps == NULL) return REAPER_SEMANTIC_INVALID_ARGUMENT;
    if (!valid_bps(impact_bps) || !valid_bps(recurrence_bps) ||
        !valid_bps(repair_cost_bps)) {
        return REAPER_SEMANTIC_OUT_OF_RANGE;
    }
    const uint32_t weighted =
        (uint32_t)impact_bps * 50U +
        (uint32_t)recurrence_bps * 30U +
        (uint32_t)repair_cost_bps * 20U;
    const uint16_t result = (uint16_t)((weighted + 50U) / 100U);
    *score_bps = result;
    return REAPER_SEMANTIC_OK;
}

ReaperSemanticStatus reaper_semantic_zero_make(
    const char *type_id,
    ReaperSemanticZero *zero_value
) {
    if (zero_value == NULL || type_id == NULL) return REAPER_SEMANTIC_INVALID_ARGUMENT;
    const size_t length = bounded_text_length(type_id, REAPER_SEMANTIC_ZERO_TYPE_CAPACITY);
    if (length == 0U) return REAPER_SEMANTIC_INVALID_ARGUMENT;
    if (length >= REAPER_SEMANTIC_ZERO_TYPE_CAPACITY) return REAPER_SEMANTIC_CAPACITY;
    ReaperSemanticZero value = { { 0 }, 0 };
    memcpy(value.type_id, type_id, length);
    value.type_id[length] = '\0';
    *zero_value = value;
    return REAPER_SEMANTIC_OK;
}

uint8_t reaper_semantic_zero_matches(
    const ReaperSemanticZero *zero_value,
    const char *type_id
) {
    if (zero_value == NULL || type_id == NULL) return 0U;
    const size_t supplied_length = bounded_text_length(type_id, REAPER_SEMANTIC_ZERO_TYPE_CAPACITY);
    const size_t stored_length = bounded_text_length(zero_value->type_id, REAPER_SEMANTIC_ZERO_TYPE_CAPACITY);
    if (supplied_length == 0U || stored_length == 0U ||
        supplied_length >= REAPER_SEMANTIC_ZERO_TYPE_CAPACITY ||
        stored_length >= REAPER_SEMANTIC_ZERO_TYPE_CAPACITY) return 0U;
    return (uint8_t)(zero_value->integer_value == 0 &&
                     strcmp(zero_value->type_id, type_id) == 0);
}

ReaperSemanticStatus reaper_semantic_concept_confidence(
    uint16_t support_bps,
    uint16_t contradiction_bps,
    uint32_t evidence_count,
    uint32_t minimum_evidence,
    uint16_t admission_threshold_bps,
    uint16_t *confidence_bps,
    uint8_t *admitted
) {
    if (confidence_bps == NULL || admitted == NULL || minimum_evidence == 0U) {
        return REAPER_SEMANTIC_INVALID_ARGUMENT;
    }
    if (!valid_bps(support_bps) || !valid_bps(contradiction_bps) ||
        !valid_bps(admission_threshold_bps)) {
        return REAPER_SEMANTIC_OUT_OF_RANGE;
    }
    const uint64_t supported =
        ((uint64_t)support_bps * (BPS_SCALE - contradiction_bps) + 5000U) / BPS_SCALE;
    const uint32_t usable_evidence = evidence_count < minimum_evidence
        ? evidence_count : minimum_evidence;
    const uint64_t adjusted = (supported * usable_evidence) / minimum_evidence;
    const uint16_t result = (uint16_t)adjusted;
    const uint8_t accepted = (uint8_t)(
        evidence_count >= minimum_evidence && result >= admission_threshold_bps
    );
    *confidence_bps = result;
    *admitted = accepted;
    return REAPER_SEMANTIC_OK;
}

ReaperSemanticStatus reaper_semantic_predicate_i64(
    int64_t left,
    ReaperSemanticPredicateOperator operation,
    int64_t right,
    uint8_t *result
) {
    if (result == NULL) return REAPER_SEMANTIC_INVALID_ARGUMENT;
    uint8_t value = 0U;
    switch (operation) {
        case REAPER_SEMANTIC_PREDICATE_EQ: value = (uint8_t)(left == right); break;
        case REAPER_SEMANTIC_PREDICATE_NE: value = (uint8_t)(left != right); break;
        case REAPER_SEMANTIC_PREDICATE_GT: value = (uint8_t)(left > right); break;
        case REAPER_SEMANTIC_PREDICATE_GTE: value = (uint8_t)(left >= right); break;
        case REAPER_SEMANTIC_PREDICATE_LT: value = (uint8_t)(left < right); break;
        case REAPER_SEMANTIC_PREDICATE_LTE: value = (uint8_t)(left <= right); break;
        default: return REAPER_SEMANTIC_INVALID_ARGUMENT;
    }
    *result = value;
    return REAPER_SEMANTIC_OK;
}

ReaperSemanticStatus reaper_semantic_deduplicate_i64(
    const int64_t *input,
    size_t input_count,
    int64_t *output,
    size_t output_capacity,
    size_t *output_count
) {
    if (output_count == NULL || (input_count > 0U && (input == NULL || output == NULL))) {
        return REAPER_SEMANTIC_INVALID_ARGUMENT;
    }
    if (input_count > REAPER_SEMANTIC_MAX_DUPLICATES_INPUT) {
        return REAPER_SEMANTIC_OUT_OF_RANGE;
    }
    size_t unique_count = 0U;
    for (size_t index = 0U; index < input_count; ++index) {
        int seen = 0;
        for (size_t previous = 0U; previous < index; ++previous) {
            if (input[previous] == input[index]) { seen = 1; break; }
        }
        if (!seen) ++unique_count;
    }
    if (output_capacity < unique_count) return REAPER_SEMANTIC_CAPACITY;

    int64_t unique_values[REAPER_SEMANTIC_MAX_DUPLICATES_INPUT];
    size_t written = 0U;
    for (size_t index = 0U; index < input_count; ++index) {
        int seen = 0;
        for (size_t previous = 0U; previous < index; ++previous) {
            if (input[previous] == input[index]) { seen = 1; break; }
        }
        if (!seen) unique_values[written++] = input[index];
    }
    if (written > 0U) memcpy(output, unique_values, written * sizeof *output);
    *output_count = written;
    return REAPER_SEMANTIC_OK;
}

static int suslik_cache_valid(const ReaperSemanticSuslikCache *cache) {
    if (cache == NULL || cache->count > REAPER_SEMANTIC_SUSLIK_CAPACITY) return 0;
    size_t occupied_count = 0U;
    for (size_t index = 0U; index < REAPER_SEMANTIC_SUSLIK_CAPACITY; ++index) {
        const ReaperSemanticSuslikEntry *entry = &cache->entries[index];
        if (entry->occupied > 1U) return 0;
        if (entry->occupied == 0U) continue;
        const size_t length = bounded_text_length(entry->key, REAPER_SEMANTIC_SUSLIK_KEY_CAPACITY);
        if (length == 0U || length >= REAPER_SEMANTIC_SUSLIK_KEY_CAPACITY ||
            entry->expires_at == 0U) return 0;
        ++occupied_count;
        for (size_t previous = 0U; previous < index; ++previous) {
            const ReaperSemanticSuslikEntry *other = &cache->entries[previous];
            if (other->occupied != 0U && other->generation == entry->generation &&
                strcmp(other->key, entry->key) == 0) return 0;
        }
    }
    return occupied_count == cache->count;
}

void reaper_semantic_suslik_init(ReaperSemanticSuslikCache *cache) {
    if (cache != NULL) memset(cache, 0, sizeof *cache);
}

ReaperSemanticStatus reaper_semantic_suslik_offer(
    ReaperSemanticSuslikCache *cache,
    const char *key,
    uint64_t value_handle,
    uint32_t generation,
    uint64_t expires_at
) {
    if (!suslik_cache_valid(cache) || key == NULL) return REAPER_SEMANTIC_INVALID_ARGUMENT;
    const size_t key_length = bounded_text_length(key, REAPER_SEMANTIC_SUSLIK_KEY_CAPACITY);
    if (key_length == 0U) return REAPER_SEMANTIC_INVALID_ARGUMENT;
    if (key_length >= REAPER_SEMANTIC_SUSLIK_KEY_CAPACITY || expires_at == 0U) {
        return REAPER_SEMANTIC_OUT_OF_RANGE;
    }
    size_t available = REAPER_SEMANTIC_SUSLIK_CAPACITY;
    for (size_t index = 0U; index < REAPER_SEMANTIC_SUSLIK_CAPACITY; ++index) {
        ReaperSemanticSuslikEntry *entry = &cache->entries[index];
        if (entry->occupied != 0U && entry->generation == generation &&
            strcmp(entry->key, key) == 0) {
            entry->value_handle = value_handle;
            entry->expires_at = expires_at;
            return REAPER_SEMANTIC_OK;
        }
        if (entry->occupied == 0U && available == REAPER_SEMANTIC_SUSLIK_CAPACITY) {
            available = index;
        }
    }
    if (available == REAPER_SEMANTIC_SUSLIK_CAPACITY) return REAPER_SEMANTIC_CAPACITY;
    ReaperSemanticSuslikEntry value = { { 0 }, value_handle, expires_at, generation, 1U };
    memcpy(value.key, key, key_length);
    value.key[key_length] = '\0';
    cache->entries[available] = value;
    ++cache->count;
    return REAPER_SEMANTIC_OK;
}

ReaperSemanticStatus reaper_semantic_suslik_take(
    const ReaperSemanticSuslikCache *cache,
    const char *key,
    uint32_t generation,
    uint64_t now,
    uint64_t *value_handle
) {
    if (!suslik_cache_valid(cache) || key == NULL || value_handle == NULL ||
        bounded_text_length(key, REAPER_SEMANTIC_SUSLIK_KEY_CAPACITY) == 0U ||
        bounded_text_length(key, REAPER_SEMANTIC_SUSLIK_KEY_CAPACITY) >= REAPER_SEMANTIC_SUSLIK_KEY_CAPACITY) {
        return REAPER_SEMANTIC_INVALID_ARGUMENT;
    }
    for (size_t index = 0U; index < REAPER_SEMANTIC_SUSLIK_CAPACITY; ++index) {
        const ReaperSemanticSuslikEntry *entry = &cache->entries[index];
        if (entry->occupied != 0U && entry->generation == generation &&
            entry->expires_at > now && strcmp(entry->key, key) == 0) {
            *value_handle = entry->value_handle;
            return REAPER_SEMANTIC_OK;
        }
    }
    return REAPER_SEMANTIC_NOT_FOUND;
}

ReaperSemanticStatus reaper_semantic_suslik_prune(
    ReaperSemanticSuslikCache *cache,
    uint32_t generation,
    uint64_t now,
    size_t *removed_count
) {
    if (!suslik_cache_valid(cache) || removed_count == NULL) return REAPER_SEMANTIC_INVALID_ARGUMENT;
    size_t removed = 0U;
    for (size_t index = 0U; index < REAPER_SEMANTIC_SUSLIK_CAPACITY; ++index) {
        ReaperSemanticSuslikEntry *entry = &cache->entries[index];
        if (entry->occupied != 0U &&
            (entry->generation != generation || entry->expires_at <= now)) {
            memset(entry, 0, sizeof *entry);
            ++removed;
        }
    }
    cache->count -= removed;
    *removed_count = removed;
    return REAPER_SEMANTIC_OK;
}

ReaperSemanticStatus reaper_semantic_persona_groom(
    const uint16_t base_profile[REAPER_SEMANTIC_PROFILE_DIMENSIONS],
    const uint16_t explicit_preferences[REAPER_SEMANTIC_PROFILE_DIMENSIONS],
    uint16_t blend_bps,
    uint16_t output[REAPER_SEMANTIC_PROFILE_DIMENSIONS]
) {
    if (base_profile == NULL || explicit_preferences == NULL || output == NULL) {
        return REAPER_SEMANTIC_INVALID_ARGUMENT;
    }
    if (!valid_bps(blend_bps)) return REAPER_SEMANTIC_OUT_OF_RANGE;
    uint16_t values[REAPER_SEMANTIC_PROFILE_DIMENSIONS];
    for (size_t index = 0U; index < REAPER_SEMANTIC_PROFILE_DIMENSIONS; ++index) {
        if (!valid_bps(base_profile[index]) || !valid_bps(explicit_preferences[index])) {
            return REAPER_SEMANTIC_OUT_OF_RANGE;
        }
        const uint32_t blended =
            (uint32_t)base_profile[index] * (10000U - blend_bps) +
            (uint32_t)explicit_preferences[index] * blend_bps + 5000U;
        values[index] = (uint16_t)(blended / 10000U);
    }
    memcpy(output, values, sizeof values);
    return REAPER_SEMANTIC_OK;
}

ReaperSemanticStatus reaper_semantic_taste_score(
    const uint16_t *scores_bps,
    const uint16_t *weights_bps,
    size_t count,
    uint16_t *score_bps
) {
    if (scores_bps == NULL || weights_bps == NULL || score_bps == NULL ||
        count == 0U || count > REAPER_SEMANTIC_MAX_DIMENSIONS) {
        return REAPER_SEMANTIC_INVALID_ARGUMENT;
    }
    uint64_t weighted_sum = 0U;
    uint64_t total_weight = 0U;
    for (size_t index = 0U; index < count; ++index) {
        if (!valid_bps(scores_bps[index]) || !valid_bps(weights_bps[index])) {
            return REAPER_SEMANTIC_OUT_OF_RANGE;
        }
        weighted_sum += (uint64_t)scores_bps[index] * weights_bps[index];
        total_weight += weights_bps[index];
    }
    if (total_weight == 0U) return REAPER_SEMANTIC_EMPTY_WEIGHT_SET;
    const uint16_t result = (uint16_t)((weighted_sum + total_weight / 2U) / total_weight);
    *score_bps = result;
    return REAPER_SEMANTIC_OK;
}

ReaperSemanticStatus reaper_semantic_price_durability(
    uint64_t price_minor,
    uint64_t unit_cost_minor,
    uint16_t discount_bps,
    uint16_t cost_shock_bps,
    uint16_t minimum_margin_bps,
    int32_t *stressed_margin_bps,
    uint16_t *durability_bps,
    uint8_t *resilient,
    uint64_t *net_price_minor,
    uint64_t *stressed_cost_minor
) {
    if (stressed_margin_bps == NULL || durability_bps == NULL ||
        resilient == NULL || net_price_minor == NULL || stressed_cost_minor == NULL ||
        price_minor == 0U || unit_cost_minor == 0U) {
        return REAPER_SEMANTIC_INVALID_ARGUMENT;
    }
    if (price_minor > PRICE_INPUT_LIMIT || unit_cost_minor > PRICE_INPUT_LIMIT ||
        discount_bps >= REAPER_SEMANTIC_BPS_MAX ||
        cost_shock_bps > REAPER_SEMANTIC_BPS_MAX ||
        minimum_margin_bps >= REAPER_SEMANTIC_BPS_MAX) {
        return REAPER_SEMANTIC_OUT_OF_RANGE;
    }
    const uint64_t price_factor = BPS_SCALE - discount_bps;
    const uint64_t cost_factor = BPS_SCALE + cost_shock_bps;
    const uint64_t net_price = (price_minor * price_factor) / BPS_SCALE;
    const uint64_t stressed_product = unit_cost_minor * cost_factor;
    const uint64_t stressed_cost = stressed_product / BPS_SCALE +
        (stressed_product % BPS_SCALE == 0U ? 0U : 1U);
    if (net_price == 0U) return REAPER_SEMANTIC_OUT_OF_RANGE;

    int32_t margin = 0;
    if (stressed_cost >= net_price) {
        const uint64_t excess = stressed_cost - net_price;
        margin = excess >= net_price
            ? -10000
            : -(int32_t)((excess * BPS_SCALE) / net_price);
    } else {
        margin = (int32_t)(((net_price - stressed_cost) * BPS_SCALE) / net_price);
    }
    const uint8_t can_withstand = (uint8_t)(margin >= (int32_t)minimum_margin_bps);
    uint16_t durability = 0U;
    if (can_withstand != 0U) {
        const uint32_t headroom = (uint32_t)(margin - (int32_t)minimum_margin_bps);
        const uint32_t available = 10000U - minimum_margin_bps;
        durability = (uint16_t)((headroom * 10000U) / available);
    }
    *stressed_margin_bps = margin;
    *durability_bps = durability;
    *resilient = can_withstand;
    *net_price_minor = net_price;
    *stressed_cost_minor = stressed_cost;
    return REAPER_SEMANTIC_OK;
}
