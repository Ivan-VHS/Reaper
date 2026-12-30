#include "reaper/native_expression_elf64.h"

#include "reaper/compiler_ir.h"
#include "reaper/lexer.h"
#include "reaper/parser.h"
#include "reaper/typed_ir.h"
#include "reaper/elf64_link.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NATIVE_EXPRESSION_MAX_SOURCE (1024u * 1024u)
#define NATIVE_EXPRESSION_MAX_NODES REAPER_COMPILER_IR_MAX_NODES
#define NATIVE_EXPRESSION_IMAGE_BASE UINT64_C(0x400000)
#define NATIVE_EXPRESSION_PAGE_SIZE UINT64_C(4096)
#define NATIVE_EXPRESSION_FUNCTION_ID 9u
#define NATIVE_EXPRESSION_BLOCK_ID 10u
#define NATIVE_EXPRESSION_SOURCE_ID 7u

typedef struct {
    ReaperTypedIrValue *values;
    ReaperSpan *spans;
    size_t count;
    size_t capacity;
} TypedIrBuilder;

static ReaperNativeExpressionStatus fail(
    ReaperNativeExpressionError *error,
    ReaperNativeExpressionStatus status,
    size_t node_index,
    uint32_t line,
    uint32_t column,
    const char *message
) {
    if (error != NULL) {
        error->status = status;
        error->node_index = node_index;
        error->line = line;
        error->column = column;
        (void)snprintf(error->message, sizeof error->message, "%s",
                       message != NULL ? message : "native expression compilation failed");
    }
    return status;
}

static void source_position(
    const char *source,
    size_t source_length,
    size_t byte_offset,
    uint32_t *line,
    uint32_t *column
) {
    uint32_t current_line = 1u;
    uint32_t current_column = 1u;
    size_t index;
    if (byte_offset > source_length) byte_offset = source_length;
    for (index = 0u; index < byte_offset; ++index) {
        unsigned char ch = (unsigned char)source[index];
        if (ch == (unsigned char)'\n') {
            if (current_line != UINT32_MAX) ++current_line;
            current_column = 1u;
        } else if ((ch & 0xC0u) != 0x80u && current_column != UINT32_MAX) {
            ++current_column;
        }
    }
    if (line != NULL) *line = current_line;
    if (column != NULL) *column = current_column;
}

static uint32_t source_line_count(const char *source, size_t source_length) {
    uint32_t lines = 1u;
    for (size_t i = 0u; i < source_length; ++i) {
        if (source[i] == '\n' && lines != UINT32_MAX) ++lines;
    }
    return lines;
}

static int append_typed_value(
    TypedIrBuilder *builder,
    const ReaperAst *ast,
    const char *source,
    size_t source_length,
    size_t source_node_index,
    ReaperTypedIrOpcode opcode,
    uint32_t lhs,
    uint32_t rhs,
    int64_t immediate,
    uint32_t *value_id
) {
    const ReaperAstNode *node;
    ReaperSpan span;
    uint32_t start_line, start_column, end_line, end_column;
    if (builder == NULL || ast == NULL || source == NULL ||
        source_node_index >= ast->length || builder->count >= builder->capacity ||
        builder->count > (size_t)UINT32_MAX) return 0;
    node = &ast->items[source_node_index];
    if (node->byte_start > node->byte_end || node->byte_end > source_length)
        return 0;
    source_position(source, source_length, node->byte_start,
                    &start_line, &start_column);
    source_position(source, source_length, node->byte_end,
                    &end_line, &end_column);
    span.id = (uint32_t)builder->count + 1u;
    span.source_id = NATIVE_EXPRESSION_SOURCE_ID;
    span.byte_start = (uint64_t)node->byte_start;
    span.byte_end = (uint64_t)node->byte_end;
    span.start_line = start_line;
    span.start_column = start_column;
    span.end_line = end_line;
    span.end_column = end_column;
    builder->spans[builder->count] = span;

    builder->values[builder->count] = (ReaperTypedIrValue) {
        (uint32_t)builder->count,
        NATIVE_EXPRESSION_BLOCK_ID,
        1u,
        opcode,
        lhs,
        rhs,
        immediate,
        span.id
    };
    if (value_id != NULL) *value_id = (uint32_t)builder->count;
    ++builder->count;
    return 1;
}

