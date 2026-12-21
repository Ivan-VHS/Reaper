#include "reaper/http_request.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void expect_failure(const unsigned char *line, size_t line_bytes,
                           ReaperHttpStatus expected) {
    ReaperHttpRequestLine parsed;
    ReaperHttpError error;
    const ReaperHttpStatus status = reaper_http_parse_request_line(
        line, line_bytes, &parsed, &error);
    if (status != expected) {
        fprintf(stderr, "unexpected status: got %s wanted %s\n",
                reaper_http_status_name(status), reaper_http_status_name(expected));
    }
    assert(status == expected);
    assert(error.status == expected);
    assert(error.message[0] != 0);
    assert(parsed.method[0] == 0);
    assert(parsed.target[0] == 0);
}

static void expect_head_failure(const char *block, size_t bytes,
                                size_t body_limit, ReaperHttpStatus expected) {
    ReaperHttpRequestHead parsed;
    ReaperHttpError error;
    const ReaperHttpStatus status = reaper_http_parse_request_head(
        (const unsigned char *)block, bytes, body_limit, &parsed, &error);
    if (status != expected) {
        fprintf(stderr, "unexpected head status: got %s wanted %s\n",
                reaper_http_status_name(status), reaper_http_status_name(expected));
    }
    assert(status == expected);
    assert(error.status == expected);
    assert(error.message[0] != 0);
    assert(parsed.header_count == 0u);
    assert(parsed.request_line.method[0] == 0);
}

