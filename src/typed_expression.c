#include "reaper/typed_expression.h"

#include <errno.h>
#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define REAPER_TYPED_MAX_NODES 1000000u
#define REAPER_TYPED_MAX_TEXT_BYTES (1024u * 1024u)

static void set_error(ReaperTypecheckError *error,
                      ReaperTypecheckStatus status,
                      uint32_t node_index,
                      const ReaperAstNode *node,
                      const char *message) {
    if (error == NULL) return;
    memset(error, 0, sizeof(*error));
    error->status = status;
    error->node_index = node_index;
    if (node != NULL) {
        error->line = node->line;
        error->column = node->column;
        error->byte_start = node->byte_start;
        error->byte_end = node->byte_end;
    }
    if (message != NULL) {
        (void)snprintf(error->message, sizeof(error->message), "%s", message);
    }
}

static char *copy_text(const char *text) {
    size_t length;
    char *copy;
    if (text == NULL) return NULL;
    length = strlen(text);
    if (length > REAPER_TYPED_MAX_TEXT_BYTES) return NULL;
    copy = (char *)malloc(length + 1u);
    if (copy == NULL) return NULL;
    memcpy(copy, text, length + 1u);
    return copy;
}

static int node_span_valid(const ReaperAstNode *node, size_t source_bytes) {
    return node->byte_start <= node->byte_end &&
           node->byte_end <= source_bytes;
}

static int child_index_valid(uint32_t child, uint32_t parent_index) {
    return child != REAPER_AST_NO_NODE && child < parent_index;
}

static int parse_i64_literal(const char *text, int64_t *value) {
    char *end = NULL;
    intmax_t parsed;
    if (text == NULL || value == NULL || text[0] == '\0') return 0;
    errno = 0;
    parsed = strtoimax(text, &end, 10);
    if (errno == ERANGE || end == text || *end != '\0' ||
        parsed < INT64_MIN || parsed > INT64_MAX) return 0;
    *value = (int64_t)parsed;
    return 1;
}

static int parse_f64_literal(const char *text, double *value) {
    char *end = NULL;
    double parsed;
    if (text == NULL || value == NULL || text[0] == '\0') return 0;
    errno = 0;
    parsed = strtod(text, &end);
    if (errno == ERANGE || end == text || *end != '\0' || !isfinite(parsed)) return 0;
    *value = parsed;
    return 1;
}

static ReaperTypedExpressionKind unary_kind(const char *operator_text) {
    if (operator_text == NULL) return 0;
    if (strcmp(operator_text, "-") == 0) return REAPER_TYPED_I64_NEGATE;
    if (strcmp(operator_text, "!") == 0) return REAPER_TYPED_BOOL_NOT;
    return 0;
}

static ReaperTypedExpressionKind binary_kind(const char *operator_text) {
    if (operator_text == NULL) return 0;
    if (strcmp(operator_text, "+") == 0) return REAPER_TYPED_I64_ADD_CHECKED;
    if (strcmp(operator_text, "-") == 0) return REAPER_TYPED_I64_SUB_CHECKED;
    if (strcmp(operator_text, "*") == 0) return REAPER_TYPED_I64_MUL_CHECKED;
    if (strcmp(operator_text, "/") == 0 || strcmp(operator_text, "//") == 0)
        return REAPER_TYPED_I64_DIV_CHECKED;
    return 0;
}

static void copy_location(ReaperTypedExpressionNode *target,
                          const ReaperAstNode *source) {
    target->line = source->line;
    target->column = source->column;
    target->byte_start = source->byte_start;
    target->byte_end = source->byte_end;
}