static int build_typed_ir(
    const ReaperCompilerIrModule *lir,
    const ReaperAst *ast,
    const char *source,
    size_t source_length,
    TypedIrBuilder *builder,
    uint32_t *return_value,
    ReaperNativeExpressionError *error
) {
    uint32_t mapped_values[NATIVE_EXPRESSION_MAX_NODES];
    if (lir == NULL || ast == NULL || source == NULL || builder == NULL ||
        return_value == NULL || lir->stage != REAPER_COMPILER_IR_LIR ||
        lir->length == 0u || lir->length > NATIVE_EXPRESSION_MAX_NODES ||
        ast->length != lir->length) {
        (void)fail(error, REAPER_NATIVE_EXPRESSION_TYPED_IR_ERROR, 0u, 0u, 0u,
                   "verified LIR does not match the source AST shape");
        return 0;
    }

    for (size_t i = 0u; i < lir->length; ++i) {
        const ReaperCompilerIrNode *node = &lir->nodes[i];
        uint32_t output_id = REAPER_TIR_NO_ID;
        if (node->type != REAPER_COMPILER_IR_TYPE_I64) {
            (void)fail(error, REAPER_NATIVE_EXPRESSION_UNSUPPORTED, i,
                       node->span.line, node->span.column,
                       "direct x86-64 expression AOT currently accepts i64 values only");
            return 0;
        }

        switch (node->opcode) {
        case REAPER_COMPILER_IR_LIR_NATIVE_CONSTANT:
            if (!append_typed_value(builder, ast, source, source_length, i,
                    REAPER_TIR_OP_CONST_I64, REAPER_TIR_NO_ID,
                    REAPER_TIR_NO_ID, node->integer, &output_id)) {
                (void)fail(error, REAPER_NATIVE_EXPRESSION_TYPED_IR_ERROR, i,
                           node->span.line, node->span.column,
                           "cannot preserve source provenance for integer constant");
                return 0;
            }
            break;

        case REAPER_COMPILER_IR_LIR_NATIVE_ARITHMETIC: {
            ReaperTypedIrOpcode opcode;
            if (node->lhs >= i || node->rhs >= i) {
                (void)fail(error, REAPER_NATIVE_EXPRESSION_TYPED_IR_ERROR, i,
                           node->span.line, node->span.column,
                           "native arithmetic operands must reference earlier LIR values");
                return 0;
            }
            if (node->key[0] == '+' && node->key[1] == '\0')
                opcode = REAPER_TIR_OP_ADD_I64;
            else if (node->key[0] == '-' && node->key[1] == '\0')
                opcode = REAPER_TIR_OP_SUB_I64;
            else if (node->key[0] == '*' && node->key[1] == '\0')
                opcode = REAPER_TIR_OP_MUL_I64;
            else {
                (void)fail(error, REAPER_NATIVE_EXPRESSION_UNSUPPORTED, i,
                           node->span.line, node->span.column,
                           "direct x86-64 expression AOT supports +, - and *; division is not yet lowered");
                return 0;
            }
            if (!append_typed_value(builder, ast, source, source_length, i,
                    opcode, mapped_values[node->lhs], mapped_values[node->rhs],
                    0, &output_id)) {
                (void)fail(error, REAPER_NATIVE_EXPRESSION_TYPED_IR_ERROR, i,
                           node->span.line, node->span.column,
                           "cannot preserve source provenance for arithmetic operation");
                return 0;
            }
            break;
        }

        case REAPER_COMPILER_IR_LIR_NATIVE_UNARY:
            if (node->lhs >= i || node->rhs != REAPER_COMPILER_IR_NO_VALUE) {
                (void)fail(error, REAPER_NATIVE_EXPRESSION_TYPED_IR_ERROR, i,
                           node->span.line, node->span.column,
                           "unary operation has an invalid LIR operand");
                return 0;
            }
            if (node->key[0] == '+' && node->key[1] == '\0') {
                if (!append_typed_value(builder, ast, source, source_length, i,
                        REAPER_TIR_OP_COPY, mapped_values[node->lhs],
                        REAPER_TIR_NO_ID, 0, &output_id)) {
                    (void)fail(error, REAPER_NATIVE_EXPRESSION_TYPED_IR_ERROR, i,
                               node->span.line, node->span.column,
                               "cannot lower unary plus to a typed copy");
                    return 0;
                }
            } else if (node->key[0] == '-' && node->key[1] == '\0') {
                uint32_t zero_id = REAPER_TIR_NO_ID;
                if (!append_typed_value(builder, ast, source, source_length, i,
                        REAPER_TIR_OP_CONST_I64, REAPER_TIR_NO_ID,
                        REAPER_TIR_NO_ID, 0, &zero_id) ||
                    !append_typed_value(builder, ast, source, source_length, i,
                        REAPER_TIR_OP_SUB_I64, zero_id, mapped_values[node->lhs],
                        0, &output_id)) {
                    (void)fail(error, REAPER_NATIVE_EXPRESSION_TYPED_IR_ERROR, i,
                               node->span.line, node->span.column,
                               "cannot lower unary minus to checked i64 subtraction");
                    return 0;
                }
            } else {
                (void)fail(error, REAPER_NATIVE_EXPRESSION_UNSUPPORTED, i,
                           node->span.line, node->span.column,
                           "unsupported unary operator in native x86-64 expression AOT");
                return 0;
            }
            break;

        case REAPER_COMPILER_IR_LIR_NATIVE_NAME:
        case REAPER_COMPILER_IR_LIR_NATIVE_CALL:
        case REAPER_COMPILER_IR_LIR_NATIVE_PROPERTY:
            (void)fail(error, REAPER_NATIVE_EXPRESSION_UNSUPPORTED, i,
                       node->span.line, node->span.column,
                       "names, calls and property effects require semantic/runtime lowering before native AOT");
            return 0;

        default:
            (void)fail(error, REAPER_NATIVE_EXPRESSION_UNSUPPORTED, i,
                       node->span.line, node->span.column,
                       "LIR operation has no qualified x86-64 expression lowering");
            return 0;
        }
        mapped_values[i] = output_id;
    }

    *return_value = mapped_values[lir->length - 1u];
    return 1;
}

