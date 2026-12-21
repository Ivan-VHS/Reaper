#include "reaper/global_builder_neuro.h"

#include <string.h>

#include "global_builder_neuro_registry.inc"

#define ARRAY_COUNT(values) (sizeof(values) / sizeof((values)[0]))

static unsigned char fold_ascii(unsigned char value) {
    if (value >= (unsigned char)'A' && value <= (unsigned char)'Z') {
        return (unsigned char)(value + ((unsigned char)'a' - (unsigned char)'A'));
    }
    return value;
}

static int is_word_character(unsigned char value) {
    return (value >= (unsigned char)'a' && value <= (unsigned char)'z') ||
           (value >= (unsigned char)'A' && value <= (unsigned char)'Z') ||
           (value >= (unsigned char)'0' && value <= (unsigned char)'9');
}

static size_t bounded_length(const char *value, size_t limit) {
    size_t length = 0u;
    if (value == NULL) return limit + 1u;
    while (length <= limit && value[length] != '\0') ++length;
    return length;
}

static int equal_slice(const char *left, size_t left_size,
                       const char *right, size_t right_size) {
    size_t index;
    if (left_size != right_size) return 0;
    for (index = 0u; index < left_size; ++index) {
        if (fold_ascii((unsigned char)left[index]) !=
            fold_ascii((unsigned char)right[index])) return 0;
    }
    return 1;
}

static int match_field_token(const char *query, size_t query_size,
                             const char *field) {
    size_t cursor = 0u;
    const size_t field_size = bounded_length(field, 256u);
    int best = 0;
    if (field_size > 256u) return 0;
    while (cursor < field_size) {
        size_t start;
        int match = 0;
        while (cursor < field_size &&
               !is_word_character((unsigned char)field[cursor])) ++cursor;
        start = cursor;
        while (cursor < field_size &&
               is_word_character((unsigned char)field[cursor])) ++cursor;
        if (cursor == start) continue;
        if (equal_slice(query, query_size, field + start, cursor - start)) {
            match = 2;
        } else if (query_size >= 4u && cursor - start >= 4u) {
            if (query_size < cursor - start &&
                equal_slice(query, query_size, field + start, query_size)) match = 1;
            if (cursor - start < query_size &&
                equal_slice(query, cursor - start, field + start, cursor - start)) match = 1;
        }
        if (match > best) best = match;
        if (best == 2) return best;
    }
    return best;
}

static uint16_t score_function(const ReaperNeuroFunction *function,
                               const char *query, size_t query_size,
                               uint16_t *matched_terms) {
    size_t cursor = 0u;
    uint32_t score = 0u;
    uint16_t count = 0u;
    while (cursor < query_size) {
        size_t start;
        int best = 0;
        int match;
        while (cursor < query_size &&
               !is_word_character((unsigned char)query[cursor])) ++cursor;
        start = cursor;
        while (cursor < query_size &&
               is_word_character((unsigned char)query[cursor])) ++cursor;
        if (cursor == start) continue;
        match = match_field_token(query + start, cursor - start, function->name);
        if (match > best) best = match;
        match = match_field_token(query + start, cursor - start, function->family);
        if (match > best) best = match;
        if (best > 0) {
            ++count;
            score += best == 2 ? 250u : 110u;
        }
    }
    if (matched_terms != NULL) *matched_terms = count;
    if (score > 1000u) score = 1000u;
    return (uint16_t)score;
}

static int match_precedes(const ReaperNeuroMatch *left,
                          const ReaperNeuroMatch *right) {
    if (left->confidence != right->confidence) {
        return left->confidence > right->confidence;
    }
    return strcmp(left->function->id, right->function->id) < 0;
}

size_t reaper_neuro_function_count(void) {
    return ARRAY_COUNT(g_neuro_functions);
}

size_t reaper_neuro_family_count(void) {
    return ARRAY_COUNT(g_neuro_families);
}

const ReaperNeuroFunction *reaper_neuro_function_at(size_t index) {
    return index < reaper_neuro_function_count() ? &g_neuro_functions[index] : NULL;
}

const ReaperNeuroFamily *reaper_neuro_family_at(size_t index) {
    return index < reaper_neuro_family_count() ? &g_neuro_families[index] : NULL;
}

const ReaperNeuroFunction *reaper_neuro_find(const char *identifier) {
    size_t index;
    const size_t length = bounded_length(identifier, 96u);
    if (length == 0u || length > 96u) return NULL;
    for (index = 0u; index < reaper_neuro_function_count(); ++index) {
        const ReaperNeuroFunction *function = &g_neuro_functions[index];
        if (strcmp(identifier, function->id) == 0 ||
            strcmp(identifier, function->name) == 0) return function;
    }
    return NULL;
}

