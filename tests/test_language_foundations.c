#include "reaper/language_foundations.h"

#include <assert.h>
#include <stddef.h>

static void test_first_follow_and_nullable(void) {
    const rpr_lf_symbol symbols[] = {
        {"Expr", false},
        {"Tail", false},
        {"NUMBER", true},
        {"PLUS", true}
    };
    const size_t expr_rhs[] = {2u, 1u};
    const size_t tail_rhs[] = {3u, 2u, 1u};
    const rpr_lf_production productions[] = {
        {0u, expr_rhs, 2u},
        {1u, tail_rhs, 3u},
        {1u, NULL, 0u}
    };
    const rpr_lf_grammar grammar = {
        symbols, 4u, productions, 3u, 0u
    };
    bool first[RPR_LF_MAX_SYMBOLS * RPR_LF_MAX_SYMBOLS] = {false};
    bool nullable[RPR_LF_MAX_SYMBOLS] = {false};
    bool follow[RPR_LF_MAX_SYMBOLS * RPR_LF_MAX_SYMBOLS] = {false};
    bool follow_eof[RPR_LF_MAX_SYMBOLS] = {false};
    bool left_recursive = true;
    size_t cycle_symbol = 0u;
    rpr_lf_ll1_conflict conflict = {0};

    assert(rpr_lf_grammar_validate(&grammar) == RPR_LF_OK);
    assert(rpr_lf_grammar_analyze(
        &grammar, first, nullable, follow, follow_eof,
        RPR_LF_MAX_SYMBOLS * RPR_LF_MAX_SYMBOLS,
        RPR_LF_MAX_SYMBOLS
    ) == RPR_LF_OK);

    assert(first[0u * 4u + 2u]);
    assert(first[1u * 4u + 3u]);
    assert(follow[2u * 4u + 3u]); /* FIRST(Tail) propagates to FOLLOW(NUMBER). */
    assert(nullable[1u]);
    assert(follow_eof[0u]);
    assert(follow_eof[1u]);
    assert(rpr_lf_grammar_has_left_recursion(
        &grammar, &left_recursive, &cycle_symbol
    ) == RPR_LF_OK);
    assert(!left_recursive);

    assert(rpr_lf_grammar_find_ll1_conflict(
        &grammar, first, nullable, follow, follow_eof,
        RPR_LF_MAX_SYMBOLS * RPR_LF_MAX_SYMBOLS,
        RPR_LF_MAX_SYMBOLS,
        &conflict
    ) == RPR_LF_OK);
    assert(!conflict.found);
}

static void test_left_recursion_and_ll1_conflict(void) {
    const rpr_lf_symbol left_symbols[] = {
        {"Expr", false},
        {"ATOM", true},
        {"PLUS", true}
    };
    const size_t recursive_rhs[] = {0u, 2u, 1u};
    const size_t atom_rhs[] = {1u};
    const rpr_lf_production left_productions[] = {
        {0u, recursive_rhs, 3u},
        {0u, atom_rhs, 1u}
    };
    const rpr_lf_grammar left_grammar = {
        left_symbols, 3u, left_productions, 2u, 0u
    };
    bool recursive = false;
    size_t cycle_symbol = SIZE_MAX;

    assert(rpr_lf_grammar_has_left_recursion(
        &left_grammar, &recursive, &cycle_symbol
    ) == RPR_LF_OK);
    assert(recursive);
    assert(cycle_symbol == 0u);

    const rpr_lf_symbol conflict_symbols[] = {
        {"Start", false},
        {"ChoiceA", false},
        {"ChoiceB", false},
        {"TOKEN", true}
    };
    const size_t start_a[] = {1u};
    const size_t start_b[] = {2u};
    const size_t choice_a[] = {3u};
    const size_t choice_b[] = {3u};
    const rpr_lf_production conflict_productions[] = {
        {0u, start_a, 1u},
        {0u, start_b, 1u},
        {1u, choice_a, 1u},
        {2u, choice_b, 1u}
    };
    const rpr_lf_grammar conflict_grammar = {
        conflict_symbols, 4u, conflict_productions, 4u, 0u
    };
    bool first[RPR_LF_MAX_SYMBOLS * RPR_LF_MAX_SYMBOLS] = {false};
    bool nullable[RPR_LF_MAX_SYMBOLS] = {false};
    bool follow[RPR_LF_MAX_SYMBOLS * RPR_LF_MAX_SYMBOLS] = {false};
    bool follow_eof[RPR_LF_MAX_SYMBOLS] = {false};
    rpr_lf_ll1_conflict conflict = {0};

    assert(rpr_lf_grammar_analyze(
        &conflict_grammar, first, nullable, follow, follow_eof,
        RPR_LF_MAX_SYMBOLS * RPR_LF_MAX_SYMBOLS,
        RPR_LF_MAX_SYMBOLS
    ) == RPR_LF_OK);
    assert(rpr_lf_grammar_find_ll1_conflict(
        &conflict_grammar, first, nullable, follow, follow_eof,
        RPR_LF_MAX_SYMBOLS * RPR_LF_MAX_SYMBOLS,
        RPR_LF_MAX_SYMBOLS,
        &conflict
    ) == RPR_LF_OK);
    assert(conflict.found);
    assert(conflict.first_production == 0u);
    assert(conflict.second_production == 1u);
    assert(conflict.lookahead_symbol == 3u);
}

