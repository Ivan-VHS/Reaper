#include "reaper/native_module.h"
#include "reaper/sha256.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

int main(int argc, char **argv) {
    ReaperNativeModule module = {0};
    char digest[65];
    char error[256];
    int (*entrypoint)(void);
    const char *module_path;
    void *symbol;

    expect(argc == 2, "test requires the built native module path");
    module_path = argv[1];
    expect(hash_file(module_path, digest), "test module digest should be readable");
    expect(!reaper_native_module_open(&module, module_path,
        "0000000000000000000000000000000000000000000000000000000000000000",
        error, sizeof error), "mismatched digest must be rejected before loading");
    expect(module.handle == NULL, "failed load must not leave a module handle");
    expect(!reaper_native_module_open(&module, "relative-module.dll", digest,
        error, sizeof error), "relative module paths must be rejected");
    expect(!reaper_native_module_open(&module, "x", digest,
        error, sizeof error), "short module paths must be rejected safely");

    expect(reaper_native_module_open(&module, module_path,
        digest, error, sizeof error), "pinned module should load");
    symbol = reaper_native_module_symbol(
        &module, "reaper_test_native_module_api", error, sizeof error);
    _Static_assert(sizeof symbol == sizeof entrypoint,
        "the host ABI must use equal-sized data and function pointers");
    memcpy(&entrypoint, &symbol, sizeof entrypoint);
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
