#include "reaper_ril_bridge.h"

#include <stdio.h>
#include <string.h>

static int expect(int condition, const char *message) {
    if (condition) return 0;
    fprintf(stderr, "bridge contract test failed: %s\n", message);
    return 1;
}

int main(void) {
    char diagnostic[128];
    int failures = 0;

    diagnostic[0] = '\0';
    failures += expect(
        reaper_ril_check(NULL, "module.ril", diagnostic, sizeof diagnostic) == 2,
        "check rejects a missing compiler path");
    failures += expect(
        strcmp(diagnostic, "rilc_path and source_path are required") == 0,
        "check reports the missing compiler path");

    diagnostic[0] = '\0';
    failures += expect(
        reaper_ril_build("rilc", "module.ril", "module.o", "asm", NULL, NULL,
                         diagnostic, sizeof diagnostic) == 2,
        "build rejects an unsupported output kind");
    failures += expect(
        strcmp(diagnostic, "emit_kind must be llvm, obj or exe") == 0,
        "build reports the unsupported output kind");

    failures += expect(
        reaper_ril_check(NULL, "module.ril", NULL, 0) == 2,
        "error reporting tolerates a null diagnostic buffer");

    if (failures != 0) return 1;
    puts("Reaper RIL bridge contracts: OK");
    return 0;
}
