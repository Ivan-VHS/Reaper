#include "reaper/http_request.h"

#include <stdio.h>
#include <string.h>

static ReaperHttpStatus fail(ReaperHttpError *error,
                             ReaperHttpStatus status,
                             size_t byte_offset,
                             const char *message) {
    if (error != NULL) {
        error->status = status;
        error->byte_offset = byte_offset;
        (void)snprintf(error->message, sizeof(error->message), "%s", message);
    }
    return status;
}

static int is_method_character(unsigned char value) {
    if ((value >= (unsigned char)'A' && value <= (unsigned char)'Z') ||
        (value >= (unsigned char)'a' && value <= (unsigned char)'z') ||
        (value >= (unsigned char)'0' && value <= (unsigned char)'9')) {
        return 1;
    }
    switch (value) {
    case (unsigned char)'!': case (unsigned char)'#': case (unsigned char)'$':
    case (unsigned char)'%': case (unsigned char)'&': case (unsigned char)'\\':
    case (unsigned char)'*': case (unsigned char)'+': case (unsigned char)'-':
    case (unsigned char)'.': case (unsigned char)'^': case (unsigned char)'_':
    case (unsigned char)'\x60': case (unsigned char)'|': case (unsigned char)'~':
        return 1;
    default:
        return 0;
    }
}

static int is_hex(unsigned char value) {
    return (value >= (unsigned char)'0' && value <= (unsigned char)'9') ||
           (value >= (unsigned char)'a' && value <= (unsigned char)'f') ||
           (value >= (unsigned char)'A' && value <= (unsigned char)'F');
}

static int is_unreserved(unsigned char value) {
    return (value >= (unsigned char)'A' && value <= (unsigned char)'Z') ||
           (value >= (unsigned char)'a' && value <= (unsigned char)'z') ||
           (value >= (unsigned char)'0' && value <= (unsigned char)'9') ||
           value == (unsigned char)'-' || value == (unsigned char)'.' ||
           value == (unsigned char)'_' || value == (unsigned char)'~';
}

static int is_sub_delimiter(unsigned char value) {
    return value == (unsigned char)'!' || value == (unsigned char)'$' ||
           value == (unsigned char)'&' || value == (unsigned char)'\\'' ||
           value == (unsigned char)'(' || value == (unsigned char)')' ||
           value == (unsigned char)'*' || value == (unsigned char)'+' ||
           value == (unsigned char)',' || value == (unsigned char)';' ||
           value == (unsigned char)'=';
}

static int valid_target(const unsigned char *target, size_t length) {
    size_t index;
    if (length == 1u && target[0] == (unsigned char)'*') return 1;
    if (length == 0u || target[0] != (unsigned char)'/') return 0;

    for (index = 0u; index < length; ++index) {
        const unsigned char value = target[index];
        if (value == (unsigned char)'%') {
            if (index + 2u >= length || !is_hex(target[index + 1u]) ||
                !is_hex(target[index + 2u])) return 0;
            index += 2u;
            continue;
        }
        if (is_unreserved(value) || is_sub_delimiter(value) ||
            value == (unsigned char)':' || value == (unsigned char)'@' ||
            value == (unsigned char)'/' || value == (unsigned char)'?') continue;
        return 0;
    }
    return 1;
}

