#ifndef NIJRA_H
#define NIJRA_H

#include <stddef.h>

#define NIJRA_VERSION "0.1.0"
#define NIJRA_MAX_SOURCE_BYTES (2u * 1024u * 1024u)
#define NIJRA_MAX_TOKENS 65536u
#define NIJRA_MAX_NESTING 128u
#define NIJRA_MAX_PARSER_FRAMES (NIJRA_MAX_NESTING * 3u + 8u)
#define NIJRA_MAX_REPEAT 1000000u

typedef struct {
    char code[16];
    char message[192];
    size_t line;
    size_t column;
} NijraError;

/* Validate Nijra syntax only. This does not prove propositions or execute code. */
int nijra_check(const char *source, NijraError *error);

#endif
