#include "reaper/self_exec.h"
#include "reaper/stdlib_host.h"

#include <string.h>

int main(void) {
    rpr_test_suite suite;
    const char *tmp_rpr = "reaper_self_exec_tmp.rpr";
    const char *sample = "emit \"reaper-self-exec-ok\"\n";
    rpr_test_init(&suite, "self_exec");

    rpr_test_assert_true(&suite, !rpr_self_exec_is_valid_entry(NULL), "reject_null");
    rpr_test_assert_true(&suite, !rpr_self_exec_is_valid_entry("foo.py"), "reject_py");
    rpr_test_assert_true(&suite, !rpr_self_exec_is_valid_entry("missing.rpr"), "reject_missing");
    rpr_test_assert_true(&suite, rpr_io_write_file(tmp_rpr, sample, strlen(sample)), "write_tmp_rpr");
    rpr_test_assert_true(&suite, rpr_self_exec_is_valid_entry(tmp_rpr), "accept_existing_rpr");
    rpr_test_assert_true(&suite, rpr_io_remove_file(tmp_rpr), "cleanup_tmp_rpr");

    rpr_test_summary(&suite);
    return rpr_test_passed(&suite) ? 0 : 1;
}
