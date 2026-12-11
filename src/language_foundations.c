#include "reaper/language_foundations.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static bool rpr_lf_nonempty(const char *value) {
    return value != NULL && value[0] != '\0';
}

static bool rpr_lf_matrix_size(size_t symbol_count, size_t *out_size) {
    if (out_size == NULL || symbol_count == 0u ||
        symbol_count > RPR_LF_MAX_SYMBOLS ||
        symbol_count > SIZE_MAX / symbol_count) {
        return false;
    }
    *out_size = symbol_count * symbol_count;
    return true;
}

rpr_lf_status rpr_lf_grammar_validate(const rpr_lf_grammar *grammar) {
    if (grammar == NULL || grammar->symbols == NULL ||
        grammar->productions == NULL) {
        return RPR_LF_INVALID_ARGUMENT;
    }
    if (grammar->symbol_count == 0u ||
        grammar->symbol_count > RPR_LF_MAX_SYMBOLS ||
        grammar->production_count == 0u ||
        grammar->production_count > RPR_LF_MAX_PRODUCTIONS) {
        return RPR_LF_LIMIT_EXCEEDED;
    }
    if (grammar->start_symbol >= grammar->symbol_count ||
        grammar->symbols[grammar->start_symbol].terminal) {
        return RPR_LF_INVALID_GRAMMAR;
    }

    for (size_t index = 0u; index < grammar->symbol_count; ++index) {
        if (!rpr_lf_nonempty(grammar->symbols[index].name)) {
            return RPR_LF_INVALID_GRAMMAR;
        }
        for (size_t prior = 0u; prior < index; ++prior) {
            if (strcmp(grammar->symbols[index].name,
                       grammar->symbols[prior].name) == 0) {
                return RPR_LF_INVALID_GRAMMAR;
            }
        }
    }

    for (size_t index = 0u; index < grammar->production_count; ++index) {
        const rpr_lf_production *production = &grammar->productions[index];
        if (production->lhs >= grammar->symbol_count ||
            grammar->symbols[production->lhs].terminal ||
            production->rhs_count > RPR_LF_MAX_RHS ||
            (production->rhs_count > 0u && production->rhs == NULL)) {
            return RPR_LF_INVALID_GRAMMAR;
        }
        for (size_t rhs_index = 0u; rhs_index < production->rhs_count; ++rhs_index) {
            if (production->rhs[rhs_index] >= grammar->symbol_count) {
                return RPR_LF_INVALID_GRAMMAR;
            }
        }
    }
    return RPR_LF_OK;
}

static bool rpr_lf_add_first(
    bool *first_sets,
    size_t symbol_count,
    size_t destination,
    size_t source,
    bool *changed
) {
    bool local_change = false;
    for (size_t symbol = 0u; symbol < symbol_count; ++symbol) {
        const size_t destination_index = destination * symbol_count + symbol;
        const size_t source_index = source * symbol_count + symbol;
        if (first_sets[source_index] && !first_sets[destination_index]) {
            first_sets[destination_index] = true;
            local_change = true;
        }
    }
    if (local_change && changed != NULL) {
        *changed = true;
    }
    return local_change;
}

static void rpr_lf_add_follow(
    bool *follow_sets,
    size_t symbol_count,
    size_t destination,
    size_t source,
    bool *changed
) {
    for (size_t symbol = 0u; symbol < symbol_count; ++symbol) {
        const size_t destination_index = destination * symbol_count + symbol;
        const size_t source_index = source * symbol_count + symbol;
        if (follow_sets[source_index] && !follow_sets[destination_index]) {
            follow_sets[destination_index] = true;
            *changed = true;
        }
    }
}

