#include "reaper/command_palette.h"

#include <limits.h>
#include <string.h>

static size_t bounded_length(const char *text, size_t maximum) {
    size_t length = 0;
    if (text == NULL) return maximum + 1u;
    while (length <= maximum && text[length] != '\0') ++length;
    return length;
}

static unsigned char fold_ascii(unsigned char value) {
    if (value >= (unsigned char)'A' && value <= (unsigned char)'Z')
        return (unsigned char)(value + ((unsigned char)'a' - (unsigned char)'A'));
    return value;
}

static int equal_ascii(const char *left, size_t left_size,
                       const char *right, size_t right_size) {
    size_t i;
    if (left_size != right_size) return 0;
    for (i = 0; i < left_size; ++i) {
        if (fold_ascii((unsigned char)left[i]) != fold_ascii((unsigned char)right[i]))
            return 0;
    }
    return 1;
}

static uint32_t field_score(const char *field, size_t field_size,
                            const char *token, size_t token_size) {
    size_t i, cursor = 0, gaps = 0;
    int matched = 1;
    if (token_size == 0u || field_size == 0u) return UINT32_MAX;
    if (equal_ascii(field, field_size, token, token_size)) return 0u;
    if (field_size >= token_size &&
        equal_ascii(field, token_size, token, token_size))
        return 10u + (uint32_t)(field_size - token_size);
    for (i = 0; i + token_size <= field_size; ++i) {
        if (equal_ascii(field + i, token_size, token, token_size))
            return 100u + (uint32_t)i;
    }
    for (i = 0; i < token_size; ++i) {
        while (cursor < field_size &&
               fold_ascii((unsigned char)field[cursor]) !=
               fold_ascii((unsigned char)token[i])) {
            ++cursor;
            if (i > 0u) ++gaps;
        }
        if (cursor == field_size) {
            matched = 0;
            break;
        }
        ++cursor;
    }
    if (!matched) return UINT32_MAX;
    if (gaps > UINT32_MAX - 200u) return UINT32_MAX;
    return 200u + (uint32_t)gaps;
}

static uint32_t command_score(const ReaperPaletteCommand *command,
                              const char *query, size_t query_size) {
    size_t start = 0;
    uint32_t total = 0u;
    const size_t label_size = bounded_length(command->label, REAPER_PALETTE_FIELD_MAX);
    const size_t keywords_size = bounded_length(command->keywords, REAPER_PALETTE_FIELD_MAX);
    if (label_size > REAPER_PALETTE_FIELD_MAX ||
        keywords_size > REAPER_PALETTE_FIELD_MAX) return UINT32_MAX;
    while (start < query_size) {
        size_t end = start;
        uint32_t label_score, keyword_score, best;
        while (start < query_size && (query[start] == ' ' || query[start] == '\t' ||
                                      query[start] == '\n' || query[start] == '\r'))
            ++start;
        if (start == query_size) break;
        end = start;
        while (end < query_size && query[end] != ' ' && query[end] != '\t' &&
               query[end] != '\n' && query[end] != '\r') ++end;
        label_score = field_score(command->label, label_size, query + start, end - start);
        keyword_score = field_score(command->keywords, keywords_size, query + start, end - start);
        best = label_score < keyword_score ? label_score : keyword_score;
        if (best == UINT32_MAX || total > UINT32_MAX - best) return UINT32_MAX;
        total += best;
        start = end;
    }
    return total;
}

static int comes_before(const ReaperPaletteMatch *left,
                        const ReaperPaletteMatch *right,
                        const ReaperPaletteCommand *commands) {
    if (left->score != right->score) return left->score < right->score;
    return strcmp(commands[left->command_index].id,
                  commands[right->command_index].id) < 0;
}

size_t reaper_palette_rank(const ReaperPaletteCommand *commands,
                           size_t command_count, const char *query,
                           ReaperPaletteMatch *matches, size_t capacity) {
    size_t query_size, written = 0u, index;
    if (commands == NULL || query == NULL || matches == NULL ||
        capacity == 0u || command_count == 0u) return 0u;
    query_size = bounded_length(query, REAPER_PALETTE_QUERY_MAX);
    if (query_size == 0u || query_size > REAPER_PALETTE_QUERY_MAX) return 0u;
    for (index = 0u; index < command_count; ++index) {
        const size_t id_size = bounded_length(commands[index].id, REAPER_PALETTE_ID_MAX);
        const size_t label_size = bounded_length(commands[index].label, REAPER_PALETTE_FIELD_MAX);
        const size_t keyword_size = bounded_length(commands[index].keywords, REAPER_PALETTE_FIELD_MAX);
        ReaperPaletteMatch candidate;
        size_t position;
        if (id_size == 0u || id_size > 96u || label_size == 0u ||
            label_size > REAPER_PALETTE_FIELD_MAX ||
            keyword_size > REAPER_PALETTE_FIELD_MAX) continue;
        candidate.command_index = index;
        candidate.score = command_score(&commands[index], query, query_size);
        if (candidate.score == UINT32_MAX) continue;
        if (written < capacity) {
            position = written++;
            matches[position] = candidate;
        } else {
            if (!comes_before(&candidate, &matches[written - 1u], commands)) continue;
            position = written - 1u;
            matches[position] = candidate;
        }
        while (position > 0u &&
               comes_before(&matches[position], &matches[position - 1u], commands)) {
            const ReaperPaletteMatch temporary = matches[position - 1u];
            matches[position - 1u] = matches[position];
            matches[position] = temporary;
            --position;
        }
    }
    return written;
}