ReaperHttpStatus reaper_http_parse_request_line(
    const unsigned char *line,
    size_t line_bytes,
    ReaperHttpRequestLine *out,
    ReaperHttpError *error) {
    size_t first_space = 0u;
    size_t second_space;
    size_t method_bytes;
    size_t target_bytes;
    size_t version_bytes;
    size_t index;

    if (out != NULL) memset(out, 0, sizeof(*out));
    if (error != NULL) {
        error->status = REAPER_HTTP_OK;
        error->byte_offset = 0u;
        error->message[0] = '\0';
    }
    if (line == NULL || out == NULL || line_bytes == 0u) {
        return fail(error, REAPER_HTTP_INVALID_ARGUMENT, 0u,
                    "request line and output are required");
    }
    if (line_bytes > REAPER_HTTP_REQUEST_LINE_MAX) {
        return fail(error, REAPER_HTTP_LINE_TOO_LARGE,
                    REAPER_HTTP_REQUEST_LINE_MAX,
                    "request line exceeds the configured limit");
    }

    for (index = 0u; index < line_bytes; ++index) {
        if (line[index] == (unsigned char)'\\r' ||
            line[index] == (unsigned char)'\\n' || line[index] == 0u) {
            return fail(error, REAPER_HTTP_INVALID_ARGUMENT, index,
                        "request line must not contain CR, LF or NUL");
        }
        if (first_space == 0u && line[index] == (unsigned char)' ') {
            first_space = index;
        }
    }
    if (first_space == 0u || first_space > REAPER_HTTP_METHOD_MAX) {
        return fail(error, REAPER_HTTP_INVALID_METHOD, first_space,
                    "method must contain 1..16 HTTP token characters");
    }
    for (index = 0u; index < first_space; ++index) {
        if (!is_method_character(line[index])) {
            return fail(error, REAPER_HTTP_INVALID_METHOD, index,
                        "method contains an unsupported character");
        }
    }

    second_space = first_space + 1u;
    while (second_space < line_bytes && line[second_space] != (unsigned char)' ')
        ++second_space;
    if (second_space == first_space + 1u || second_space >= line_bytes) {
        return fail(error, REAPER_HTTP_INVALID_TARGET, first_space + 1u,
                    "request target is missing");
    }
    method_bytes = first_space;
    target_bytes = second_space - first_space - 1u;
    version_bytes = line_bytes - second_space - 1u;
    if (target_bytes > REAPER_HTTP_TARGET_MAX) {
        return fail(error, REAPER_HTTP_INVALID_TARGET, first_space + 1u,
                    "request target exceeds the configured limit");
    }
    if (version_bytes != 8u ||
        memcmp(line + second_space + 1u, "HTTP/1.1", 8u) != 0) {
        return fail(error, REAPER_HTTP_UNSUPPORTED_VERSION, second_space + 1u,
                    "only HTTP/1.1 request lines are supported");
    }
    for (index = second_space + 1u; index < line_bytes; ++index) {
        if (line[index] == (unsigned char)' ') {
            return fail(error, REAPER_HTTP_UNSUPPORTED_VERSION, index,
                        "unexpected whitespace after HTTP version");
        }
    }
    if (!valid_target(line + first_space + 1u, target_bytes)) {
        return fail(error, REAPER_HTTP_INVALID_TARGET, first_space + 1u,
                    "target must be a valid origin-form URI");
    }
    if (target_bytes == 1u && line[first_space + 1u] == (unsigned char)'*' &&
        !(method_bytes == 7u && memcmp(line, "OPTIONS", 7u) == 0)) {
        return fail(error, REAPER_HTTP_INVALID_TARGET, first_space + 1u,
                    "asterisk-form is reserved for OPTIONS");
    }

    memcpy(out->method, line, method_bytes);
    out->method[method_bytes] = '\0';
    memcpy(out->target, line + first_space + 1u, target_bytes);
    out->target[target_bytes] = '\0';
    out->method_bytes = method_bytes;
    out->target_bytes = target_bytes;
    if (error != NULL) {
        error->status = REAPER_HTTP_OK;
        error->byte_offset = 0u;
        error->message[0] = '\0';
    }
    return REAPER_HTTP_OK;
}

const char *reaper_http_status_name(ReaperHttpStatus status) {
    switch (status) {
    case REAPER_HTTP_OK: return "ok";
    case REAPER_HTTP_INVALID_ARGUMENT: return "invalid_argument";
    case REAPER_HTTP_LINE_TOO_LARGE: return "line_too_large";
    case REAPER_HTTP_INVALID_METHOD: return "invalid_method";
    case REAPER_HTTP_INVALID_TARGET: return "invalid_target";
    case REAPER_HTTP_UNSUPPORTED_VERSION: return "unsupported_version";
    default: return "unknown_status";
    }
}