static int build_node(const ReaperAst *ast,
                      ReaperTypedExpression *typed,
                      uint32_t index,
                      ReaperTypecheckError *error) {
    const ReaperAstNode *source = &ast->items[index];
    ReaperTypedExpressionNode *target = &typed->items[index];
    memset(target, 0, sizeof(*target));
    target->left = REAPER_TYPED_NO_NODE;
    target->right = REAPER_TYPED_NO_NODE;
    copy_location(target, source);

    if (!node_span_valid(source, ast->source_bytes)) {
        set_error(error, REAPER_TYPECHECK_INVALID_AST, index, source,
                  "AST source byte span is outside the original source");
        return 0;
    }

    switch (source->kind) {
        case REAPER_AST_INTEGER:
            target->kind = REAPER_TYPED_I64_CONSTANT;
            target->type = REAPER_SEM_TYPE_I64;
            if (!parse_i64_literal(source->text, &target->i64_value)) {
                set_error(error, REAPER_TYPECHECK_INVALID_LITERAL, index, source,
                          "integer literal is outside the signed 64-bit range or malformed");
                return 0;
            }
            return 1;

        case REAPER_AST_DECIMAL:
            target->kind = REAPER_TYPED_F64_CONSTANT;
            target->type = REAPER_SEM_TYPE_F64;
            if (!parse_f64_literal(source->text, &target->f64_value)) {
                set_error(error, REAPER_TYPECHECK_INVALID_LITERAL, index, source,
                          "decimal literal is malformed or not finite");
                return 0;
            }
            return 1;

        case REAPER_AST_STRING:
            target->kind = REAPER_TYPED_TEXT_CONSTANT;
            target->type = REAPER_SEM_TYPE_TEXT;
            target->text_value = copy_text(source->text);
            if (target->text_value == NULL) {
                set_error(error, REAPER_TYPECHECK_RESOURCE_LIMIT, index, source,
                          "text literal exceeds the typed-expression limit or memory is exhausted");
                return 0;
            }
            return 1;

        case REAPER_AST_BOOLEAN:
            target->kind = REAPER_TYPED_BOOL_CONSTANT;
            target->type = REAPER_SEM_TYPE_BOOL;
            if (source->text == NULL) {
                set_error(error, REAPER_TYPECHECK_INVALID_LITERAL, index, source,
                          "boolean literal is missing its spelling");
                return 0;
            }
            if (strcmp(source->text, "true") == 0) target->bool_value = 1u;
            else if (strcmp(source->text, "false") == 0) target->bool_value = 0u;
            else {
                set_error(error, REAPER_TYPECHECK_INVALID_LITERAL, index, source,
                          "boolean literal must be true or false");
                return 0;
            }
            return 1;

        case REAPER_AST_NULL:
            if (source->text == NULL || strcmp(source->text, "null") != 0) {
                set_error(error, REAPER_TYPECHECK_INVALID_LITERAL, index, source,
                          "null literal must use its canonical spelling");
                return 0;
            }
            target->kind = REAPER_TYPED_NULL_CONSTANT;
            target->type = REAPER_SEM_TYPE_NULL;
            return 1;

        case REAPER_AST_IDENTIFIER:
            set_error(error, REAPER_TYPECHECK_UNRESOLVED_IDENTIFIER, index, source,
                      "expression type checking requires a symbol environment for identifiers");
            return 0;

        case REAPER_AST_UNARY: {
            ReaperTypedExpressionKind kind = unary_kind(source->text);
            const ReaperTypedExpressionNode *operand;
            if (!child_index_valid(source->left, index)) {
                set_error(error, REAPER_TYPECHECK_INVALID_AST, index, source,
                          "unary AST node has an invalid operand index");
                return 0;
            }
            operand = &typed->items[source->left];
            if (kind == REAPER_TYPED_I64_NEGATE && operand->type == REAPER_SEM_TYPE_I64) {
                target->kind = kind;
                target->type = REAPER_SEM_TYPE_I64;
                target->left = source->left;
                target->effects = REAPER_TYPED_EFFECT_PANIC;
                return 1;
            }
            if (kind == REAPER_TYPED_BOOL_NOT && operand->type == REAPER_SEM_TYPE_BOOL) {
                target->kind = kind;
                target->type = REAPER_SEM_TYPE_BOOL;
                target->left = source->left;
                return 1;
            }
            if (kind == 0) {
                set_error(error, REAPER_TYPECHECK_UNSUPPORTED_OPERATION, index, source,
                          "unary operator has no typed rule in the current expression profile");
            } else {
                set_error(error, REAPER_TYPECHECK_TYPE_MISMATCH, index, source,
                          "unary operator operand has an incompatible type");
            }
            return 0;
        }

        case REAPER_AST_BINARY: {
            ReaperTypedExpressionKind kind = binary_kind(source->text);
            const ReaperTypedExpressionNode *left;
            const ReaperTypedExpressionNode *right;
            if (!child_index_valid(source->left, index) ||
                !child_index_valid(source->right, index)) {
                set_error(error, REAPER_TYPECHECK_INVALID_AST, index, source,
                          "binary AST node has invalid operand indices");
                return 0;
            }
            left = &typed->items[source->left];
            right = &typed->items[source->right];
            if (kind == 0) {
                set_error(error, REAPER_TYPECHECK_UNSUPPORTED_OPERATION, index, source,
                          "binary operator has no typed rule in the current expression profile");
                return 0;
            }
            if (left->type != REAPER_SEM_TYPE_I64 || right->type != REAPER_SEM_TYPE_I64) {
                set_error(error, REAPER_TYPECHECK_TYPE_MISMATCH, index, source,
                          "checked integer arithmetic requires two signed i64 operands");
                return 0;
            }
            target->kind = kind;
            target->type = REAPER_SEM_TYPE_I64;
            target->left = source->left;
            target->right = source->right;
            target->effects = REAPER_TYPED_EFFECT_PANIC;
            return 1;
        }

        default:
            set_error(error, REAPER_TYPECHECK_UNSUPPORTED_OPERATION, index, source,
                      "AST node kind is not supported by this typed expression profile");
            return 0;
    }
}

