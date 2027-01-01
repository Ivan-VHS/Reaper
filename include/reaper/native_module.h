#ifndef REAPER_NATIVE_MODULE_H
#define REAPER_NATIVE_MODULE_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_NATIVE_MODULE_ABI_VERSION 1U
#define REAPER_NATIVE_MODULE_PATH_CAPACITY 4096U
#define REAPER_NATIVE_MODULE_SHA256_LENGTH 64U

/*
 * A native module is loaded only from an explicit absolute path and only after
 * its bytes match the caller's pinned lowercase SHA-256 digest. Loading executes
 * code in-process; the digest is an integrity pin, not a sandbox or publisher
 * identity check. The caller must synchronize close against active calls.
 */
typedef struct {
    void *handle;
    char canonical_path[REAPER_NATIVE_MODULE_PATH_CAPACITY];
    char sha256[REAPER_NATIVE_MODULE_SHA256_LENGTH + 1U];
} ReaperNativeModule;

int reaper_native_module_open(
    ReaperNativeModule *module,
    const char *absolute_path,
    const char expected_sha256[REAPER_NATIVE_MODULE_SHA256_LENGTH + 1U],
    char *error,
    size_t error_capacity
);

void *reaper_native_module_symbol(
    const ReaperNativeModule *module,
    const char *symbol_name,
    char *error,
    size_t error_capacity
);

int reaper_native_module_close(ReaperNativeModule *module);

#ifdef __cplusplus
}
#endif

#endif
