#ifndef REAPER_COMPILER_PIPELINE_H
#define REAPER_COMPILER_PIPELINE_H

#include "reaper/compiler_ir.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    REAPER_COMPILER_PIPELINE_STAGE_NONE = 0,
    REAPER_COMPILER_PIPELINE_STAGE_ARGUMENTS,
    REAPER_COMPILER_PIPELINE_STAGE_LEXER,
    REAPER_COMPILER_PIPELINE_STAGE_PARSER,
    REAPER_COMPILER_PIPELINE_STAGE_ALLOCATION,
    REAPER_COMPILER_PIPELINE_STAGE_HIR,
    REAPER_COMPILER_PIPELINE_STAGE_MIR,
    REAPER_COMPILER_PIPELINE_STAGE_LIR,
    REAPER_COMPILER_PIPELINE_STAGE_C17
} ReaperCompilerPipelineStage;

typedef struct {
    ReaperCompilerPipelineStage stage;
    size_t node_index;
    size_t line;
    size_t column;
    char source[REAPER_COMPILER_IR_SOURCE_MAX];
    char message[192];
} ReaperCompilerPipelineError;

/*
 * Compile one bounded Reaper expression through the native typed pipeline:
 * source -> tokens -> expression AST -> verified HIR -> verified MIR ->
 * verified LIR -> deterministic C17 instruction-table source.
 *
 * This is a source-emission API, not a machine-code compiler or a complete
 * .rpr program compiler. The accepted grammar and operators are exactly the
 * subset implemented by the native expression frontend and typed IR v1.
 *
 * All output storage belongs to the caller. On failure, output_length is set
 * to zero and output[0] is cleared when a writable output buffer is supplied.
 */
int reaper_native_compile_expression_c17(
    const char *source,
    const char *source_name,
    const char *target,
    char *output,
    size_t output_capacity,
    size_t *output_length,
    ReaperCompilerPipelineError *error
);

const char *reaper_compiler_pipeline_stage_name(
    ReaperCompilerPipelineStage stage
);

#ifdef __cplusplus
}
#endif

#endif