size_t reaper_neuro_recommend(const char *query, size_t query_size,
                              ReaperNeuroMatch *matches, size_t capacity) {
    size_t index;
    size_t written = 0u;
    if (query == NULL || matches == NULL || capacity == 0u ||
        query_size == 0u || query_size > REAPER_NEURO_QUERY_MAX ||
        memchr(query, '\0', query_size) != NULL) return 0u;
    if (capacity > REAPER_NEURO_MATCH_MAX) capacity = REAPER_NEURO_MATCH_MAX;
    for (index = 0u; index < reaper_neuro_function_count(); ++index) {
        ReaperNeuroMatch candidate;
        size_t position;
        candidate.function = &g_neuro_functions[index];
        candidate.confidence = score_function(candidate.function, query, query_size,
                                               &candidate.matched_terms);
        if (candidate.matched_terms == 0u) continue;
        if (written < capacity) {
            position = written++;
            matches[position] = candidate;
        } else {
            if (!match_precedes(&candidate, &matches[written - 1u])) continue;
            position = written - 1u;
            matches[position] = candidate;
        }
        while (position > 0u &&
               match_precedes(&matches[position], &matches[position - 1u])) {
            const ReaperNeuroMatch previous = matches[position - 1u];
            matches[position - 1u] = matches[position];
            matches[position] = previous;
            --position;
        }
    }
    return written;
}

ReaperNeuroStatus reaper_neuro_prepare(const char *identifier,
                                       const char *request_payload,
                                       size_t request_payload_size,
                                       ReaperNeuroAction *action) {
    const ReaperNeuroFunction *function;
    if (identifier == NULL || action == NULL ||
        request_payload_size > REAPER_NEURO_PAYLOAD_MAX ||
        (request_payload_size > 0u && request_payload == NULL)) {
        return request_payload_size > REAPER_NEURO_PAYLOAD_MAX
            ? REAPER_NEURO_STATUS_LIMIT_EXCEEDED
            : REAPER_NEURO_STATUS_INVALID_ARGUMENT;
    }
    function = reaper_neuro_find(identifier);
    if (function == NULL) return REAPER_NEURO_STATUS_NOT_FOUND;
    action->function = function;
    action->request_payload = request_payload;
    action->request_payload_size = request_payload_size;
    action->preview_only = 1u;
    action->confirmation_required =
        function->effect == REAPER_NEURO_EFFECT_WORKSPACE_PREVIEW ? 1u : 0u;
    return REAPER_NEURO_STATUS_OK;
}

int reaper_neuro_catalog_validate(void) {
    size_t index;
    size_t family_index;
    if (reaper_neuro_function_count() != REAPER_NEURO_FUNCTION_COUNT ||
        reaper_neuro_family_count() != REAPER_NEURO_FAMILY_COUNT) return 0;

    for (index = 0u; index < reaper_neuro_function_count(); ++index) {
        const ReaperNeuroFunction *function = &g_neuro_functions[index];
        size_t other;
        size_t family_matches = 0u;
        if (function->id == NULL || function->name == NULL ||
            function->family == NULL || function->estimated_effort == 0u ||
            function->estimated_effort > 5u ||
            function->effect < REAPER_NEURO_EFFECT_READ_ONLY ||
            function->effect > REAPER_NEURO_EFFECT_WORKSPACE_PREVIEW ||
            bounded_length(function->id, 16u) > 16u ||
            bounded_length(function->name, 96u) > 96u ||
            bounded_length(function->family, 96u) > 96u) return 0;
        for (family_index = 0u; family_index < reaper_neuro_family_count(); ++family_index) {
            if (strcmp(function->family, g_neuro_families[family_index].id) == 0) {
                ++family_matches;
            }
        }
        if (family_matches != 1u) return 0;
        for (other = index + 1u; other < reaper_neuro_function_count(); ++other) {
            if (strcmp(function->id, g_neuro_functions[other].id) == 0 ||
                strcmp(function->name, g_neuro_functions[other].name) == 0) return 0;
        }
    }

    for (family_index = 0u; family_index < reaper_neuro_family_count(); ++family_index) {
        size_t count = 0u;
        for (index = 0u; index < reaper_neuro_function_count(); ++index) {
            if (strcmp(g_neuro_functions[index].family,
                       g_neuro_families[family_index].id) == 0) ++count;
        }
        if (count != REAPER_NEURO_FUNCTIONS_PER_FAMILY) return 0;
    }
    return 1;
}
