#ifndef REAPER_HTTP_REQUEST_H
#define REAPER_HTTP_REQUEST_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_HTTP_REQUEST_LINE_MAX 4096u
#define REAPER_HTTP_METHOD_MAX 16u
#define REAPER_HTTP_TARGET_MAX 2048u

typedef enum {
    REAPER_HTTP_OK = 0,
    REAPER_HTTP_INVALID_ARGUMENT,
    REAPER_HTTP_LINE_TOO_LARGE,
    REAPER_HTTP_INVALID_METHOD,
    REAPER_HTTP_INVALID_TARGET,
    REAPER_HTTP_UNSUPPORTED_VERSION
} ReaperHttpStatus;

typedef struct {
    char method[REAPER_HTTP_METHOD_MAX + 1u];
    char target[REAPER_HTTP_TARGET_MAX + 1u];
    size_t method_bytes;
    size_t target_bytes;
} ReaperHttpRequestLine;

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

const char *reaper_http_status_name(ReaperHttpStatus status);

#ifdef __cplusplus
}
#endif
#endif
