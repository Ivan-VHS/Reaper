#ifndef REAPER_NATIVE_X86_64_BACKEND_H
#define REAPER_NATIVE_X86_64_BACKEND_H

#include "reaper/elf64.h"
#include "reaper/typed_ir.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_NATIVE_X64_BACKEND_VERSION 1u
#define REAPER_NATIVE_X64_ENTRY_SYMBOL "reaper_native_entry"

typedef enum {
    REAPER_NATIVE_X64_OK = 0,
    REAPER_NATIVE_X64_INVALID_ARGUMENT,
    REAPER_NATIVE_X64_TARGET_MISMATCH,
    REAPER_NATIVE_X64_VERIFICATION_FAILED,
    REAPER_NATIVE_X64_UNSUPPORTED_SHAPE,
    REAPER_NATIVE_X64_UNSUPPORTED_TYPE,
    REAPER_NATIVE_X64_UNSUPPORTED_OPCODE,
    REAPER_NATIVE_X64_CAPACITY_ERROR,
    REAPER_NATIVE_X64_ENCODING_ERROR,
    REAPER_NATIVE_X64_OBJECT_ERROR
} ReaperNativeX64Status;

typedef struct {
    ReaperNativeX64Status status;
    size_t item_index;
    char message[192];
} ReaperNativeX64Error;

typedef struct {
    uint32_t version;
    uint32_t value_count;
    uint32_t stack_slot_count;
    uint32_t machine_instruction_count;
    uint32_t checked_failure_edges;
    uint64_t machine_code_bytes;
    uint64_t object_bytes;
    const char *target_triple;
    const char *abi;
    const char *object_format;
} ReaperNativeX64Report;

/*
 * Emit a deterministic ELF64 ET_REL object directly from verified
 * Canonical Typed IR v1.
 *
 * Qualified target:
 *   triple: x86_64-unknown-linux-gnu
 *   ABI:    System V AMD64, entry adapter described below
 *   format: little-endian ELF64 ET_REL / EM_X86_64
 *
 * The first supported shape is one parameter-free function, one basic
 * block and an i64/u32 return. Supported operations are const.i64,
 * add/sub/mul.i64, const.u32, add/sub/mul/div.u32 and copy.
 *
 * The exported entry has the host C signature:
 *   int32_t reaper_native_entry(uint64_t *result);
 *
 * It returns zero on success and non-zero for a null result pointer or
 * checked arithmetic failure. The result pointer is written only after success.
 *
 * Unsupported targets, function signatures, CFG shapes, types or opcodes
 * fail closed. This API emits an object file; it does not invoke a linker,
 * execute the object, or claim general Reaper source-language parity.
 *
 * output must be zero-initialized or previously destroyed with
 * reaper_elf64_buffer_destroy. On failure it remains empty.
 */
ReaperNativeX64Status reaper_backend_x86_64_sysv_elf64_emit(
    const ReaperTypedIrModule *module,
    ReaperElf64Buffer *output,
    ReaperNativeX64Report *report,
    ReaperNativeX64Error *error
);

const char *reaper_native_x64_status_name(ReaperNativeX64Status status);

#ifdef __cplusplus
}
#endif

#endif