rpr_lf_status rpr_lf_grammar_analyze(
    const rpr_lf_grammar *grammar,
    bool *first_sets,
    bool *nullable,
    bool *follow_sets,
    bool *follow_eof,
    size_t matrix_capacity,
    size_t vector_capacity
) {
    size_t matrix_size = 0u;
    rpr_lf_status status = rpr_lf_grammar_validate(grammar);
    if (status != RPR_LF_OK) {
        return status;
    }
    if (first_sets == NULL || nullable == NULL || follow_sets == NULL ||
        follow_eof == NULL ||
        !rpr_lf_matrix_size(grammar->symbol_count, &matrix_size)) {
        return RPR_LF_INVALID_ARGUMENT;
    }
    if (matrix_capacity < matrix_size ||
        vector_capacity < grammar->symbol_count) {
        return RPR_LF_INSUFFICIENT_CAPACITY;
    }

    const size_t symbol_count = grammar->symbol_count;
    const size_t maximum_passes = matrix_size + symbol_count + 1u;
    memset(first_sets, 0, matrix_size * sizeof(*first_sets));
    memset(nullable, 0, symbol_count * sizeof(*nullable));
    memset(follow_sets, 0, matrix_size * sizeof(*follow_sets));
    memset(follow_eof, 0, symbol_count * sizeof(*follow_eof));

    for (size_t symbol = 0u; symbol < symbol_count; ++symbol) {
        if (grammar->symbols[symbol].terminal) {
            first_sets[symbol * symbol_count + symbol] = true;
        }
    }

    bool changed = true;
    size_t passes = 0u;
    while (changed) {
        changed = false;
        if (++passes > maximum_passes) {
            return RPR_LF_INVALID_GRAMMAR;
        }
        for (size_t production_index = 0u;
             production_index < grammar->production_count;
             ++production_index) {
            const rpr_lf_production *production =
                &grammar->productions[production_index];
            bool production_nullable = true;

            for (size_t rhs_index = 0u;
                 rhs_index < production->rhs_count;
                 ++rhs_index) {
                const size_t item = production->rhs[rhs_index];
                if (grammar->symbols[item].terminal) {
                    const size_t target = production->lhs * symbol_count + item;
                    if (!first_sets[target]) {
                        first_sets[target] = true;
                        changed = true;
                    }
                    production_nullable = false;
                    break;
                }
                (void)rpr_lf_add_first(
                    first_sets, symbol_count, production->lhs, item, &changed
                );
                if (!nullable[item]) {
                    production_nullable = false;
                    break;
                }
            }
            if (production_nullable && !nullable[production->lhs]) {
                nullable[production->lhs] = true;
                changed = true;
            }
        }
    }

    follow_eof[grammar->start_symbol] = true;
    changed = true;
    passes = 0u;
    while (changed) {
        changed = false;
        if (++passes > maximum_passes) {
            return RPR_LF_INVALID_GRAMMAR;
        }
        for (size_t production_index = 0u;
             production_index < grammar->production_count;
             ++production_index) {
            const rpr_lf_production *production =
                &grammar->productions[production_index];

            for (size_t position = 0u;
                 position < production->rhs_count;
                 ++position) {
                const size_t target = production->rhs[position];
                if (grammar->symbols[target].terminal) {
                    continue;
                }

                bool suffix_nullable = true;
                for (size_t suffix = position + 1u;
                     suffix < production->rhs_count;
                     ++suffix) {
                    const size_t item = production->rhs[suffix];
                    if (grammar->symbols[item].terminal) {
                        const size_t index = target * symbol_count + item;
                        if (!follow_sets[index]) {
                            follow_sets[index] = true;
                            changed = true;
                        }
                        suffix_nullable = false;
                        break;
                    }
                    for (size_t symbol = 0u; symbol < symbol_count; ++symbol) {
                        const size_t source_index = item * symbol_count + symbol;
                        const size_t target_index = target * symbol_count + symbol;
                        if (first_sets[source_index] && !follow_sets[target_index]) {
                            follow_sets[target_index] = true;
                            changed = true;
                        }
                    }
                    if (!nullable[item]) {
                        suffix_nullable = false;
                        break;
                    }
                }

                if (suffix_nullable) {
                    rpr_lf_add_follow(
                        follow_sets, symbol_count, target, production->lhs, &changed
                    );
                    if (follow_eof[production->lhs] && !follow_eof[target]) {
                        follow_eof[target] = true;
                        changed = true;
                    }
                }
            }
        }
    }
    return RPR_LF_OK;
}

