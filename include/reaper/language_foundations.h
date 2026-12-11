#ifndef REAPER_LANGUAGE_FOUNDATIONS_H
#define REAPER_LANGUAGE_FOUNDATIONS_H

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RPR_LF_MAX_SYMBOLS 128u
#define RPR_LF_MAX_PRODUCTIONS 512u
#define RPR_LF_MAX_RHS 256u
#define RPR_LF_MAX_EFFECTS 64u
#define RPR_LF_MAX_BORROWS 4096u

typedef enum {
    RPR_LF_OK = 0,
    RPR_LF_INVALID_ARGUMENT,
    RPR_LF_LIMIT_EXCEEDED,
    RPR_LF_INVALID_GRAMMAR,
    RPR_LF_INSUFFICIENT_CAPACITY
} rpr_lf_status;

typedef struct {
    const char *name;
    bool terminal;
} rpr_lf_symbol;

typedef struct {
    size_t lhs;
    const size_t *rhs;
    size_t rhs_count;
} rpr_lf_production;

typedef struct {
    const rpr_lf_symbol *symbols;
    size_t symbol_count;
    const rpr_lf_production *productions;
    size_t production_count;
    size_t start_symbol;
} rpr_lf_grammar;

typedef struct {
    bool found;
    size_t first_production;
    size_t second_production;
    size_t lookahead_symbol;
    bool lookahead_is_eof;
} rpr_lf_ll1_conflict;

typedef enum {
    RPR_LF_VARIANCE_COVARIANT = 0,
    RPR_LF_VARIANCE_CONTRAVARIANT,
    RPR_LF_VARIANCE_INVARIANT
} rpr_lf_variance;

typedef enum {
    RPR_LF_RELATION_EQUAL = 0,
    RPR_LF_RELATION_ACTUAL_IS_SUBTYPE,
    RPR_LF_RELATION_EXPECTED_IS_SUBTYPE,
    RPR_LF_RELATION_INCOMPARABLE
} rpr_lf_type_relation;

typedef struct {
    const char *place;
    const char *borrower;
    bool mutable_borrow;
} rpr_lf_borrow;

rpr_lf_status rpr_lf_grammar_validate(const rpr_lf_grammar *grammar);

/*
 * Computes FIRST and FOLLOW sets for a bounded context-free grammar.
 * Matrices are row-major with symbol_count columns. Only terminal columns
 * are set in FIRST/FOLLOW. Empty productions are represented by rhs_count=0.
 * EOF membership is returned separately in follow_eof.
 */
rpr_lf_status rpr_lf_grammar_analyze(
    const rpr_lf_grammar *grammar,
    bool *first_sets,
    bool *nullable,
    bool *follow_sets,
    bool *follow_eof,
    size_t matrix_capacity,
    size_t vector_capacity
);

/* Reports whether any nonterminal can derive a string beginning with itself. */
rpr_lf_status rpr_lf_grammar_has_left_recursion(
    const rpr_lf_grammar *grammar,
    bool *has_left_recursion,
    size_t *cycle_symbol
);

/*
 * Detects LL(1) prediction-set overlap. This is a useful ambiguity warning,
 * not a decision procedure for general CFG ambiguity.
 */
rpr_lf_status rpr_lf_grammar_find_ll1_conflict(
    const rpr_lf_grammar *grammar,
    const bool *first_sets,
    const bool *nullable,
    const bool *follow_sets,
    const bool *follow_eof,
    size_t matrix_capacity,
    size_t vector_capacity,
    rpr_lf_ll1_conflict *conflict
);

bool rpr_lf_variance_accepts(
    rpr_lf_variance variance,
    rpr_lf_type_relation relation
);

bool rpr_lf_effects_are_subset(
    const char *const *required,
    size_t required_count,
    const char *const *granted,
    size_t granted_count
);

/* Returns false on malformed input or an exclusive/shared overlap. */
bool rpr_lf_borrows_are_compatible(
    const rpr_lf_borrow *borrows,
    size_t borrow_count,
    size_t *first_conflict,
    size_t *second_conflict
);

#ifdef __cplusplus
}
#endif

#endif
