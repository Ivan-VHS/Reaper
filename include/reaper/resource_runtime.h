#ifndef REAPER_RESOURCE_RUNTIME_H
#define REAPER_RESOURCE_RUNTIME_H

/*
 * Reaper Resource Runtime ABI v1.
 *
 * This header defines the stable C17 data layout and enum values for the
 * resource-runtime contract. It deliberately does not declare runtime
 * functions until the Alpha implementation is linked into a supported
 * target. A handle's ptr field is opaque and must never be dereferenced by
 * generated application code.
 */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_RESOURCE_RUNTIME_ABI 1U
#define REAPER_RESOURCE_HANDLE_ABI 1U
#define REAPER_RESOURCE_PATH_MAX_UTF8 4096U
#define REAPER_RESOURCE_WINDOWS_MAX_PATH_UTF16 260U
#define REAPER_RESOURCE_IO_BLOCK_MAX ((size_t)1048576U)

typedef enum reaper_resource_type_tag {
    REAPER_RESOURCE_IO_FILE = 1,
    REAPER_RESOURCE_DB_CONN = 2,
    REAPER_RESOURCE_DB_STMT = 3,
    REAPER_RESOURCE_MEMORY_REGION = 4,
    REAPER_RESOURCE_IO_FUTURE = 5
} reaper_resource_type_tag_t;

typedef enum reaper_resource_handle_flag {
    REAPER_RESOURCE_HANDLE_OPEN = UINT32_C(1) << 0,
    REAPER_RESOURCE_HANDLE_READABLE = UINT32_C(1) << 1,
    REAPER_RESOURCE_HANDLE_WRITABLE = UINT32_C(1) << 2,
    REAPER_RESOURCE_HANDLE_TRANSACTION_ACTIVE = UINT32_C(1) << 3,
    REAPER_RESOURCE_HANDLE_MAPPED = UINT32_C(1) << 4,
    REAPER_RESOURCE_HANDLE_ASYNC_PENDING = UINT32_C(1) << 5
} reaper_resource_handle_flag_t;

/*
 * Layout contract:
 *   generation: non-zero registry generation; never wraps.
 *   ptr: opaque payload; never a language-visible pointer.
 *   type_tag: stable nominal resource identity.
 *   flags: cached state only; registry state is authoritative.
 *
 * Registry lookup and generation validation are mandatory before payload
 * access. Copying this C struct does not copy ownership: source-language
 * Handle<T> values are linear and can only be moved or borrowed.
 */
typedef struct reaper_handle {
    uint64_t generation;
    uintptr_t ptr;
    uint32_t type_tag;
    uint32_t flags;
} reaper_handle_t;

typedef enum reaper_sys_error {
    REAPER_SYS_OK = 0,
    REAPER_SYS_INVALID_ARGUMENT = 1,
    REAPER_SYS_INVALID_PATH = 2,
    REAPER_SYS_PATH_ESCAPE = 3,
    REAPER_SYS_PATH_TOO_LONG = 4,
    REAPER_SYS_NOT_FOUND = 5,
    REAPER_SYS_PERMISSION_DENIED = 6,
    REAPER_SYS_RESOURCE_CLOSED = 7,
    REAPER_SYS_STALE_HANDLE = 8,
    REAPER_SYS_WRONG_RESOURCE_TYPE = 9,
    REAPER_SYS_BORROW_CONFLICT = 10,
    REAPER_SYS_IO_FAILURE = 11,
    REAPER_SYS_EOF = 12,
    REAPER_SYS_WOULD_BLOCK = 13,
    REAPER_SYS_BUSY = 14,
    REAPER_SYS_CONSTRAINT = 15,
    REAPER_SYS_SCHEMA_MISMATCH = 16,
    REAPER_SYS_DATABASE_CORRUPT = 17,
    REAPER_SYS_DISK_FULL = 18,
    REAPER_SYS_READ_ONLY = 19,
    REAPER_SYS_CANCELLED = 20,
    REAPER_SYS_UNSUPPORTED = 21,
    REAPER_SYS_OVERFLOW = 22,
    REAPER_SYS_OUT_OF_MEMORY = 23,
    REAPER_SYS_ADAPTER_UNAVAILABLE = 24,
    REAPER_SYS_TRANSACTION_ABORTED = 25
} reaper_sys_error_t;

typedef struct reaper_resource_error {
    reaper_sys_error_t code;
    int64_t native_code; /* Diagnostic only; never a language-level magic number. */
    uint64_t bytes_transferred;
} reaper_resource_error_t;

typedef struct reaper_path_view {
    const char *utf8_data;
    size_t byte_length;
} reaper_path_view_t;

typedef enum reaper_io_mode {
    REAPER_IO_BLOCKING = 1,
    REAPER_IO_ASYNC = 2
} reaper_io_mode_t;

typedef enum reaper_block_format {
    REAPER_BLOCK_BYTES = 1,
    REAPER_BLOCK_PCM_S16_LE = 2
} reaper_block_format_t;

typedef struct reaper_stream_block {
    const uint8_t *data;
    size_t byte_length;
    uint64_t sequence;
    uint64_t file_offset;
    reaper_block_format_t format;
} reaper_stream_block_t;

typedef enum reaper_mapping_flag {
    REAPER_MAPPING_READ = UINT32_C(1) << 0,
    REAPER_MAPPING_WRITE = UINT32_C(1) << 1
} reaper_mapping_flag_t;

#ifdef __cplusplus
}
static_assert(offsetof(reaper_handle_t, generation) == 0U, "handle generation ABI offset");
static_assert(offsetof(reaper_handle_t, ptr) == sizeof(uint64_t), "handle ptr ABI offset");
static_assert(offsetof(reaper_handle_t, type_tag) == sizeof(uint64_t) + sizeof(uintptr_t), "handle type tag ABI offset");
#else
_Static_assert(offsetof(reaper_handle_t, generation) == 0U, "handle generation ABI offset");
_Static_assert(offsetof(reaper_handle_t, ptr) == sizeof(uint64_t), "handle ptr ABI offset");
_Static_assert(offsetof(reaper_handle_t, type_tag) == sizeof(uint64_t) + sizeof(uintptr_t), "handle type tag ABI offset");
#endif

#ifdef __cplusplus
}
#endif

#endif