rpr_lf_status rpr_lf_grammar_has_left_recursion(
    const rpr_lf_grammar *grammar,
    bool *has_left_recursion,
    size_t *cycle_symbol
) {
    bool first_sets[RPR_LF_MAX_SYMBOLS * RPR_LF_MAX_SYMBOLS];
    bool nullable[RPR_LF_MAX_SYMBOLS];
    bool follow_sets[RPR_LF_MAX_SYMBOLS * RPR_LF_MAX_SYMBOLS];
    bool follow_eof[RPR_LF_MAX_SYMBOLS];
    bool reach[RPR_LF_MAX_SYMBOLS * RPR_LF_MAX_SYMBOLS];
    size_t matrix_size = 0u;
    rpr_lf_status status;

    if (has_left_recursion == NULL || cycle_symbol == NULL ||
        grammar == NULL ||
        !rpr_lf_matrix_size(grammar->symbol_count, &matrix_size)) {
        return RPR_LF_INVALID_ARGUMENT;
    }
    *has_left_recursion = false;
    *cycle_symbol = SIZE_MAX;
    memset(reach, 0, matrix_size * sizeof(*reach));

    status = rpr_lf_grammar_analyze(
        grammar, first_sets, nullable, follow_sets, follow_eof,
        RPR_LF_MAX_SYMBOLS * RPR_LF_MAX_SYMBOLS,
        RPR_LF_MAX_SYMBOLS
    );
    if (status != RPR_LF_OK) {
        return status;
    }

    const size_t symbol_count = grammar->symbol_count;
    for (size_t production_index = 0u;
         production_index < grammar->production_count;
         ++production_index) {
        const rpr_lf_production *production =
            &grammar->productions[production_index];
        for (size_t rhs_index = 0u;
             rhs_index < production->rhs_count;
             ++rhs_index) {
            const size_t item = production->rhs[rhs_index];
            if (grammar->symbols[item].terminal) {
                break;
            }
            reach[production->lhs * symbol_count + item] = true;
            if (!nullable[item]) {
                break;
            }
        }
    }

    for (size_t pivot = 0u; pivot < symbol_count; ++pivot) {
        for (size_t source = 0u; source < symbol_count; ++source) {
            if (!reach[source * symbol_count + pivot]) {
                continue;
            }
            for (size_t destination = 0u; destination < symbol_count; ++destination) {
                if (reach[pivot * symbol_count + destination]) {
                    reach[source * symbol_count + destination] = true;
                }
            }
        }
    }

    for (size_t symbol = 0u; symbol < symbol_count; ++symbol) {
        if (!grammar->symbols[symbol].terminal &&
            reach[symbol * symbol_count + symbol]) {
            *has_left_recursion = true;
            *cycle_symbol = symbol;
            break;
        }
    }
    return RPR_LF_OK;
}

static void rpr_lf_production_predict(
    const rpr_lf_grammar *grammar,
    const rpr_lf_production *production,
    const bool *first_sets,
    const bool *nullable,
    const bool *follow_sets,
    const bool *follow_eof,
    bool *predict,
    bool *predict_eof
) {
    const size_t symbol_count = grammar->symbol_count;
    bool production_nullable = true;
    memset(predict, 0, symbol_count * sizeof(*predict));
    *predict_eof = false;

    for (size_t rhs_index = 0u; rhs_index < production->rhs_count; ++rhs_index) {
        const size_t item = production->rhs[rhs_index];
        if (grammar->symbols[item].terminal) {
            predict[item] = true;
            production_nullable = false;
            break;
        }
        for (size_t symbol = 0u; symbol < symbol_count; ++symbol) {
            if (first_sets[item * symbol_count + symbol]) {
                predict[symbol] = true;
            }
        }
        if (!nullable[item]) {
            production_nullable = false;
            break;
        }
    }

    if (production_nullable) {
        for (size_t symbol = 0u; symbol < symbol_count; ++symbol) {
            if (follow_sets[production->lhs * symbol_count + symbol]) {
                predict[symbol] = true;
            }
        }
        *predict_eof = follow_eof[production->lhs];
    }
}