static ReaperElf64Status write_startup_object(
    ReaperElf64Buffer *output,
    ReaperElf64Error *error
) {
    static const uint8_t startup_code[] = {
        0x48u, 0x8Du, 0x3Du, 0x00u, 0x00u, 0x00u, 0x00u,
        0xE8u, 0x00u, 0x00u, 0x00u, 0x00u,
        0x85u, 0xC0u,
        0x75u, 0x0Fu,
        0x8Bu, 0x05u, 0x00u, 0x00u, 0x00u, 0x00u,
        0x89u, 0xC7u,
        0xB8u, 0x3Cu, 0x00u, 0x00u, 0x00u,
        0x0Fu, 0x05u,
        0xBFu, 0x01u, 0x00u, 0x00u, 0x00u,
        0xB8u, 0x3Cu, 0x00u, 0x00u, 0x00u,
        0x0Fu, 0x05u
    };
    static const ReaperElf64Section sections[] = {
        {".text", REAPER_ELF64_SHT_PROGBITS,
         REAPER_ELF64_SHF_ALLOC | REAPER_ELF64_SHF_EXECINSTR,
         16u, 0u, startup_code, sizeof startup_code},
        {".bss", REAPER_ELF64_SHT_NOBITS,
         REAPER_ELF64_SHF_ALLOC | REAPER_ELF64_SHF_WRITE,
         8u, 0u, NULL, 8u}
    };
    static const ReaperElf64Symbol symbols[] = {
        {"_start", 0u, 0u, sizeof startup_code,
         REAPER_ELF64_STB_GLOBAL, REAPER_ELF64_STT_FUNC, 0u},
        {"__reaper_result", 1u, 0u, 8u,
         REAPER_ELF64_STB_GLOBAL, REAPER_ELF64_STT_OBJECT, 0u},
        {"reaper_native_entry", REAPER_ELF64_NO_SECTION, 0u, 0u,
         REAPER_ELF64_STB_GLOBAL, REAPER_ELF64_STT_NOTYPE, 0u}
    };
    static const ReaperElf64Relocation relocations[] = {
        {0u, 3u, 1u, REAPER_ELF64_R_X86_64_PC32, -4},
        {0u, 8u, 2u, REAPER_ELF64_R_X86_64_PLT32, -4},
        {0u, 18u, 1u, REAPER_ELF64_R_X86_64_PC32, -4}
    };
    const ReaperElf64Object object = {
        sections, (uint32_t)(sizeof sections / sizeof sections[0]),
        symbols, (uint32_t)(sizeof symbols / sizeof symbols[0]),
        relocations, (uint32_t)(sizeof relocations / sizeof relocations[0])
    };
    return reaper_elf64_write_object(&object, output, error);
}

