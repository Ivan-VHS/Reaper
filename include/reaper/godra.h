#ifndef GODRA_H
#define GODRA_H

#include <stddef.h>

#define GODRA_VERSION "0.1.0"
#define GODRA_MAX_SOURCE_BYTES (2u * 1024u * 1024u)
#define GODRA_MAX_TOKENS 65536u
#define GODRA_MAX_NESTING 128u
#define GODRA_MAX_PARSER_FRAMES (GODRA_MAX_NESTING * 3u + 8u)
#define GODRA_MAX_REPEAT 1000000u

typedef struct {
    char code[16];
    char message[192];
    size_t line;
    size_t column;
} GodRaError;

/*
 * GodRa source and portable exchange API.
 * GDX/1 is encoded field-by-field; no native C structure is serialized.
 */
int godra_check(const char *source, GodRaError *error);

#define GODRA_EXCHANGE_HEADER_BYTES 16u
#define GODRA_EXCHANGE_MAJOR 1u
#define GODRA_EXCHANGE_MINOR 0u

size_t godra_exchange_size(size_t source_bytes);

/* Encode a syntax-valid .gdr source into a portable GDX/1 byte envelope. */
int godra_exchange_encode(
    const char *source,
    unsigned char *output,
    size_t output_capacity,
    size_t *written,
    GodRaError *error
);

/* Validate GDX/1 signature, version, payload length, CRC32 and GodRa syntax. */
int godra_exchange_validate(
    const unsigned char *exchange,
    size_t exchange_length,
    GodRaError *error
);

/* Validate and copy the embedded source into a NUL-terminated caller buffer. */
int godra_exchange_decode(
    const unsigned char *exchange,
    size_t exchange_length,
    char *source_output,
    size_t source_capacity,
    size_t *source_bytes_written,
    GodRaError *error
);

#endif