static void test_variance_effects_and_borrows(void) {
    const char *required[] = {"io.read", "memory.allocate"};
    const char *granted[] = {"io.read", "io.write", "memory.allocate"};
    const char *missing[] = {"io.read"};
    const rpr_lf_borrow shared[] = {
        {"buffer", "reader-a", false},
        {"buffer", "reader-b", false}
    };
    const rpr_lf_borrow conflict[] = {
        {"buffer", "writer", true},
        {"buffer", "reader", false}
    };
    size_t first = SIZE_MAX;
    size_t second = SIZE_MAX;

    assert(rpr_lf_variance_accepts(
        RPR_LF_VARIANCE_COVARIANT,
        RPR_LF_RELATION_ACTUAL_IS_SUBTYPE
    ));
    assert(rpr_lf_variance_accepts(
        RPR_LF_VARIANCE_CONTRAVARIANT,
        RPR_LF_RELATION_EXPECTED_IS_SUBTYPE
    ));
    assert(rpr_lf_variance_accepts(
        RPR_LF_VARIANCE_INVARIANT,
        RPR_LF_RELATION_EQUAL
    ));
    assert(!rpr_lf_variance_accepts(
        RPR_LF_VARIANCE_INVARIANT,
        RPR_LF_RELATION_ACTUAL_IS_SUBTYPE
    ));

    assert(rpr_lf_effects_are_subset(
        required, 2u, granted, 3u
    ));
    assert(!rpr_lf_effects_are_subset(
        required, 2u, missing, 1u
    ));

    assert(rpr_lf_borrows_are_compatible(
        shared, 2u, &first, &second
    ));
    assert(!rpr_lf_borrows_are_compatible(
        conflict, 2u, &first, &second
    ));
    assert(first == 0u && second == 1u);
}

static void test_invalid_grammar_and_bounds(void) {
    const rpr_lf_symbol symbols[] = {{"Start", false}};
    const size_t bad_rhs[] = {2u};
    const rpr_lf_production productions[] = {{0u, bad_rhs, 1u}};
    const rpr_lf_grammar grammar = {symbols, 1u, productions, 1u, 0u};
    const rpr_lf_symbol no_start_symbols[] = {{"TOKEN", true}};
    const rpr_lf_grammar no_start = {
        no_start_symbols, 1u, productions, 1u, 0u
    };

    assert(rpr_lf_grammar_validate(&grammar) == RPR_LF_INVALID_GRAMMAR);
    assert(rpr_lf_grammar_validate(&no_start) == RPR_LF_INVALID_GRAMMAR);
    assert(rpr_lf_grammar_validate(NULL) == RPR_LF_INVALID_ARGUMENT);
}

int main(void) {
    test_first_follow_and_nullable();
    test_left_recursion_and_ll1_conflict();
    test_variance_effects_and_borrows();
    test_invalid_grammar_and_bounds();
    return 0;
}
