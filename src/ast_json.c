#include "reaper/ast.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int write_string(FILE *output, const char *value) {
    static const char hex[] = "0123456789abcdef";
    if (fputc('"', output) == EOF) return 0;

    for (const unsigned char *cursor = (const unsigned char *)value;
         *cursor != 0U; ++cursor) {
        unsigned char byte = *cursor;
        if (byte == '"' || byte == '\\') {
            if (fputc('\\', output) == EOF ||
                fputc(byte, output) == EOF) return 0;
        } else if (byte < 0x20U) {
            if (fputs("\\u00", output) == EOF ||
                fputc(hex[byte >> 4], output) == EOF ||
                fputc(hex[byte & 0x0fU], output) == EOF) return 0;
        } else if (fputc(byte, output) == EOF) {
            return 0;
        }
    }
    return fputc('"', output) != EOF;
}

static int valid_node(const ReaperAst *ast, size_t i) {
    const ReaperAstNode *n = &ast->items[i];
    if (!n->text || n->end_offset < n->start_offset ||
        strcmp(reaper_ast_kind_name(n->kind), "invalid") == 0) return 0;
    switch (n->kind) {
        case REAPER_AST_INTEGER: case REAPER_AST_DECIMAL:
        case REAPER_AST_STRING: case REAPER_AST_BOOLEAN:
        case REAPER_AST_NULL: case REAPER_AST_IDENTIFIER:
            return n->left == REAPER_AST_NO_NODE && n->right == REAPER_AST_NO_NODE;
        case REAPER_AST_UNARY:
            return n->left < i && n->right == REAPER_AST_NO_NODE;
        case REAPER_AST_BINARY:
            return n->left < i && n->right < i;
        default: return 0;
    }
}

int reaper_ast_write_json(const ReaperAst *ast, FILE *output) {
    if (!ast || !output || !ast->items || ast->length == 0 ||
        ast->root >= ast->length || ast->length > UINT32_MAX) return 0;
    for (size_t i = 0; i < ast->length; ++i)
        if (!valid_node(ast, i)) return 0;
    if (fprintf(output, "{\"root\":%u,\"nodes\":[", ast->root) < 0) return 0;
    for (size_t i = 0; i < ast->length; ++i) {
        const ReaperAstNode *n = &ast->items[i];
        if (i && fputc(',', output) == EOF) return 0;
        if (fprintf(output, "{\"id\":%zu,\"kind\":", i) < 0 ||
            !write_string(output, reaper_ast_kind_name(n->kind)) ||
            fputs(",\"text\":", output) == EOF || !write_string(output, n->text)) return 0;
        if (n->left == REAPER_AST_NO_NODE) {
            if (fputs(",\"left\":null", output) == EOF) return 0;
        } else if (fprintf(output, ",\"left\":%u", n->left) < 0) return 0;
        if (n->right == REAPER_AST_NO_NODE) {
            if (fputs(",\"right\":null", output) == EOF) return 0;
        } else if (fprintf(output, ",\"right\":%u", n->right) < 0) return 0;
        if (fprintf(output, ",\"line\":%zu,\"column\":%zu,\"source_id\":%u,\"byte_start\":%llu,\"byte_end\":%llu}",
                    n->line, n->column, n->source_id,
                    (unsigned long long)n->byte_start,
                    (unsigned long long)n->byte_end) < 0) return 0;
    }

    for (size_t i = 0U; i < ast->length; ++i) {
        if (!valid_node(ast, i)) return 0;
    }

    if (fprintf(output, "{\"root\":%u,\"nodes\":[", ast->root) < 0)
        return 0;

    for (size_t i = 0U; i < ast->length; ++i) {
        const ReaperAstNode *node = &ast->items[i];
        if (i != 0U && fputc(',', output) == EOF) return 0;
        if (fprintf(output, "{\"id\":%zu,\"kind\":", i) < 0 ||
            !write_string(output, reaper_ast_kind_name(node->kind)) ||
            fputs(",\"text\":", output) == EOF ||
            !write_string(output, node->text)) {
            return 0;
        }
        if (node->left == REAPER_AST_NO_NODE) {
            if (fputs(",\"left\":null", output) == EOF) return 0;
        } else if (fprintf(output, ",\"left\":%u", node->left) < 0) {
            return 0;
        }
        if (node->right == REAPER_AST_NO_NODE) {
            if (fputs(",\"right\":null", output) == EOF) return 0;
        } else if (fprintf(output, ",\"right\":%u", node->right) < 0) {
            return 0;
        }
        if (fprintf(
                output,
                ",\"line\":%zu,\"column\":%zu}",
                node->line,
                node->column
            ) < 0) {
            return 0;
        }
    }

    return fputs("]}\n", output) != EOF && !ferror(output);
}
