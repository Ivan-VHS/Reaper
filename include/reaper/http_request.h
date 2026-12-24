#ifndef REAPER_HTTP_REQUEST_H
#define REAPER_HTTP_REQUEST_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_HTTP_REQUEST_LINE_MAX 4096u
#define REAPER_HTTP_METHOD_MAX 16u
#define REAPER_HTTP_TARGET_MAX 2048u
#define REAPER_HTTP_HEADER_BLOCK_MAX 16384u
#define REAPER_HTTP_HEADER_COUNT_MAX 32u
#define REAPER_HTTP_HEADER_NAME_MAX 64u
#define REAPER_HTTP_HEADER_VALUE_MAX 1024u

typedef enum {
    REAPER_HTTP_OK = 0,
    REAPER_HTTP_INVALID_ARGUMENT,
    REAPER_HTTP_LINE_TOO_LARGE,
    REAPER_HTTP_INVALID_METHOD,
    REAPER_HTTP_INVALID_TARGET,
    REAPER_HTTP_UNSUPPORTED_VERSION,
    REAPER_HTTP_MALFORMED_HEADERS,
    REAPER_HTTP_TOO_MANY_HEADERS,
    REAPER_HTTP_DUPLICATE_HEADER,
    REAPER_HTTP_MISSING_HOST,
    REAPER_HTTP_INVALID_CONTENT_LENGTH,
    REAPER_HTTP_BODY_TOO_LARGE,
    REAPER_HTTP_TRANSFER_ENCODING_UNSUPPORTED,
    REAPER_HTTP_HEADER_BLOCK_TOO_LARGE
} ReaperHttpStatus;

typedef struct {
    char method[REAPER_HTTP_METHOD_MAX + 1u];
    char target[REAPER_HTTP_TARGET_MAX + 1u];
    size_t method_bytes;
    size_t target_bytes;
} ReaperHttpRequestLine;

typedef struct {
    char name[REAPER_HTTP_HEADER_NAME_MAX + 1u];
    char value[REAPER_HTTP_HEADER_VALUE_MAX + 1u];
} ReaperHttpHeader;

typedef struct {
    ReaperHttpRequestLine request_line;
    ReaperHttpHeader headers[REAPER_HTTP_HEADER_COUNT_MAX];
    size_t header_count;
    size_t content_length;
    int has_content_length;
    int has_host;
} ReaperHttpRequestHead;

typedef struct {
    ReaperHttpStatus status;
    size_t byte_offset;
    char message[128];
} ReaperHttpError;

/*
 * Parse one HTTP/1.1 request line without its terminating CRLF.
 * Only origin-form targets are accepted; OPTIONS may use "*".
 * The function is allocation-free and publishes parsed fields only after validation.
 */
ReaperHttpStatus reaper_http_parse_request_line(
    const unsigned char *line,
    size_t line_bytes,
    ReaperHttpRequestLine *out,
    ReaperHttpError *error
);

/*
 * Parse a complete HTTP/1.1 request head, including the final CRLFCRLF.
 * The input must end exactly at the header boundary; request bodies are not
 * included. Host is required, duplicate Host/Content-Length are rejected and
 * Transfer-Encoding is rejected until a chunk decoder is available.
 * All storage is caller-owned and bounded. max_body_bytes is the admission
 * limit for the Content-Length value; pass (size_t)-1 for no additional limit.
 */
ReaperHttpStatus reaper_http_parse_request_head(
    const unsigned char *block,
    size_t block_bytes,
    size_t max_body_bytes,
    ReaperHttpRequestHead *out,
    ReaperHttpError *error
);

const char *reaper_http_status_name(ReaperHttpStatus status);

#ifdef __cplusplus
}
#endif
#endif
