#ifndef REAPER_SELF_EXEC_H
#define REAPER_SELF_EXEC_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Validate that a path refers to an existing .rpr source file. */
int rpr_self_exec_is_valid_entry(const char *path);

/* Check and execute a .rpr entrypoint through a native reaper-c binary. */
int rpr_self_exec_run(
    const char *compiler_bin,
    const char *entry_rpr,
    char *out_buf,
    size_t out_cap,
    int *out_exit_code
);

#ifdef __cplusplus
}
#endif

#endif /* REAPER_SELF_EXEC_H */
