#include "reaper/stdlib_host.h"

#include <stdio.h>
#include <string.h>

int main(void) {
    rpr_test_suite suite;
    const char *tmp_path = "reaper_stdlib_host_tmp.txt";
    const char *hello = "hello-reaper";
    const char *tail = "-v1";
    char buf[256];
    size_t len = 0U;
    uint64_t fsize = 0U;
    int64_t iv = 0;
    int bv = 0;
    int exit_code = -1;

    rpr_test_init(&suite, "stdlib_host");

    /* File I/O */
    rpr_test_assert_true(&suite, rpr_io_write_file(tmp_path, hello, strlen(hello)), "write_file");
    rpr_test_assert_true(&suite, rpr_io_exists(tmp_path), "exists_after_write");
    rpr_test_assert_true(&suite, rpr_io_append_file(tmp_path, tail, strlen(tail)), "append_file");
    rpr_test_assert_true(&suite, rpr_io_file_size(tmp_path, &fsize), "file_size");
    rpr_test_assert_eq_i64(&suite, (int64_t)fsize, 15, "file_size_value");
    rpr_test_assert_true(&suite, rpr_io_read_file(tmp_path, buf, sizeof(buf), &len), "read_file");
    rpr_test_assert_eq_str(&suite, buf, "hello-reaper-v1", "read_file_content");
    rpr_test_assert_true(&suite, rpr_io_remove_file(tmp_path), "remove_file");
    rpr_test_assert_true(&suite, !rpr_io_exists(tmp_path), "not_exists_after_remove");

    /* JSON */
    {
        const char *doc = "{\"name\":\"reaper\",\"version\":2,\"native\":true,\"nested\":{\"k\":1}}";
        rpr_test_assert_true(&suite, rpr_json_validate(doc, strlen(doc)), "json_valid");
        rpr_test_assert_true(&suite, !rpr_json_validate("{bad}", 5U), "json_invalid");
        rpr_test_assert_true(&suite, rpr_json_get_string_field(doc, strlen(doc), "name", buf, sizeof(buf), &len), "json_get_str");
        rpr_test_assert_eq_str(&suite, buf, "reaper", "json_str_val");
        rpr_test_assert_true(&suite, rpr_json_get_i64_field(doc, strlen(doc), "version", &iv), "json_get_i64");
        rpr_test_assert_eq_i64(&suite, iv, 2, "json_i64_val");
        rpr_test_assert_true(&suite, rpr_json_get_bool_field(doc, strlen(doc), "native", &bv), "json_get_bool");
        rpr_test_assert_eq_i64(&suite, (int64_t)bv, 1, "json_bool_val");
        rpr_test_assert_true(&suite, rpr_json_escape_string("a\"b\nc", 5U, buf, sizeof(buf), &len), "json_escape");
        rpr_test_assert_eq_str(&suite, buf, "\"a\\\"b\\nc\"", "json_escape_val");
    }

    /* Subprocess */
    rpr_test_assert_true(&suite, rpr_proc_run_capture("echo reaper-ok", buf, sizeof(buf), &len, &exit_code), "proc_run_capture");
    rpr_test_assert_eq_i64(&suite, (int64_t)exit_code, 0, "proc_exit_code");
    rpr_test_assert_true(&suite, strstr(buf, "reaper-ok") != NULL, "proc_stdout_contains");

    rpr_test_summary(&suite);
    return rpr_test_passed(&suite) ? 0 : 1;
}
