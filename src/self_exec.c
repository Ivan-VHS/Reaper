#include "reaper/self_exec.h"
#include "reaper/stdlib_host.h"

#include <stdio.h>
#include <string.h>

int rpr_self_exec_is_valid_entry(const char *path) {
    size_t len;
    if (path == NULL || path[0] == '\0') {
        return 0;
    }
    len = strlen(path);
    if (len < 5U || strcmp(path + len - 4U, ".rpr") != 0) {
        return 0;
    }
    return rpr_io_exists(path);
}

int rpr_self_exec_run(
    const char *compiler_bin,
    const char *entry_rpr,
    char *out_buf,
    size_t out_cap,
    int *out_exit_code
) {
    char cmd[1024];
    int written;
    if (compiler_bin == NULL || compiler_bin[0] == '\0') {
        return 0;
    }
    if (!rpr_self_exec_is_valid_entry(entry_rpr)) {
        return 0;
    }
    written = snprintf(
        cmd,
        sizeof(cmd),
        "\"%s\" --check-program \"%s\"",
        compiler_bin,
        entry_rpr
    );
    if (written <= 0 || (size_t)written >= sizeof(cmd)) {
        return 0;
    }
    return rpr_proc_run_capture(cmd, out_buf, out_cap, NULL, out_exit_code);
}