rpr_lf_status rpr_lf_grammar_find_ll1_conflict(
    const rpr_lf_grammar *grammar,
    const bool *first_sets,
    const bool *nullable,
    const bool *follow_sets,
    const bool *follow_eof,
    size_t matrix_capacity,
    size_t vector_capacity,
    rpr_lf_ll1_conflict *conflict
) {
    size_t matrix_size = 0u;
    rpr_lf_status status = rpr_lf_grammar_validate(grammar);
    bool left_predict[RPR_LF_MAX_SYMBOLS];
    bool right_predict[RPR_LF_MAX_SYMBOLS];
    bool left_eof = false;
    bool right_eof = false;

    if (status != RPR_LF_OK) {
        return status;
    }
    if (first_sets == NULL || nullable == NULL || follow_sets == NULL ||
        follow_eof == NULL || conflict == NULL ||
        !rpr_lf_matrix_size(grammar->symbol_count, &matrix_size)) {
        return RPR_LF_INVALID_ARGUMENT;
    }
    if (matrix_capacity < matrix_size ||
        vector_capacity < grammar->symbol_count) {
        return RPR_LF_INSUFFICIENT_CAPACITY;
    }

    conflict->found = false;
    conflict->first_production = SIZE_MAX;
    conflict->second_production = SIZE_MAX;
    conflict->lookahead_symbol = SIZE_MAX;
    conflict->lookahead_is_eof = false;

    for (size_t left = 0u; left < grammar->production_count; ++left) {
        const rpr_lf_production *left_production = &grammar->productions[left];
        rpr_lf_production_predict(
            grammar, left_production, first_sets, nullable,
            follow_sets, follow_eof, left_predict, &left_eof
        );
        for (size_t right = left + 1u;
             right < grammar->production_count;
             ++right) {
            const rpr_lf_production *right_production =
                &grammar->productions[right];
            if (left_production->lhs != right_production->lhs) {
                continue;
            }
            rpr_lf_production_predict(
                grammar, right_production, first_sets, nullable,
                follow_sets, follow_eof, right_predict, &right_eof
            );
            for (size_t symbol = 0u;
                 symbol < grammar->symbol_count;
                 ++symbol) {
                if (left_predict[symbol] && right_predict[symbol]) {
                    conflict->found = true;
                    conflict->first_production = left;
                    conflict->second_production = right;
                    conflict->lookahead_symbol = symbol;
                    return RPR_LF_OK;
                }
            }
            if (left_eof && right_eof) {
                conflict->found = true;
                conflict->first_production = left;
                conflict->second_production = right;
                conflict->lookahead_is_eof = true;
                return RPR_LF_OK;
            }
        }
    }
    return RPR_LF_OK;
}

bool rpr_lf_variance_accepts(
    rpr_lf_variance variance,
    rpr_lf_type_relation relation
) {
    if (relation == RPR_LF_RELATION_EQUAL) {
        return true;
    }
    if (variance == RPR_LF_VARIANCE_COVARIANT) {
        return relation == RPR_LF_RELATION_ACTUAL_IS_SUBTYPE;
    }
    if (variance == RPR_LF_VARIANCE_CONTRAVARIANT) {
        return relation == RPR_LF_RELATION_EXPECTED_IS_SUBTYPE;
    }
    return false;
}

static bool rpr_lf_effect_present(
    const char *effect,
    const char *const *values,
    size_t value_count
) {
    for (size_t index = 0u; index < value_count; ++index) {
        if (values[index] != NULL && strcmp(effect, values[index]) == 0) {
            return true;
        }
    }
    return false;
}

bool rpr_lf_effects_are_subset(
    const char *const *required,
    size_t required_count,
    const char *const *granted,
    size_t granted_count
) {
    if (required_count > RPR_LF_MAX_EFFECTS ||
        granted_count > RPR_LF_MAX_EFFECTS ||
        (required_count > 0u && required == NULL) ||
        (granted_count > 0u && granted == NULL)) {
        return false;
    }
    for (size_t index = 0u; index < required_count; ++index) {
        if (!rpr_lf_nonempty(required[index]) ||
            !rpr_lf_effect_present(required[index], granted, granted_count)) {
            return false;
        }
    }
    return true;
}

bool rpr_lf_borrows_are_compatible(
    const rpr_lf_borrow *borrows,
    size_t borrow_count,
    size_t *first_conflict,
    size_t *second_conflict
) {
    if (first_conflict != NULL) {
        *first_conflict = SIZE_MAX;
    }
    if (second_conflict != NULL) {
        *second_conflict = SIZE_MAX;
    }
    if (borrow_count > RPR_LF_MAX_BORROWS ||
        (borrow_count > 0u && borrows == NULL)) {
        return false;
    }

    for (size_t index = 0u; index < borrow_count; ++index) {
        if (!rpr_lf_nonempty(borrows[index].place) ||
            !rpr_lf_nonempty(borrows[index].borrower)) {
            return false;
        }
        for (size_t prior = 0u; prior < index; ++prior) {
            if (strcmp(borrows[index].place, borrows[prior].place) == 0 &&
                (borrows[index].mutable_borrow || borrows[prior].mutable_borrow)) {
                if (first_conflict != NULL) {
                    *first_conflict = prior;
                }
                if (second_conflict != NULL) {
                    *second_conflict = index;
                }
                return false;
            }
        }
    }
    return true;
}