static bool valid_command_id(const char *command_id) {
    size_t index;
    const size_t length = bounded_length(command_id, REAPER_PALETTE_ID_MAX);
    if (length == 0u || length > REAPER_PALETTE_ID_MAX ||
        command_id[0] < 'a' || command_id[0] > 'z') return false;
    for (index = 1u; index < length; ++index) {
        const char value = command_id[index];
        const bool letter = value >= 'a' && value <= 'z';
        const bool digit = value >= '0' && value <= '9';
        if (!letter && !digit && value != '.' && value != '_' && value != '-')
            return false;
    }
    return true;
}

static uint64_t capability_for_effect(ReaperPaletteEffect effect) {
    switch (effect) {
    case REAPER_PALETTE_EFFECT_PURE:
        return 0u;
    case REAPER_PALETTE_EFFECT_WORKSPACE:
        return REAPER_PALETTE_CAP_WORKSPACE;
    case REAPER_PALETTE_EFFECT_FILE_READ:
        return REAPER_PALETTE_CAP_FILE_READ;
    case REAPER_PALETTE_EFFECT_FILE_WRITE:
        return REAPER_PALETTE_CAP_FILE_WRITE;
    case REAPER_PALETTE_EFFECT_PROCESS:
        return REAPER_PALETTE_CAP_PROCESS;
    case REAPER_PALETTE_EFFECT_NETWORK:
        return REAPER_PALETTE_CAP_NETWORK;
    default:
        return UINT64_MAX;
    }
}

bool reaper_palette_action_valid(const ReaperPaletteAction *action) {
    const size_t label_size = action == NULL ? 0u :
        bounded_length(action->command.label, REAPER_PALETTE_FIELD_MAX);
    const size_t keyword_size = action == NULL ? 0u :
        bounded_length(action->command.keywords, REAPER_PALETTE_FIELD_MAX);
    const uint64_t required_effect_capability = action == NULL ? UINT64_MAX :
        capability_for_effect(action->effect);
    if (action == NULL || !valid_command_id(action->command.id) ||
        label_size == 0u || label_size > REAPER_PALETTE_FIELD_MAX ||
        keyword_size > REAPER_PALETTE_FIELD_MAX || action->handler == NULL ||
        (action->required_capabilities & ~REAPER_PALETTE_CAP_ALL) != 0u ||
        required_effect_capability == UINT64_MAX) return false;
    if (action->effect == REAPER_PALETTE_EFFECT_PURE)
        return action->required_capabilities == 0u;
    return (action->required_capabilities & required_effect_capability) != 0u;
}

bool reaper_palette_registry_valid(const ReaperPaletteAction *actions,
                                   size_t action_count) {
    size_t index;
    if (actions == NULL || action_count == 0u ||
        action_count > REAPER_PALETTE_ACTION_MAX) return false;
    for (index = 0u; index < action_count; ++index) {
        size_t other;
        if (!reaper_palette_action_valid(&actions[index])) return false;
        for (other = index + 1u; other < action_count; ++other) {
            if (strcmp(actions[index].command.id, actions[other].command.id) == 0)
                return false;
        }
    }
    return true;
}

ReaperPaletteDispatchStatus reaper_palette_dispatch(
    const ReaperPaletteAction *actions, size_t action_count,
    const char *command_id, uint64_t granted_capabilities,
    size_t *selected_index) {
    size_t index;
    size_t found = REAPER_PALETTE_NO_SELECTION;
    if (selected_index != NULL) *selected_index = REAPER_PALETTE_NO_SELECTION;
    if (!valid_command_id(command_id) ||
        (granted_capabilities & ~REAPER_PALETTE_CAP_ALL) != 0u)
        return REAPER_PALETTE_DISPATCH_INVALID_ARGUMENT;
    if (!reaper_palette_registry_valid(actions, action_count))
        return REAPER_PALETTE_DISPATCH_INVALID_REGISTRY;
    for (index = 0u; index < action_count; ++index) {
        if (strcmp(actions[index].command.id, command_id) == 0) {
            if (found != REAPER_PALETTE_NO_SELECTION)
                return REAPER_PALETTE_DISPATCH_AMBIGUOUS;
            found = index;
        }
    }
    if (found == REAPER_PALETTE_NO_SELECTION)
        return REAPER_PALETTE_DISPATCH_NOT_FOUND;
    if (selected_index != NULL) *selected_index = found;
    if ((granted_capabilities & actions[found].required_capabilities) !=
        actions[found].required_capabilities)
        return REAPER_PALETTE_DISPATCH_CAPABILITY_DENIED;
    if (!actions[found].handler(actions[found].context))
        return REAPER_PALETTE_DISPATCH_HANDLER_FAILED;
    return REAPER_PALETTE_DISPATCH_OK;
}
