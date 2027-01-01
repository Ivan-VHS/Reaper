#ifndef REAPER_NATIVE_EXPRESSION_ELF64_H
#define REAPER_NATIVE_EXPRESSION_ELF64_H

#include "reaper/elf64.h"
#include "reaper/native_x86_64_backend.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    REAPER_NATIVE_EXPRESSION_OK = 0,
    REAPER_NATIVE_EXPRESSION_INVALID_ARGUMENT,
    REAPER_NATIVE_EXPRESSION_SOURCE_LIMIT,
    REAPER_NATIVE_EXPRESSION_LEXER_ERROR,
    REAPER_NATIVE_EXPRESSION_PARSER_ERROR,
    REAPER_NATIVE_EXPRESSION_HIR_ERROR,
    REAPER_NATIVE_EXPRESSION_MIR_ERROR,
    REAPER_NATIVE_EXPRESSION_LIR_ERROR,
    REAPER_NATIVE_EXPRESSION_TYPED_IR_ERROR,
    REAPER_NATIVE_EXPRESSION_UNSUPPORTED,
    REAPER_NATIVE_EXPRESSION_CODEGEN_ERROR,
    REAPER_NATIVE_EXPRESSION_STARTUP_ERROR,
    REAPER_NATIVE_EXPRESSION_LINK_ERROR
} ReaperNativeExpressionStatus;

typedef struct {
    ReaperNativeExpressionStatus status;
    size_t node_index;
    uint32_t line;
    uint32_t column;
    char message[192];
} ReaperNativeExpressionError;

typedef struct {
    uint32_t version;
    const char *source_target;
    const char *machine_target;
    const char *process_abi;
    const char *object_format;
    uint32_t source_ir_nodes;
    uint32_t machine_ir_values;
    uint64_t machine_code_bytes;
    uint64_t relocatable_object_bytes;
    uint64_t executable_image_bytes;
} ReaperNativeExpressionReport;

/*
 * Compile one integer Reaper expression to a static Linux x86-64 ET_EXEC image.
 *
 * Pipeline:
 *   Reaper lexer/parser -> verified HIR -> verified MIR -> verified LIR
 *   -> Canonical Typed IR v1 -> verified x86-64 Machine IR v1
 *   -> x86-64 machine code -> ELF64 ET_REL
 *   -> startup adapter + relocations -> Reaper static linker -> ELF64 ET_EXEC.
 *
 * Accepted source is the existing native expression grammar restricted to
 * i64 literals, unary +/- and binary +, -, *. Division, names, calls, floating
 * point, strings, collections, statements and multi-function programs fail
 * closed until their IR/runtime contracts are implemented.
 *
 * The returned executable is a static Linux x86-64 image with a tiny _start
 * adapter and no dynamic interpreter. Its process exit status is the low byte
 * of the expression result; checked arithmetic failure exits with status 1.
 *
 * output must be empty on entry. The caller owns a successful output buffer
 * and releases it with reaper_elf64_buffer_destroy. On failure it remains empty.
 */
ReaperNativeExpressionStatus reaper_native_compile_expression_elf64(
    const char *source,
    const char *source_name,
    ReaperElf64Buffer *output,
    ReaperNativeExpressionReport *report,
    ReaperNativeExpressionError *error
);

const char *reaper_native_expression_status_name(
    ReaperNativeExpressionStatus status
);

#ifdef __cplusplus
}
#endif

#endif