#include "reaper/native_module.h"
#include "reaper/sha256.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef REAPER_TEST_MODULE_PATH
#error REAPER_TEST_MODULE_PATH must identify the built test module
#endif

static int hash_file(const char *path, char output[65]) {
    FILE *file = fopen(path, "rb");
    ReaperSha256Context digest;
    unsigned char buffer[8192];
    size_t count;
    if (file == NULL) return 0;
    reaper_sha256_init(&digest);
    while ((count = fread(buffer, 1U, sizeof buffer, file)) != 0U) {
        if (!reaper_sha256_update(&digest, buffer, count)) {
            fclose(file);
            return 0;
        }
    }
    if (ferror(file)) {
        fclose(file);
        return 0;
    }
    fclose(file);
    {
        unsigned char bytes[32];
        reaper_sha256_final(&digest, bytes);
        reaper_sha256_hex(bytes, output);
    }
    return 1;
}

static void expect(int condition, const char *message) {
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", message);
        exit(1);
    }
}

int main(void) {
    ReaperNativeModule module = {0};
    char digest[65];
    char error[256];
    int (*entrypoint)(void);

    expect(hash_file(REAPER_TEST_MODULE_PATH, digest), "test module digest should be readable");
    expect(!reaper_native_module_open(&module, REAPER_TEST_MODULE_PATH,
        "0000000000000000000000000000000000000000000000000000000000000000",
        error, sizeof error), "mismatched digest must be rejected before loading");
    expect(module.handle == NULL, "failed load must not leave a module handle");
    expect(!reaper_native_module_open(&module, "relative-module.dll", digest,
        error, sizeof error), "relative module paths must be rejected");

    expect(reaper_native_module_open(&module, REAPER_TEST_MODULE_PATH,
        digest, error, sizeof error), error[0] == '\0' ? "pinned module should load" : error);
    entrypoint = (int (*)(void))reaper_native_module_symbol(
        &module, "reaper_test_native_module_api", error, sizeof error);
    expect(entrypoint != NULL, "versioned test entrypoint should be exported");
    expect(entrypoint() == 73, "loaded test entrypoint should return its contract value");
    expect(reaper_native_module_symbol(&module, "missing_export", error, sizeof error) == NULL,
        "missing symbol must be reported");
    expect(reaper_native_module_close(&module), "module should close");
    expect(module.handle == NULL, "close should clear the module handle");
    expect(reaper_native_module_close(&module), "closing an already closed module is harmless");

    puts("Reaper native module tests passed.");
    return 0;
}
