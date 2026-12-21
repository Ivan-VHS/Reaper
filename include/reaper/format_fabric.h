#ifndef REAPER_FORMAT_FABRIC_H
#define REAPER_FORMAT_FABRIC_H

/*
 * Reaper native format fabric v1.
 * Bounded C17 primitives with caller-owned buffers and explicit effects.
 */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_FORMAT_FABRIC_ABI_VERSION 1U
#define REAPER_JSON_HARD_MAX_DEPTH 128U
#define REAPER_JSON_HARD_MAX_TOKENS 65536U
#define REAPER_HTML_MAX_NESTING 64U
#define REAPER_HTML_MAX_URL_BYTES 512U
#define REAPER_SQL_MAX_QUERY_BYTES 4096U
#define REAPER_SQL_MAX_COLUMNS 16U
#define REAPER_SQL_IDENTIFIER_CAPACITY 64U
#define REAPER_MALBOLGE_MEMORY_WORDS 59049U
#define REAPER_MALBOLGE_WORD_MAX 59048U

typedef enum {
    REAPER_FORMAT_OK = 0,
    REAPER_FORMAT_INVALID_ARGUMENT = -1,
    REAPER_FORMAT_LIMIT_EXCEEDED = -2,
    REAPER_FORMAT_SYNTAX_ERROR = -3,
    REAPER_FORMAT_UNSUPPORTED = -4,
    REAPER_FORMAT_BUFFER_TOO_SMALL = -5,
    REAPER_FORMAT_CALLBACK_FAILED = -6,
    REAPER_FORMAT_STEP_LIMIT = -7,
    REAPER_FORMAT_NOT_HALTED = -8
} ReaperFormatStatus;

typedef struct {
    ReaperFormatStatus status;
    size_t offset;
    char message[128];
} ReaperFormatError;

typedef struct {
    size_t source_bytes;
    size_t token_count;
    size_t maximum_depth;
    size_t output_bytes;
} ReaperFormatReport;

typedef struct {
    size_t max_source_bytes;
    size_t max_tokens;
    size_t max_depth;
    size_t max_output_bytes;
} ReaperFormatBudget;

/* Strict RFC 8259 syntax and UTF-8 validation; no DOM or implicit allocation. */
ReaperFormatStatus reaper_json_validate_v1(
    const uint8_t *source, size_t source_size,
    const ReaperFormatBudget *budget,
    ReaperFormatReport *report, ReaperFormatError *error
);

/*
 * Safe HTML fragment profile (not a complete HTML5 parser).
 * Only a small structural tag set and https/mailto links are accepted.
 * output=NULL/capacity=0 is a sizing pass. Too-small buffers are untouched.
 */
ReaperFormatStatus reaper_html_sanitize_fragment_v1(
    const uint8_t *source, size_t source_size,
    char *output, size_t output_capacity, size_t *required_capacity,
    const ReaperFormatBudget *budget,
    ReaperFormatReport *report, ReaperFormatError *error
);

typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    uint8_t select_all;
    uint8_t has_where;
    uint8_t has_order;
    uint8_t order_descending;
    uint8_t has_limit;
    uint8_t parameter_count;
    uint16_t reserved;
    size_t projection_count;
    char projections[REAPER_SQL_MAX_COLUMNS][REAPER_SQL_IDENTIFIER_CAPACITY];
    char table[REAPER_SQL_IDENTIFIER_CAPACITY];
    char where_column[REAPER_SQL_IDENTIFIER_CAPACITY];
    char where_operator[3];
    char order_column[REAPER_SQL_IDENTIFIER_CAPACITY];
    uint64_t row_limit;
} ReaperSqlSelectPlan;

/*
 * Parse:
 * SELECT [*|column,...] FROM table
 *   [WHERE column (=|!=|<>|<|<=|>|>=) ?]
 *   [ORDER BY column [ASC|DESC]] [LIMIT integer] [;]
 * This single-table positional-parameter subset plans; it does not execute SQL.
 */
ReaperFormatStatus reaper_sql_plan_select_v1(
    const uint8_t *query, size_t query_size, size_t max_source_bytes,
    ReaperSqlSelectPlan *plan, ReaperFormatError *error
);

typedef struct {
    uint16_t memory[REAPER_MALBOLGE_MEMORY_WORDS];
    uint16_t accumulator;
    uint16_t code_pointer;
    uint16_t data_pointer;
    uint64_t steps;
    uint8_t loaded;
    uint8_t halted;
    uint8_t reserved[6];
} ReaperMalbolgeVm;

/* Input callback: 0 supplies one byte, positive means EOF, negative means failure. */
typedef int (*ReaperMalbolgeReadByte)(void *context, uint8_t *value);
/* Output callback: 0 means the byte was accepted; any other result is failure. */
typedef int (*ReaperMalbolgeWriteByte)(void *context, uint8_t value);

typedef struct {
    /* Cumulative maximum VM instructions across all resumptions of this VM. */
    uint64_t max_steps;
    size_t max_output_bytes;
} ReaperMalbolgeBudget;

typedef struct {
    ReaperMalbolgeReadByte read_byte;
    ReaperMalbolgeWriteByte write_byte;
    void *context;
} ReaperMalbolgeIo;

ReaperFormatStatus reaper_malbolge_load_v1(
    ReaperMalbolgeVm *vm, const uint8_t *source, size_t source_size,
    size_t max_source_bytes, ReaperFormatError *error
);

ReaperFormatStatus reaper_malbolge_run_v1(
    ReaperMalbolgeVm *vm, const ReaperMalbolgeIo *io,
    const ReaperMalbolgeBudget *budget,
    size_t *output_bytes, ReaperFormatError *error
);

const char *reaper_format_status_name(ReaperFormatStatus status);

#ifdef __cplusplus
}
#endif

#endif