ReaperNativeExpressionStatus reaper_native_compile_expression_elf64(
    const char *source,
    const char *source_name,
    ReaperElf64Buffer *output,
    ReaperNativeExpressionReport *report,
    ReaperNativeExpressionError *error
) {
    ReaperTokenArray tokens = {0};
    ReaperLexError lex_error = {{0}, 0u, 0u};
    ReaperAst ast = {0};
    ReaperParseError parse_error = {{0}, 0u, 0u};
    ReaperCompilerIrNode *hir_nodes = NULL;
    ReaperCompilerIrNode *mir_nodes = NULL;
    ReaperCompilerIrNode *lir_nodes = NULL;
    ReaperCompilerIrModule hir = {0}, mir = {0}, lir = {0};
    ReaperCompilerIrError ir_error = {0};
    ReaperTypedIrType types[2] = {0};
    ReaperTypedIrFunction function = {0};
    ReaperTypedIrBlock block = {0};
    ReaperSourceFile source_file = {0};
    ReaperSourceMap source_map = {0};
    ReaperTypedIrModule typed_ir = {0};
    ReaperNativeX64Report machine_report = {0};
    ReaperNativeX64Error machine_error = {0};
    TypedIrBuilder builder = {0};
    uint32_t return_value = REAPER_TIR_NO_ID;
    ReaperElf64Buffer code_object = {0};
    ReaperElf64Buffer startup_object = {0};
    ReaperElf64Buffer objects[2] = {{0}};
    ReaperElf64Buffer executable = {0};
    ReaperElf64Error elf_error = {0};
    ReaperElf64LinkInput link_input = {0};
    ReaperNativeExpressionStatus status = REAPER_NATIVE_EXPRESSION_OK;
    ReaperNativeExpressionError local_error = {0};
    size_t source_length = 0u;
    size_t node_capacity = 0u;

    if (error == NULL) error = &local_error;
    memset(error, 0, sizeof *error);
    if (report != NULL) memset(report, 0, sizeof *report);

    if (source == NULL || source_name == NULL || source_name[0] == '\0' ||
        output == NULL) {
        return fail(error, REAPER_NATIVE_EXPRESSION_INVALID_ARGUMENT,
                    0u, 0u, 0u, "source, source name and empty output buffer are required");
    }
    if (output->data != NULL || output->size != 0u) {
        return fail(error, REAPER_NATIVE_EXPRESSION_INVALID_ARGUMENT,
                    0u, 0u, 0u, "output buffer must be empty");
    }

    source_length = strlen(source);
    if (source_length == 0u || source_length > NATIVE_EXPRESSION_MAX_SOURCE ||
        strlen(source_name) >= REAPER_COMPILER_IR_SOURCE_MAX) {
        return fail(error, REAPER_NATIVE_EXPRESSION_SOURCE_LIMIT,
                    0u, 0u, 0u, "source is empty or exceeds the bounded native expression input limit");
    }

    if (!reaper_lex(source, &tokens, &lex_error)) {
        status = fail(error, REAPER_NATIVE_EXPRESSION_LEXER_ERROR,
                      0u, (uint32_t)lex_error.line, (uint32_t)lex_error.column,
                      lex_error.message);
        goto cleanup;
    }
    if (!reaper_parse_expression(&tokens, &ast, &parse_error)) {
        status = fail(error, REAPER_NATIVE_EXPRESSION_PARSER_ERROR,
                      0u, (uint32_t)parse_error.line, (uint32_t)parse_error.column,
                      parse_error.message);
        goto cleanup;
    }

    node_capacity = ast.length;
    if (node_capacity == 0u || node_capacity > NATIVE_EXPRESSION_MAX_NODES ||
        node_capacity > SIZE_MAX / (2u * sizeof *builder.values)) {
        status = fail(error, REAPER_NATIVE_EXPRESSION_SOURCE_LIMIT,
                      0u, 0u, 0u, "expression AST exceeds the bounded native IR node limit");
        goto cleanup;
    }
    hir_nodes = (ReaperCompilerIrNode *)calloc(node_capacity, sizeof *hir_nodes);
    mir_nodes = (ReaperCompilerIrNode *)calloc(node_capacity, sizeof *mir_nodes);
    lir_nodes = (ReaperCompilerIrNode *)calloc(node_capacity, sizeof *lir_nodes);
    builder.capacity = node_capacity * 2u;
    builder.values = (ReaperTypedIrValue *)calloc(builder.capacity, sizeof *builder.values);
    builder.spans = (ReaperSpan *)calloc(builder.capacity, sizeof *builder.spans);
    if (hir_nodes == NULL || mir_nodes == NULL || lir_nodes == NULL ||
        builder.values == NULL || builder.spans == NULL) {
        status = fail(error, REAPER_NATIVE_EXPRESSION_INVALID_ARGUMENT,
                      0u, 0u, 0u, "unable to allocate bounded native compiler storage");
        goto cleanup;
    }

    if (!reaper_compiler_ir_lower_ast_to_hir(
            &ast, source_name, hir_nodes, node_capacity, &hir, &ir_error) ||
        !reaper_compiler_ir_verify(&hir, REAPER_COMPILER_IR_HIR, &ir_error)) {
        status = fail(error, REAPER_NATIVE_EXPRESSION_HIR_ERROR,
                      ir_error.node_index, ir_error.span.line, ir_error.span.column,
                      ir_error.message);
        goto cleanup;
    }
    if (!reaper_compiler_ir_lower_hir_to_mir(
            &hir, mir_nodes, node_capacity, &mir, &ir_error) ||
        !reaper_compiler_ir_verify(&mir, REAPER_COMPILER_IR_MIR, &ir_error)) {
        status = fail(error, REAPER_NATIVE_EXPRESSION_MIR_ERROR,
                      ir_error.node_index, ir_error.span.line, ir_error.span.column,
                      ir_error.message);
        goto cleanup;
    }
    if (!reaper_compiler_ir_lower_mir_to_lir(
            &mir, "x86_64-unknown-linux-gnu", lir_nodes, node_capacity,
            &lir, &ir_error) ||
        !reaper_compiler_ir_verify(&lir, REAPER_COMPILER_IR_LIR, &ir_error)) {
        status = fail(error, REAPER_NATIVE_EXPRESSION_LIR_ERROR,
                      ir_error.node_index, ir_error.span.line, ir_error.span.column,
                      ir_error.message);
        goto cleanup;
    }

    if (!build_typed_ir(&lir, &ast, source, source_length, &builder,
                        &return_value, error)) {
        status = error->status;
        goto cleanup;
    }

    types[0] = (ReaperTypedIrType) {
        0u, REAPER_TIR_TYPE_UNIT, REAPER_TIR_TYPE_FLAG_NONE, REAPER_TIR_NO_ID,
        0u, 0u, 1u, 0u, 0u, 1u, "unit"
    };
    types[1] = (ReaperTypedIrType) {
        1u, REAPER_TIR_TYPE_I64, REAPER_TIR_TYPE_FLAG_NONE, REAPER_TIR_NO_ID,
        0u, 8u, 8u, 0u, 0u, 1u, "i64"
    };
    source_file.id = NATIVE_EXPRESSION_SOURCE_ID;
    source_file.path = source_name;
    source_file.contents = (const unsigned char *)source;
    source_file.byte_length = (uint64_t)source_length;
    source_file.line_count = source_line_count(source, source_length);
    source_map.files = &source_file;
    source_map.file_count = 1u;
    source_map.spans = builder.spans;
    source_map.span_count = builder.count;
    function = (ReaperTypedIrFunction) {
        NATIVE_EXPRESSION_FUNCTION_ID, "reaper_native_expression",
        1u, 0u, 0u, 0u, 1u, NATIVE_EXPRESSION_BLOCK_ID,
        builder.spans[builder.count - 1u].id
    };
    block = (ReaperTypedIrBlock) {
        NATIVE_EXPRESSION_BLOCK_ID, NATIVE_EXPRESSION_FUNCTION_ID,
        0u, (uint32_t)builder.count, REAPER_TIR_TERM_RETURN,
        return_value, REAPER_TIR_NO_ID, REAPER_TIR_NO_ID,
        builder.spans[builder.count - 1u].id
    };
    typed_ir = (ReaperTypedIrModule) {
        REAPER_TIR_VERSION, "x86_64-unknown-linux-gnu", 8u, 8u,
        source_map, types, 2u, NULL, 0u, NULL, 0u,
        builder.values, builder.count, &block, 1u, &function, 1u
    };
    if (!reaper_typed_ir_verify(&typed_ir, NULL)) {
        status = fail(error, REAPER_NATIVE_EXPRESSION_TYPED_IR_ERROR,
                      0u, 0u, 0u, "compiler LIR adapter produced invalid Canonical Typed IR v1");
        goto cleanup;
    }

    if (reaper_backend_x86_64_sysv_elf64_emit(
            &typed_ir, &code_object, &machine_report, &machine_error) != REAPER_NATIVE_X64_OK) {
        status = fail(error, REAPER_NATIVE_EXPRESSION_CODEGEN_ERROR,
                      machine_error.item_index, 0u, 0u, machine_error.message);
        goto cleanup;
    }
    if (write_startup_object(&startup_object, &elf_error) != REAPER_ELF64_OK) {
        status = fail(error, REAPER_NATIVE_EXPRESSION_STARTUP_ERROR,
                      elf_error.item_index, 0u, 0u, elf_error.message);
        goto cleanup;
    }

    objects[0] = startup_object;
    objects[1] = code_object;
    link_input.objects = objects;
    link_input.object_count = 2u;
    link_input.entry_symbol = "_start";
    link_input.image_base = NATIVE_EXPRESSION_IMAGE_BASE;
    link_input.page_size = NATIVE_EXPRESSION_PAGE_SIZE;
    if (reaper_elf64_link(&link_input, &executable, &elf_error) != REAPER_ELF64_OK) {
        status = fail(error, REAPER_NATIVE_EXPRESSION_LINK_ERROR,
                      elf_error.item_index, 0u, 0u, elf_error.message);
        goto cleanup;
    }

    *output = executable;
    executable.data = NULL;
    executable.size = 0u;
    if (report != NULL) {
        report->version = 1u;
        report->source_target = "reaper.expression.i64.v1";
        report->machine_target = machine_report.target_triple;
        report->process_abi = machine_report.abi;
        report->object_format = "elf64-et-exec";
        report->source_ir_nodes = (uint32_t)lir.length;
        report->machine_ir_values = (uint32_t)builder.count;
        report->machine_code_bytes = machine_report.machine_code_bytes;
        report->relocatable_object_bytes = code_object.size + startup_object.size;
        report->executable_image_bytes = output->size;
    }
    status = REAPER_NATIVE_EXPRESSION_OK;

cleanup:
    reaper_elf64_buffer_destroy(&executable);
    reaper_elf64_buffer_destroy(&code_object);
    reaper_elf64_buffer_destroy(&startup_object);
    reaper_ast_free(&ast);
    reaper_tokens_free(&tokens);
    free(builder.spans);
    free(builder.values);
    free(lir_nodes);
    free(mir_nodes);
    free(hir_nodes);
    if (status != REAPER_NATIVE_EXPRESSION_OK && output != NULL) {
        output->data = NULL;
        output->size = 0u;
    }
    return status;
}

