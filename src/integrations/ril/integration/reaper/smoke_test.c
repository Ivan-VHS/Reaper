#include "reaper_ril_bridge.h"

#include <stdio.h>

int main(int argc, char **argv) {
    if (argc != 4) {
        fprintf(stderr, "usage: %s <rilc-path> <source.ril> <output.o>\n", argv[0]);
        return 2;
    }
    char diagnostic[256];
    int status = reaper_ril_check(argv[1], argv[2], diagnostic, sizeof diagnostic);
    if (status != 0) {
        fprintf(stderr, "check: %s\n", diagnostic);
        return status;
    }
    status = reaper_ril_build(argv[1], argv[2], argv[3], "obj", NULL, NULL,
                              diagnostic, sizeof diagnostic);
    if (status != 0) {
        fprintf(stderr, "build: %s\n", diagnostic);
        return status;
    }
    puts("Reaper RIL bridge: OK");
    return 0;
}