int reaper_typecheck_expression(const ReaperAst *ast,
                                ReaperTypedExpression *out,
                                ReaperTypecheckError *error) {
    size_t index;
    if (out == NULL || ast == NULL || ast->items == NULL ||
        ast->length == 0u || ast->length > REAPER_TYPED_MAX_NODES ||
        ast->root >= ast->length || ast->source_bytes == 0u) {
        set_error(error, REAPER_TYPECHECK_INVALID_ARGUMENT, 0u, NULL,
                  "typed expression input is empty or exceeds the node limit");
        return 0;
    }
    memset(out, 0, sizeof(*out));
    out->root = REAPER_TYPED_NO_NODE;
    if (error != NULL) memset(error, 0, sizeof(*error));
    out->items = (ReaperTypedExpressionNode *)calloc(ast->length, sizeof(*out->items));
    if (out->items == NULL) {
        set_error(error, REAPER_TYPECHECK_RESOURCE_LIMIT, 0u, NULL,
                  "unable to allocate typed expression nodes");
        return 0;
    }
    out->length = ast->length;
    out->source_bytes = ast->source_bytes;
    for (index = 0u; index < ast->length; ++index) {
        if (!build_node(ast, out, (uint32_t)index, error)) {
            reaper_typed_expression_free(out);
            return 0;
        }
    }
    out->root = ast->root;
    return 1;
}

void reaper_typed_expression_free(ReaperTypedExpression *expression) {
    size_t index;
    if (expression == NULL) return;
    for (index = 0u; index < expression->length; ++index)
        free(expression->items[index].text_value);
    free(expression->items);
    memset(expression, 0, sizeof(*expression));
    expression->root = REAPER_TYPED_NO_NODE;
}

const char *reaper_semantic_type_name(ReaperSemanticType type) {
    switch (type) {
        case REAPER_SEM_TYPE_I64: return "i64";
        case REAPER_SEM_TYPE_F64: return "f64";
        case REAPER_SEM_TYPE_TEXT: return "text";
        case REAPER_SEM_TYPE_BOOL: return "bool";
        case REAPER_SEM_TYPE_NULL: return "null";
        default: return "invalid";
    }
}

const char *reaper_typed_expression_kind_name(ReaperTypedExpressionKind kind) {
    switch (kind) {
        case REAPER_TYPED_I64_CONSTANT: return "const.i64";
        case REAPER_TYPED_F64_CONSTANT: return "const.f64";
        case REAPER_TYPED_TEXT_CONSTANT: return "const.text";
        case REAPER_TYPED_BOOL_CONSTANT: return "const.bool";
        case REAPER_TYPED_NULL_CONSTANT: return "const.null";
        case REAPER_TYPED_I64_NEGATE: return "neg.i64.checked";
        case REAPER_TYPED_BOOL_NOT: return "not.bool";
        case REAPER_TYPED_I64_ADD_CHECKED: return "add.i64.checked";
        case REAPER_TYPED_I64_SUB_CHECKED: return "sub.i64.checked";
        case REAPER_TYPED_I64_MUL_CHECKED: return "mul.i64.checked";
        case REAPER_TYPED_I64_DIV_CHECKED: return "div.i64.checked";
        default: return "invalid";
    }
}
