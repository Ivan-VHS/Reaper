#define _XOPEN_SOURCE 700

#include "reaper/native_module.h"
#include "reaper/sha256.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <wchar.h>
#ifndef LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR
#define LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR 0x00000100
#endif
#ifndef LOAD_LIBRARY_SEARCH_SYSTEM32
#define LOAD_LIBRARY_SEARCH_SYSTEM32 0x00000800
#endif
#else
#include <dlfcn.h>
#include <limits.h>
#include <unistd.h>
#endif

static void write_error(char *output, size_t capacity, const char *message) {
    if (output == NULL || capacity == 0U) return;
    (void)snprintf(output, capacity, "%s", message != NULL ? message : "");
}

static int valid_sha256(const char *digest) {
    size_t index;
    if (digest == NULL || strlen(digest) != REAPER_NATIVE_MODULE_SHA256_LENGTH)
        return 0;
    for (index = 0U; index < REAPER_NATIVE_MODULE_SHA256_LENGTH; ++index) {
        const char ch = digest[index];
        if (!((ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f')))
            return 0;
    }
    return 1;
}

#if defined(_WIN32)

static wchar_t *utf8_to_wide(const char *path) {
    const int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, NULL, 0);
    wchar_t *wide;
    if (length <= 0 || length > 32768) return NULL;
    wide = (wchar_t *)calloc((size_t)length, sizeof *wide);
    if (wide == NULL) return NULL;
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, wide, length) == 0) {
        free(wide);
        return NULL;
    }
    return wide;
}

static int is_absolute_windows_path(const char *path) {
    size_t length;
    if (path == NULL) return 0;
    length = strlen(path);
    if (length < 3U) return 0;
    if (path[0] == '\\' && path[1] == '\\') return 1;
    return ((path[0] >= 'A' && path[0] <= 'Z')
            || (path[0] >= 'a' && path[0] <= 'z'))
        && path[1] == ':' && (path[2] == '\\' || path[2] == '/');
}

static int canonicalize_path(const char *path, char output[REAPER_NATIVE_MODULE_PATH_CAPACITY],
                             wchar_t **wide_output) {
    wchar_t *input = NULL;
    wchar_t *absolute = NULL;
    DWORD required;
    DWORD written;
    int utf8_length;
    int success = 0;

    if (!is_absolute_windows_path(path)) return 0;
    input = utf8_to_wide(path);
    if (input == NULL) return 0;
    required = GetFullPathNameW(input, 0, NULL, NULL);
    if (required == 0 || required >= 32768) goto cleanup;
    absolute = (wchar_t *)calloc((size_t)required + 1U, sizeof *absolute);
    if (absolute == NULL) goto cleanup;
    written = GetFullPathNameW(input, required + 1U, absolute, NULL);
    if (written == 0 || written > required) goto cleanup;

    utf8_length = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, absolute, -1,
                                      output, (int)REAPER_NATIVE_MODULE_PATH_CAPACITY,
                                      NULL, NULL);
    if (utf8_length <= 0) goto cleanup;
    *wide_output = absolute;
    absolute = NULL;
    success = 1;

cleanup:
    free(input);
    free(absolute);
    return success;
}

static int hash_file(const wchar_t *path, char output[65]) {
    FILE *file = NULL;
    ReaperSha256Context digest;
    unsigned char buffer[16384];
    size_t count;
    int result = 0;

    if (_wfopen_s(&file, path, L"rb") != 0 || file == NULL) return 0;
    reaper_sha256_init(&digest);
    while ((count = fread(buffer, 1U, sizeof buffer, file)) != 0U) {
        if (!reaper_sha256_update(&digest, buffer, count)) goto cleanup;
    }
    if (ferror(file)) goto cleanup;
    {
        unsigned char bytes[32];
        reaper_sha256_final(&digest, bytes);
        reaper_sha256_hex(bytes, output);
    }
    result = 1;

cleanup:
    fclose(file);
    return result;
}

#else

static int canonicalize_path(const char *path,
                             char output[REAPER_NATIVE_MODULE_PATH_CAPACITY]) {
    char *resolved;
    size_t length;
    if (path == NULL || path[0] != '/') return 0;
    resolved = realpath(path, NULL);
    if (resolved == NULL) return 0;
    length = strlen(resolved);
    if (length >= REAPER_NATIVE_MODULE_PATH_CAPACITY) {
        free(resolved);
        return 0;
    }
    memcpy(output, resolved, length + 1U);
    free(resolved);
    return 1;
}

