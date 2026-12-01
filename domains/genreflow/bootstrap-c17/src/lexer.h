#ifndef GF_LEXER_H
#define GF_LEXER_H

#include "genref.h"

typedef enum {
    TK_EOF = 0, TK_INVALID, TK_IDENT, TK_NUMBER, TK_STRING,
    TK_LBRACE, TK_RBRACE, TK_LBRACKET, TK_RBRACKET,
    TK_COLON, TK_SEMICOLON, TK_COMMA, TK_DOTDOT, TK_SLASH
} GfTokenKind;

typedef struct {
    GfTokenKind kind;
    char text[128];
    double number;
    GfLocation;
} GfToken;

typedef struct {
    const char *source;
    size_t length;
    size_t offset;
    unsigned line;
    unsigned column;
    const char *path;
} GfLexer;

void gf_lexer_init(GfLexer *lexer, const char *source, size_t length, const char *path);
GfToken gf_lexer_next(GfLexer *lexer);

#endif
