#ifndef REAPER_FACADE_H
#define REAPER_FACADE_H

#include "reaper/ast.h"
#include "reaper/compiler_ir.h"
#include "reaper/compiler_pipeline.h"
#include "reaper/lexer.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Four stable entry points shared by CLI, Studio and future tooling adapters. */
int reaper_facade_lex(const char *source, ReaperLexProfile profile,
                      ReaperTokenArray *out, ReaperLexError *error);
int reaper_facade_parse(const ReaperTokenArray *tokens, ReaperAst *out,
                        ReaperParseError *error);
int reaper_facade_verify_ir(const ReaperCompilerIrModule *module,
                            ReaperCompilerIrStage expected_stage,
                            ReaperCompilerIrError *error);
int reaper_facade_compile_expression(
    const char *source, const char *source_name, const char *target,
    char *output, size_t output_capacity, size_t *output_length,
    ReaperCompilerPipelineError *error);

#ifdef __cplusplus
}
#endif
#endif
