#ifndef REAPER_STDLIB_HOST_H
#define REAPER_STDLIB_HOST_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* =========================================================================
 * Bounded File I/O
 * Return 1 on success, 0 on failure (buffer/size left unchanged on failure).
 * ========================================================================= */
int rpr_io_exists(const char *path);
int rpr_io_file_size(const char *path, uint64_t *out_size);
int rpr_io_read_file(const char *path, char *buffer, size_t capacity, size_t *out_len);
int rpr_io_write_file(const char *path, const char *data, size_t length);
int rpr_io_append_file(const char *path, const char *data, size_t length);
int rpr_io_remove_file(const char *path);

/* =========================================================================
 * Bounded JSON Utilities (validation, escaping, top-level field extraction)
 * Return 1 on success, 0 on failure or missing/invalid field.
 * ========================================================================= */
int rpr_json_validate(const char *json, size_t length);
int rpr_json_escape_string(const char *input, size_t input_len, char *output, size_t capacity, size_t *out_len);
int rpr_json_get_string_field(const char *json, size_t length, const char *key, char *out_buf, size_t out_cap, size_t *out_len);
int rpr_json_get_i64_field(const char *json, size_t length, const char *key, int64_t *out_value);
int rpr_json_get_bool_field(const char *json, size_t length, const char *key, int *out_value);

/* =========================================================================
 * Bounded Subprocess Execution
 * Executes command via host shell and captures stdout up to out_cap - 1 bytes.
 * Returns 1 when process launched and waited successfully, 0 on host error.
 * ========================================================================= */
int rpr_proc_run_capture(const char *command, char *out_buf, size_t out_cap, size_t *out_len, int *out_exit_code);

/* =========================================================================
 * Native C17 / Reaper Test Runner
 * ========================================================================= */
typedef struct rpr_test_suite {
    const char *name;
    size_t passed;
    size_t failed;
} rpr_test_suite;

void rpr_test_init(rpr_test_suite *suite, const char *name);
int rpr_test_assert_true(rpr_test_suite *suite, int condition, const char *label);
int rpr_test_assert_eq_i64(rpr_test_suite *suite, int64_t actual, int64_t expected, const char *label);
int rpr_test_assert_eq_str(rpr_test_suite *suite, const char *actual, const char *expected, const char *label);
int rpr_test_passed(const rpr_test_suite *suite);
void rpr_test_summary(const rpr_test_suite *suite);

#ifdef __cplusplus
}
#endif

#endif /* REAPER_STDLIB_HOST_H */
