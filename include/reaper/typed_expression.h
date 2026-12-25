#ifndef REAPER_TYPED_EXPRESSION_H
#define REAPER_TYPED_EXPRESSION_H

#include "reaper/ast.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_TYPED_NO_NODE UINT32_MAX

typedef enum {
    REAPER_SEM_TYPE_I64 = 1,
    REAPER_SEM_TYPE_F64,
    REAPER_SEM_TYPE_TEXT,
    REAPER_SEM_TYPE_BOOL,
    REAPER_SEM_TYPE_NULL
} ReaperSemanticType;

typedef enum {
    REAPER_TYPED_I64_CONSTANT = 1,
    REAPER_TYPED_F64_CONSTANT,
    REAPER_TYPED_TEXT_CONSTANT,
    REAPER_TYPED_BOOL_CONSTANT,
    REAPER_TYPED_NULL_CONSTANT,
    REAPER_TYPED_I64_NEGATE,
    REAPER_TYPED_BOOL_NOT,
    REAPER_TYPED_I64_ADD_CHECKED,
    REAPER_TYPED_I64_SUB_CHECKED,
    REAPER_TYPED_I64_MUL_CHECKED,
    REAPER_TYPED_I64_DIV_CHECKED
} ReaperTypedExpressionKind;

enum {
    REAPER_TYPED_EFFECT_NONE = 0u,
    REAPER_TYPED_EFFECT_PANIC = 1u << 0
};

typedef struct {
    ReaperTypedExpressionKind kind;
    ReaperSemanticType type;
    uint32_t left;
    uint32_t right;
    int64_t i64_value;
    double f64_value;
    char *text_value;
    uint32_t bool_value;
    uint32_t effects;
    size_t line;
    size_t column;
    size_t byte_start;
    size_t byte_end;
} ReaperTypedExpressionNode;

typedef struct {
    ReaperTypedExpressionNode *items;
    size_t length;
    size_t source_bytes;
    uint32_t root;
} ReaperTypedExpression;

typedef enum {
    REAPER_TYPECHECK_OK = 0,
    REAPER_TYPECHECK_INVALID_ARGUMENT,
    REAPER_TYPECHECK_INVALID_AST,
    REAPER_TYPECHECK_INVALID_LITERAL,
    REAPER_TYPECHECK_UNRESOLVED_IDENTIFIER,
    REAPER_TYPECHECK_TYPE_MISMATCH,
    REAPER_TYPECHECK_UNSUPPORTED_OPERATION,
    REAPER_TYPECHECK_RESOURCE_LIMIT
} ReaperTypecheckStatus;

typedef struct {
    ReaperTypecheckStatus status;
    uint32_t node_index;
    size_t line;
    size_t column;
    size_t byte_start;
    size_t byte_end;
    char message[256];
} ReaperTypecheckError;

int reaper_typecheck_expression(const ReaperAst *ast,
                                ReaperTypedExpression *out,
                                ReaperTypecheckError *error);
void reaper_typed_expression_free(ReaperTypedExpression *expression);
const char *reaper_semantic_type_name(ReaperSemanticType type);
const char *reaper_typed_expression_kind_name(ReaperTypedExpressionKind kind);

#ifdef __cplusplus
}
#endif

#endif
