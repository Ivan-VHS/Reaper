#ifndef REAPER_FACADE_H
#define REAPER_FACADE_H

#include "reaper/ast.h"
#include "reaper/compiler_ir.h"
#include "reaper/compiler_pipeline.h"
#include "reaper/lexer.h"

#ifdef __cplusplus
extern "C" {
#endif

/* One public command contract for the native Reaper compiler services. */
typedef enum {
    REAPER_FACADE_LEX = 1,
    REAPER_FACADE_PARSE,
    REAPER_FACADE_VERIFY_IR,
    REAPER_FACADE_COMPILE_EXPRESSION
} ReaperFacadeOperation;

typedef struct {
    ReaperFacadeOperation operation;

    const char *source;
    const char *source_name;
    const char *target;
    ReaperLexProfile lex_profile;

    const ReaperTokenArray *tokens;
    ReaperTokenArray *token_output;
    ReaperAst *ast_output;
    const ReaperCompilerIrModule *ir_module;
    ReaperCompilerIrStage ir_stage;

    char *text_output;
    size_t text_output_capacity;
    size_t *text_output_length;

    ReaperLexError *lex_error;
    ReaperParseError *parse_error;
    ReaperCompilerIrError *ir_error;
    ReaperCompilerPipelineError *pipeline_error;
} ReaperFacadeRequest;

/* Exactly one entry point; operation-specific fields are validated per action. */
int reaper_facade_execute(const ReaperFacadeRequest *request);

#ifdef __cplusplus
}
#endif
#endif