int main(void) {
    ReaperHttpRequestLine parsed;
    ReaperHttpError error;
    const char *standard = "GET /healthz HTTP/1.1";
    const char *query = "POST /v1/check?format=json HTTP/1.1";
    const char *options = "OPTIONS * HTTP/1.1";
    const char *extension = "CuStOm_1 /v1/check HTTP/1.1";
    const unsigned char slash_method[] = {
        'G', 'E', 'T', 0x5cu, ' ', '/', ' ', 'H', 'T', 'T', 'P', '/', '1', '.', '1', 0u
    };
    const unsigned char bad_method[] = {
        'b', 'a', 'd', 9u, 'm', 'e', 't', 'h', 'o', 'd', ' ',
        '/', 'h', 'e', 'a', 'l', 't', 'h', 'z', ' ',
        'H', 'T', 'T', 'P', '/', '1', '.', '1', 0u
    };
    const unsigned char line_with_crlf[] = {
        'G', 'E', 'T', ' ', '/', 'h', 'e', 'a', 'l', 't', 'h', 'z', ' ',
        'H', 'T', 'T', 'P', '/', '1', '.', '1', 13u, 10u, 0u
    };
    unsigned char overlong[REAPER_HTTP_REQUEST_LINE_MAX + 1u];
    ReaperHttpRequestHead head;

    assert(reaper_http_parse_request_line(
        (const unsigned char *)standard, strlen(standard), &parsed, &error) == REAPER_HTTP_OK);
    assert(strcmp(parsed.method, "GET") == 0);
    assert(strcmp(parsed.target, "/healthz") == 0);
    assert(parsed.method_bytes == 3u);
    assert(parsed.target_bytes == 8u);

    assert(reaper_http_parse_request_line(
        (const unsigned char *)query, strlen(query), &parsed, &error) == REAPER_HTTP_OK);
    assert(strcmp(parsed.method, "POST") == 0);
    assert(strcmp(parsed.target, "/v1/check?format=json") == 0);

    assert(reaper_http_parse_request_line(
        (const unsigned char *)options, strlen(options), &parsed, &error) == REAPER_HTTP_OK);
    assert(strcmp(parsed.method, "OPTIONS") == 0);
    assert(strcmp(parsed.target, "*") == 0);

    assert(reaper_http_parse_request_line(
        (const unsigned char *)extension, strlen(extension), &parsed, &error) == REAPER_HTTP_OK);
    assert(strcmp(parsed.method, "CuStOm_1") == 0);
    assert(strcmp(parsed.target, "/v1/check") == 0);

    expect_failure(bad_method, sizeof(bad_method) - 1u, REAPER_HTTP_INVALID_METHOD);
    expect_failure(slash_method, sizeof(slash_method) - 1u, REAPER_HTTP_INVALID_METHOD);
    expect_failure((const unsigned char *)"GET http://example.test/ HTTP/1.1",
                   strlen("GET http://example.test/ HTTP/1.1"), REAPER_HTTP_INVALID_TARGET);
    expect_failure((const unsigned char *)"GET /healthz#fragment HTTP/1.1",
                   strlen("GET /healthz#fragment HTTP/1.1"), REAPER_HTTP_INVALID_TARGET);
    expect_failure((const unsigned char *)"GET /bad%2 HTTP/1.1",
                   strlen("GET /bad%2 HTTP/1.1"), REAPER_HTTP_INVALID_TARGET);
    expect_failure((const unsigned char *)"GET * HTTP/1.1",
                   strlen("GET * HTTP/1.1"), REAPER_HTTP_INVALID_TARGET);
    expect_failure((const unsigned char *)"GET /healthz HTTP/2.0",
                   strlen("GET /healthz HTTP/2.0"), REAPER_HTTP_UNSUPPORTED_VERSION);
    expect_failure((const unsigned char *)"GET  /healthz HTTP/1.1",
                   strlen("GET  /healthz HTTP/1.1"), REAPER_HTTP_INVALID_TARGET);
    expect_failure(line_with_crlf, sizeof(line_with_crlf) - 1u, REAPER_HTTP_INVALID_ARGUMENT);

    memset(overlong, (int)'A', sizeof(overlong));
    assert(reaper_http_parse_request_line(overlong, sizeof(overlong), &parsed, &error) ==
           REAPER_HTTP_LINE_TOO_LARGE);
    assert(strcmp(reaper_http_status_name(REAPER_HTTP_INVALID_TARGET), "invalid_target") == 0);
    assert(reaper_http_parse_request_line(NULL, 1u, &parsed, &error) ==
           REAPER_HTTP_INVALID_ARGUMENT);

    {
        const char *valid =
            "POST /v1/echo HTTP/1.1\r\n"
            "Host: localhost\r\n"
            "Content-Type: application/json\r\n"
            "Content-Length: 5\r\n"
            "\r\n";
        assert(reaper_http_parse_request_head(
            (const unsigned char *)valid, strlen(valid), 5u, &head, &error) == REAPER_HTTP_OK);
        assert(strcmp(head.request_line.method, "POST") == 0);
        assert(strcmp(head.request_line.target, "/v1/echo") == 0);
        assert(head.header_count == 3u);
        assert(head.has_host == 1 && head.has_content_length == 1);
        assert(head.content_length == 5u);
        assert(strcmp(head.headers[0].name, "Host") == 0);
        assert(strcmp(head.headers[0].value, "localhost") == 0);
    }

    expect_head_failure(
        "GET / HTTP/1.1\r\n\r\n", strlen("GET / HTTP/1.1\r\n\r\n"),
        1024u, REAPER_HTTP_MISSING_HOST);
    expect_head_failure(
        "GET / HTTP/1.1\r\nHost: one\r\nhost: two\r\n\r\n",
        strlen("GET / HTTP/1.1\r\nHost: one\r\nhost: two\r\n\r\n"),
        1024u, REAPER_HTTP_DUPLICATE_HEADER);
    expect_head_failure(
        "POST / HTTP/1.1\r\nHost: local\r\nContent-Length: 3\r\ncontent-length: 3\r\n\r\n",
        strlen("POST / HTTP/1.1\r\nHost: local\r\nContent-Length: 3\r\ncontent-length: 3\r\n\r\n"),
        1024u, REAPER_HTTP_DUPLICATE_HEADER);
    expect_head_failure(
        "POST / HTTP/1.1\r\nHost: local\r\nContent-Length: +3\r\n\r\n",
        strlen("POST / HTTP/1.1\r\nHost: local\r\nContent-Length: +3\r\n\r\n"),
        1024u, REAPER_HTTP_INVALID_CONTENT_LENGTH);
    expect_head_failure(
        "POST / HTTP/1.1\r\nHost: local\r\nContent-Length: 9\r\n\r\n",
        strlen("POST / HTTP/1.1\r\nHost: local\r\nContent-Length: 9\r\n\r\n"),
        8u, REAPER_HTTP_BODY_TOO_LARGE);
    expect_head_failure(
        "POST / HTTP/1.1\r\nHost: local\r\nTransfer-Encoding: chunked\r\n\r\n",
        strlen("POST / HTTP/1.1\r\nHost: local\r\nTransfer-Encoding: chunked\r\n\r\n"),
        1024u, REAPER_HTTP_TRANSFER_ENCODING_UNSUPPORTED);
    expect_head_failure(
        "GET / HTTP/1.1\r\nHost : local\r\n\r\n",
        strlen("GET / HTTP/1.1\r\nHost : local\r\n\r\n"),
        1024u, REAPER_HTTP_MALFORMED_HEADERS);
    expect_head_failure(
        "GET / HTTP/1.1\r\nHost: local\r\n folded\r\n\r\n",
        strlen("GET / HTTP/1.1\r\nHost: local\r\n folded\r\n\r\n"),
        1024u, REAPER_HTTP_MALFORMED_HEADERS);
    expect_head_failure(
        "GET / HTTP/1.1\nHost: local\n\n",
        strlen("GET / HTTP/1.1\nHost: local\n\n"),
        1024u, REAPER_HTTP_MALFORMED_HEADERS);


    expect_head_failure(
        "GET / HTTP/1.1\\r\\nHost: local\\r\\nAuthorization: Bearer one\\r\\nauthorization: Bearer two\\r\\n\\r\\n",
        strlen("GET / HTTP/1.1\\r\\nHost: local\\r\\nAuthorization: Bearer one\\r\\nauthorization: Bearer two\\r\\n\\r\\n"),
        1024u, REAPER_HTTP_DUPLICATE_HEADER);
    expect_head_failure(
        "POST / HTTP/1.1\\r\\nHost: local\\r\\nContent-Length: 999999999999999999999999999999999999\\r\\n\\r\\n",
        strlen("POST / HTTP/1.1\\r\\nHost: local\\r\\nContent-Length: 999999999999999999999999999999999999\\r\\n\\r\\n"),
        (size_t)-1, REAPER_HTTP_INVALID_CONTENT_LENGTH);
    {
        unsigned char oversized_head[REAPER_HTTP_HEADER_BLOCK_MAX + 1u];
        memset(oversized_head, (int)'A', sizeof(oversized_head));
        expect_head_failure(
            oversized_head, sizeof(oversized_head), 1024u,
            REAPER_HTTP_HEADER_BLOCK_TOO_LARGE);
        assert(strcmp(reaper_http_status_name(REAPER_HTTP_HEADER_BLOCK_TOO_LARGE),
                      "header_block_too_large") == 0);
    }
    {
        char too_many_headers[REAPER_HTTP_HEADER_BLOCK_MAX];
        size_t used = 0u;
        unsigned int index;
        int written = snprintf(
            too_many_headers, sizeof(too_many_headers),
            "GET / HTTP/1.1\\r\\nHost: local\\r\\n");
        assert(written > 0);
        used = (size_t)written;
        for (index = 0u; index < REAPER_HTTP_HEADER_COUNT_MAX; ++index) {
            written = snprintf(
                too_many_headers + used, sizeof(too_many_headers) - used,
                "X-Test-%02u: value\\r\\n", index);
            assert(written > 0);
            used += (size_t)written;
        }
        written = snprintf(
            too_many_headers + used, sizeof(too_many_headers) - used, "\\r\\n");
        assert(written > 0);
        used += (size_t)written;
        expect_head_failure(
            (const unsigned char *)too_many_headers, used, 1024u,
            REAPER_HTTP_TOO_MANY_HEADERS);
    }

    puts("native HTTP request-line and request-head parser tests passed");
    return 0;
}