static int hash_file(const char *path, char output[65]) {
    FILE *file = fopen(path, "rb");
    ReaperSha256Context digest;
    unsigned char buffer[16384];
    size_t count;
    int result = 0;

    if (file == NULL) return 0;
    reaper_sha256_init(&digest);
    while ((count = fread(buffer, 1U, sizeof buffer, file)) != 0U) {
        if (!reaper_sha256_update(&digest, buffer, count)) goto cleanup;
    }
    if (ferror(file)) goto cleanup;
    {
        unsigned char bytes[32];
        reaper_sha256_final(&digest, bytes);
        reaper_sha256_hex(bytes, output);
    }
    result = 1;

cleanup:
    fclose(file);
    return result;
}

#endif

int reaper_native_module_open(
    ReaperNativeModule *module,
    const char *absolute_path,
    const char expected_sha256[REAPER_NATIVE_MODULE_SHA256_LENGTH + 1U],
    char *error,
    size_t error_capacity
) {
    char actual_sha256[65] = {0};
#if defined(_WIN32)
    wchar_t *wide_path = NULL;
    HMODULE handle;
#else
    void *handle;
#endif

    if (module == NULL || module->handle != NULL || absolute_path == NULL
        || !valid_sha256(expected_sha256)) {
        write_error(error, error_capacity, "invalid module, path, state or SHA-256 pin");
        return 0;
    }

#if defined(_WIN32)
    if (!canonicalize_path(absolute_path, module->canonical_path, &wide_path)) {
        write_error(error, error_capacity, "module path must be absolute UTF-8 and resolvable");
        return 0;
    }
    if (!hash_file(wide_path, actual_sha256)) {
        free(wide_path);
        module->canonical_path[0] = '\0';
        write_error(error, error_capacity, "cannot read the native module for SHA-256 verification");
        return 0;
    }
#else
    if (!canonicalize_path(absolute_path, module->canonical_path)) {
        write_error(error, error_capacity, "module path must be an existing absolute path");
        return 0;
    }
    if (!hash_file(module->canonical_path, actual_sha256)) {
        module->canonical_path[0] = '\0';
        write_error(error, error_capacity, "cannot read the native module for SHA-256 verification");
        return 0;
    }
#endif

    if (memcmp(actual_sha256, expected_sha256, sizeof actual_sha256) != 0) {
#if defined(_WIN32)
        free(wide_path);
#endif
        module->canonical_path[0] = '\0';
        write_error(error, error_capacity, "native module SHA-256 does not match the pinned digest");
        return 0;
    }

#if defined(_WIN32)
    handle = LoadLibraryExW(wide_path, NULL,
        LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
    free(wide_path);
    if (handle == NULL) {
        module->canonical_path[0] = '\0';
        write_error(error, error_capacity, "LoadLibraryExW rejected the pinned native module");
        return 0;
    }
#else
    handle = dlopen(module->canonical_path, RTLD_NOW | RTLD_LOCAL);
    if (handle == NULL) {
        module->canonical_path[0] = '\0';
        write_error(error, error_capacity, dlerror());
        return 0;
    }
#endif

    module->handle = (void *)handle;
    memcpy(module->sha256, actual_sha256, sizeof module->sha256);
    write_error(error, error_capacity, "");
    return 1;
}

void *reaper_native_module_symbol(
    const ReaperNativeModule *module,
    const char *symbol_name,
    char *error,
    size_t error_capacity
) {
    if (module == NULL || module->handle == NULL || symbol_name == NULL
        || symbol_name[0] == '\0') {
        write_error(error, error_capacity, "native module is not open or symbol name is empty");
        return NULL;
    }
#if defined(_WIN32)
    {
        FARPROC symbol = GetProcAddress((HMODULE)module->handle, symbol_name);
        if (symbol == NULL) {
            write_error(error, error_capacity, "GetProcAddress could not find the requested export");
            return NULL;
        }
        write_error(error, error_capacity, "");
        return (void *)symbol;
    }
#else
    {
        void *symbol;
        (void)dlerror();
        symbol = dlsym(module->handle, symbol_name);
        {
            const char *message = dlerror();
            if (message != NULL) {
                write_error(error, error_capacity, message);
                return NULL;
            }
        }
        write_error(error, error_capacity, "");
        return symbol;
    }
#endif
}

int reaper_native_module_close(ReaperNativeModule *module) {
    int result;
    if (module == NULL) return 0;
    if (module->handle == NULL) {
        module->canonical_path[0] = '\0';
        module->sha256[0] = '\0';
        return 1;
    }
#if defined(_WIN32)
    result = FreeLibrary((HMODULE)module->handle) != 0;
#else
    result = dlclose(module->handle) == 0;
#endif
    if (result) {
        module->handle = NULL;
        module->canonical_path[0] = '\0';
        module->sha256[0] = '\0';
    }
    return result;
}
