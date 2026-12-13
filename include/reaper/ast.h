#ifndef REAPER_AST_H
#define REAPER_AST_H

/* Maximum recursive expression nesting accepted by the reference parser. */
#define REAPER_PARSE_MAX_DEPTH 256u
#include "reaper/lexer.h"
#include "reaper/memory.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_AST_NO_NODE UINT32_MAX
typedef enum { REAPER_AST_INTEGER=1, REAPER_AST_DECIMAL, REAPER_AST_STRING, REAPER_AST_BOOLEAN, REAPER_AST_NULL, REAPER_AST_IDENTIFIER, REAPER_AST_UNARY, REAPER_AST_BINARY } ReaperAstKind;
typedef struct {
    ReaperAstKind kind;
    uint32_t left;
    uint32_t right;
    char *text;
    size_t line;
    size_t column;
    size_t byte_start;
    size_t byte_end;
} ReaperAstNode;
typedef struct {
    ReaperAstNode *items;
    size_t length;
    size_t capacity;
    uint32_t root;
    size_t source_bytes;
} ReaperAst;
typedef struct { char message[256]; size_t line; size_t column; } ReaperParseError;
int reaper_parse_expression(const ReaperTokenArray *tokens, ReaperAst *out, ReaperParseError *error);
/*
 * Arena-backed result: nodes/text belong to the caller's arena. Do not pass
 * the returned AST to reaper_ast_free(); reset/destroy the arena instead.
 * A failed parse rewinds the arena to its entry mark.
 */
int reaper_parse_expression_in_arena(
    const ReaperTokenArray *tokens,
    ReaperArena *arena,
    ReaperAst *out,
    ReaperParseError *error
);
int reaper_parse_expression_with_source(
    const ReaperTokenArray *tokens,
    uint32_t source_id,
    ReaperAst *out,
    ReaperParseError *error
);
void reaper_ast_free(ReaperAst *ast);
const char *reaper_ast_kind_name(ReaperAstKind kind);

/* Write deterministic JSON; reject malformed ASTs before output. */
int reaper_ast_write_json(const ReaperAst *ast, FILE *output);

#ifdef __cplusplus
}
#endif

#endif
