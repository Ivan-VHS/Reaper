#include "reaper_ril_bridge.h"

#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <process.h>
static int run_argv(char *const argv[]) {
    intptr_t result = _spawnvp(_P_WAIT, argv[0], (const char * const *)argv);
    return result < 0 ? 127 : (int)result;
}
#else
#include <errno.h>
#include <spawn.h>
#include <sys/types.h>
#include <sys/wait.h>
extern char **environ;
static int run_argv(char *const argv[]) {
    pid_t child = 0;
    int spawn_status = posix_spawnp(&child, argv[0], NULL, NULL, argv, environ);
    if (spawn_status != 0) return 127;

    int status = 0;
    for (;;) {
        if (waitpid(child, &status, 0) >= 0) break;
        if (errno != EINTR) return 127;
    }
    if (WIFEXITED(status)) return WEXITSTATUS(status);
    return 128;
}
#endif

static void set_error(char *buffer, size_t capacity, const char *message) {
    if (buffer == NULL || capacity == 0) return;
    (void)snprintf(buffer, capacity, "%s", message);
}

int reaper_ril_check(const char *rilc_path,
                     const char *source_path,
                     char *error_out,
                     size_t error_capacity) {
    if (rilc_path == NULL || source_path == NULL) {
        set_error(error_out, error_capacity, "rilc_path and source_path are required");
        return 2;
    }
    char *argv[] = {(char *)rilc_path, "check", (char *)source_path, NULL};
    int result = run_argv(argv);
    if (result != 0) set_error(error_out, error_capacity, "RIL validation failed; see compiler diagnostics on stderr");
    else set_error(error_out, error_capacity, "");
    return result;
}

int reaper_ril_build(const char *rilc_path,
                     const char *source_path,
                     const char *output_path,
                     const char *emit_kind,
                     const char *target_triple,
                     const char *cpu_name,
                     char *error_out,
                     size_t error_capacity) {
    if (rilc_path == NULL || source_path == NULL || output_path == NULL || emit_kind == NULL) {
        set_error(error_out, error_capacity, "rilc_path, source_path, output_path and emit_kind are required");
        return 2;
    }
    if (strcmp(emit_kind, "llvm") != 0 && strcmp(emit_kind, "obj") != 0 && strcmp(emit_kind, "exe") != 0) {
        set_error(error_out, error_capacity, "emit_kind must be llvm, obj or exe");
        return 2;
    }
    char *argv[16];
    size_t n = 0;
    argv[n++] = (char *)rilc_path;
    argv[n++] = "build";
    argv[n++] = (char *)source_path;
    argv[n++] = "--emit";
    argv[n++] = (char *)emit_kind;
    argv[n++] = "-o";
    argv[n++] = (char *)output_path;
    if (target_triple != NULL && target_triple[0] != '\0') {
        argv[n++] = "--target";
        argv[n++] = (char *)target_triple;
    }
    if (cpu_name != NULL && cpu_name[0] != '\0') {
        argv[n++] = "--cpu";
        argv[n++] = (char *)cpu_name;
    }
    argv[n] = NULL;
    int result = run_argv(argv);
    if (result != 0) set_error(error_out, error_capacity, "RIL build failed; see compiler diagnostics on stderr");
    else set_error(error_out, error_capacity, "");
    return result;
}
