#include "reaper/self_exec.h"
#include "reaper/stdlib_host.h"

#include <stdio.h>
#include <string.h>

static void print_usage(void) {
    printf("Usage: reaper-exec <entry.rpr> [--compiler <reaper-c>]\n");
    printf("       reaper-exec --check <entry.rpr> [--compiler <reaper-c>]\n");
}

int main(int argc, char **argv) {
    const char *compiler = "reaper-c";
    const char *entry = NULL;
    char out_buf[65536];
    int exit_code = 1;
    int i;

    if (argc < 2) {
        print_usage();
        return 2;
    }

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            print_usage();
            return 0;
        }
        if (strcmp(argv[i], "--check") == 0) {
            continue;
        }
        if (strcmp(argv[i], "--compiler") == 0 && i + 1 < argc) {
            compiler = argv[++i];
            continue;
        }
        if (entry == NULL) {
            entry = argv[i];
        }
    }

    if (entry == NULL) {
        fprintf(stderr, "ERROR: no .rpr entrypoint supplied\n");
        return 2;
    }

    if (!rpr_self_exec_is_valid_entry(entry)) {
        fprintf(stderr, "ERROR: invalid or missing .rpr entrypoint: %s\n", entry);
        return 1;
    }

    out_buf[0] = '\0';
    if (!rpr_self_exec_run(compiler, entry, out_buf, sizeof(out_buf), &exit_code)) {
        fprintf(stderr, "ERROR: failed to execute %s via %s\n", entry, compiler);
        return 1;
    }

    if (out_buf[0] != '\0') {
        printf("%s", out_buf);
    }
    return exit_code;
}
