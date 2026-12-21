#include "reaper/http_request.h"

#include <stdint.h>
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
    case (unsigned char)'%': case (unsigned char)'&': case (unsigned char)0x27:
    case (unsigned char)'*': case (unsigned char)'+':
    case (unsigned char)'-': case (unsigned char)'.': case (unsigned char)'^':
    case (unsigned char)'_': case (unsigned char)0x60: case (unsigned char)'|':
    case (unsigned char)'~':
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
           value == (unsigned char)'&' || value == (unsigned char)0x27 ||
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

static unsigned char ascii_lower(unsigned char value) {
    if (value >= (unsigned char)'A' && value <= (unsigned char)'Z') {
        return (unsigned char)(value + ((unsigned char)'a' - (unsigned char)'A'));
    }
    return value;
}

static int ascii_equal_case(const char *left, const char *right) {
    size_t index = 0u;
    while (left[index] != '\0' && right[index] != '\0') {
        if (ascii_lower((unsigned char)left[index]) !=
            ascii_lower((unsigned char)right[index])) return 0;
        ++index;
    }
    return left[index] == '\0' && right[index] == '\0';
}

static int parse_decimal_size(const char *text, size_t *value_out) {
    size_t value = 0u;
    size_t index = 0u;
    if (text == NULL || value_out == NULL || text[0] == '\0') return 0;
    while (text[index] != '\0') {
        size_t digit;
        if (text[index] < '0' || text[index] > '9') return 0;
        digit = (size_t)(text[index] - '0');
        if (value > (((size_t)-1) - digit) / 10u) return 0;
        value = value * 10u + digit;
        ++index;
    }
    *value_out = value;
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
        error->message[0] = 0;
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
        if (line[index] == 13u || line[index] == 10u || line[index] == 0u) {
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
    out->method[method_bytes] = 0;
    memcpy(out->target, line + first_space + 1u, target_bytes);
    out->target[target_bytes] = 0;
    out->method_bytes = method_bytes;
    out->target_bytes = target_bytes;
    if (error != NULL) {
        error->status = REAPER_HTTP_OK;
        error->byte_offset = 0u;
        error->message[0] = 0;
    }
    return REAPER_HTTP_OK;
}

ReaperHttpStatus reaper_http_parse_request_head(
    const unsigned char *block,
    size_t block_bytes,
    size_t max_body_bytes,
    ReaperHttpRequestHead *out,
    ReaperHttpError *error) {
    size_t line_end = 0u;
    size_t cursor;
    size_t index;

    if (out != NULL) memset(out, 0, sizeof(*out));
    if (error != NULL) {
        error->status = REAPER_HTTP_OK;
        error->byte_offset = 0u;
        error->message[0] = 0;
    }
    if (block == NULL || out == NULL || block_bytes < 4u) {
        return fail(error, REAPER_HTTP_INVALID_ARGUMENT, 0u,
                    "request head and output are required");
    }
    if (block_bytes > REAPER_HTTP_HEADER_BLOCK_MAX) {
        return fail(error, REAPER_HTTP_HEADER_BLOCK_TOO_LARGE,
                    REAPER_HTTP_HEADER_BLOCK_MAX,
                    "request head exceeds the configured byte limit");
    }
    if (block[block_bytes - 4u] != (unsigned char)'\r' ||
        block[block_bytes - 3u] != (unsigned char)'\n' ||
        block[block_bytes - 2u] != (unsigned char)'\r' ||
        block[block_bytes - 1u] != (unsigned char)'\n') {
        return fail(error, REAPER_HTTP_MALFORMED_HEADERS, block_bytes,
                    "request head must end with CRLFCRLF");
    }

    for (index = 0u; index + 1u < block_bytes; ++index) {
        if (block[index] == (unsigned char)'\n' &&
            (index == 0u || block[index - 1u] != (unsigned char)'\r')) {
            return fail(error, REAPER_HTTP_MALFORMED_HEADERS, index,
                        "bare LF is not valid HTTP framing");
        }
        if (block[index] == (unsigned char)'\r' &&
            block[index + 1u] != (unsigned char)'\n') {
            return fail(error, REAPER_HTTP_MALFORMED_HEADERS, index,
                        "CR must be followed by LF");
        }
    }

    for (line_end = 0u; line_end + 1u < block_bytes; ++line_end) {
        if (block[line_end] == (unsigned char)'\r' &&
            block[line_end + 1u] == (unsigned char)'\n') break;
    }
    if (line_end == 0u || line_end + 1u >= block_bytes) {
        return fail(error, REAPER_HTTP_MALFORMED_HEADERS, 0u,
                    "request line terminator is missing");
    }
    {
        ReaperHttpStatus status = reaper_http_parse_request_line(
            block, line_end, &out->request_line, error);
        if (status != REAPER_HTTP_OK) {
            memset(out, 0, sizeof(*out));
            return status;
        }
    }

    cursor = line_end + 2u;
    while (cursor < block_bytes - 2u) {
        size_t header_end = cursor;
        size_t colon = 0u;
        size_t name_bytes;
        size_t value_start;
        size_t value_end;
        size_t value_bytes;
        ReaperHttpHeader *header;

        while (header_end + 1u < block_bytes &&
               !(block[header_end] == (unsigned char)'\r' &&
                 block[header_end + 1u] == (unsigned char)'\n')) {
            ++header_end;
        }
        if (header_end + 1u >= block_bytes || header_end >= block_bytes - 2u ||
            header_end == cursor) {
            memset(out, 0, sizeof(*out));
            return fail(error, REAPER_HTTP_MALFORMED_HEADERS, cursor,
                        "header line is empty or lacks CRLF");
        }
        if (block[cursor] == (unsigned char)' ' ||
            block[cursor] == (unsigned char)'\t') {
            memset(out, 0, sizeof(*out));
            return fail(error, REAPER_HTTP_MALFORMED_HEADERS, cursor,
                        "obsolete folded header lines are not accepted");
        }
        for (index = cursor; index < header_end; ++index) {
            if (block[index] == (unsigned char)':') {
                colon = index;
                break;
            }
        }
        if (colon == 0u || colon == cursor ||
            colon - cursor > REAPER_HTTP_HEADER_NAME_MAX) {
            memset(out, 0, sizeof(*out));
            return fail(error, REAPER_HTTP_MALFORMED_HEADERS, cursor,
                        "header name is missing or exceeds its limit");
        }
        name_bytes = colon - cursor;
        for (index = cursor; index < colon; ++index) {
            if (!is_method_character(block[index])) {
                memset(out, 0, sizeof(*out));
                return fail(error, REAPER_HTTP_MALFORMED_HEADERS, index,
                            "header name contains a non-token character");
            }
        }
        value_start = colon + 1u;
        while (value_start < header_end &&
               (block[value_start] == (unsigned char)' ' ||
                block[value_start] == (unsigned char)'\t')) ++value_start;
        value_end = header_end;
        while (value_end > value_start &&
               (block[value_end - 1u] == (unsigned char)' ' ||
                block[value_end - 1u] == (unsigned char)'\t')) --value_end;
        value_bytes = value_end - value_start;
        if (value_bytes > REAPER_HTTP_HEADER_VALUE_MAX) {
            memset(out, 0, sizeof(*out));
            return fail(error, REAPER_HTTP_MALFORMED_HEADERS, value_start,
                        "header value exceeds its configured limit");
        }
        for (index = value_start; index < value_end; ++index) {
            unsigned char value = block[index];
            if ((value < 32u && value != (unsigned char)'\t') ||
                value == 127u) {
                memset(out, 0, sizeof(*out));
                return fail(error, REAPER_HTTP_MALFORMED_HEADERS, index,
                            "header value contains a control character");
            }
        }
        if (out->header_count >= REAPER_HTTP_HEADER_COUNT_MAX) {
            memset(out, 0, sizeof(*out));
            return fail(error, REAPER_HTTP_TOO_MANY_HEADERS, cursor,
                        "header count exceeds its configured limit");
        }

        header = &out->headers[out->header_count];
        memcpy(header->name, block + cursor, name_bytes);
        header->name[name_bytes] = '\0';
        if (value_bytes > 0u) {
            memcpy(header->value, block + value_start, value_bytes);
        }
        header->value[value_bytes] = '\0';

        if (ascii_equal_case(header->name, "host")) {
            if (out->has_host || value_bytes == 0u) {
                memset(out, 0, sizeof(*out));
                return fail(error, REAPER_HTTP_DUPLICATE_HEADER, cursor,
                            "Host must appear exactly once and be non-empty");
            }
            out->has_host = 1;
        } else if (ascii_equal_case(header->name, "content-length")) {
            if (out->has_content_length) {
                memset(out, 0, sizeof(*out));
                return fail(error, REAPER_HTTP_DUPLICATE_HEADER, cursor,
                            "duplicate Content-Length is rejected");
            }
            if (!parse_decimal_size(header->value, &out->content_length)) {
                memset(out, 0, sizeof(*out));
                return fail(error, REAPER_HTTP_INVALID_CONTENT_LENGTH, value_start,
                            "Content-Length must be an unsigned decimal integer");
            }
            if (out->content_length > max_body_bytes) {
                memset(out, 0, sizeof(*out));
                return fail(error, REAPER_HTTP_BODY_TOO_LARGE, value_start,
                            "Content-Length exceeds the route body limit");
            }
            out->has_content_length = 1;
        } else if (ascii_equal_case(header->name, "transfer-encoding")) {
            memset(out, 0, sizeof(*out));
            return fail(error, REAPER_HTTP_TRANSFER_ENCODING_UNSUPPORTED, cursor,
                        "Transfer-Encoding is disabled until a bounded decoder is available");
        } else if (ascii_equal_case(header->name, "authorization") ||
                   ascii_equal_case(header->name, "cookie") ||
                   ascii_equal_case(header->name, "content-type")) {
            for (index = 0u; index < out->header_count; ++index) {
                if (ascii_equal_case(out->headers[index].name, header->name)) {
                    memset(out, 0, sizeof(*out));
                    return fail(error, REAPER_HTTP_DUPLICATE_HEADER, cursor,
                                "duplicate security-sensitive header is rejected");
                }
            }
        }

        out->header_count += 1u;
        cursor = header_end + 2u;
    }

    if (cursor != block_bytes - 2u) {
        memset(out, 0, sizeof(*out));
        return fail(error, REAPER_HTTP_MALFORMED_HEADERS, cursor,
                    "unexpected bytes after the header terminator");
    }
    if (!out->has_host) {
        memset(out, 0, sizeof(*out));
        return fail(error, REAPER_HTTP_MISSING_HOST, line_end + 2u,
                    "HTTP/1.1 Host header is required");
    }
    if (!out->has_content_length) out->content_length = 0u;
    if (error != NULL) {
        error->status = REAPER_HTTP_OK;
        error->byte_offset = 0u;
        error->message[0] = 0;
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
    case REAPER_HTTP_MALFORMED_HEADERS: return "malformed_headers";
    case REAPER_HTTP_TOO_MANY_HEADERS: return "too_many_headers";
    case REAPER_HTTP_DUPLICATE_HEADER: return "duplicate_header";
    case REAPER_HTTP_MISSING_HOST: return "missing_host";
    case REAPER_HTTP_INVALID_CONTENT_LENGTH: return "invalid_content_length";
    case REAPER_HTTP_BODY_TOO_LARGE: return "body_too_large";
    case REAPER_HTTP_TRANSFER_ENCODING_UNSUPPORTED: return "transfer_encoding_unsupported";
    case REAPER_HTTP_HEADER_BLOCK_TOO_LARGE: return "header_block_too_large";
    default: return "unknown_status";
    }
}