const char *reaper_native_expression_status_name(
    ReaperNativeExpressionStatus status
) {
    switch (status) {
    case REAPER_NATIVE_EXPRESSION_OK: return "ok";
    case REAPER_NATIVE_EXPRESSION_INVALID_ARGUMENT: return "invalid-argument";
    case REAPER_NATIVE_EXPRESSION_SOURCE_LIMIT: return "source-limit";
    case REAPER_NATIVE_EXPRESSION_LEXER_ERROR: return "lexer-error";
    case REAPER_NATIVE_EXPRESSION_PARSER_ERROR: return "parser-error";
    case REAPER_NATIVE_EXPRESSION_HIR_ERROR: return "hir-error";
    case REAPER_NATIVE_EXPRESSION_MIR_ERROR: return "mir-error";
    case REAPER_NATIVE_EXPRESSION_LIR_ERROR: return "lir-error";
    case REAPER_NATIVE_EXPRESSION_TYPED_IR_ERROR: return "typed-ir-error";
    case REAPER_NATIVE_EXPRESSION_UNSUPPORTED: return "unsupported";
    case REAPER_NATIVE_EXPRESSION_CODEGEN_ERROR: return "codegen-error";
    case REAPER_NATIVE_EXPRESSION_STARTUP_ERROR: return "startup-error";
    case REAPER_NATIVE_EXPRESSION_LINK_ERROR: return "link-error";
    default: return "unknown";
    }
}
