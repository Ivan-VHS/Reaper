#include "reaper/http_request.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void expect_failure(const char *line, ReaperHttpStatus expected) {
    ReaperHttpRequestLine parsed;
    ReaperHttpError error;
    const ReaperHttpStatus status = reaper_http_parse_request_line(
        (const unsigned char *)line, strlen(line), &parsed, &error);
    if (status != expected) {
        fprintf(stderr, "unexpected status for %s: got %s wanted %s\n",
                line, reaper_http_status_name(status), reaper_http_status_name(expected));
    }
    assert(status == expected);
    assert(error.status == expected);
    assert(error.message[0] != '\0');
    assert(parsed.method[0] == '\0');
    assert(parsed.target[0] == '\0');
}

int main(void) {
    ReaperHttpRequestLine parsed;
    ReaperHttpError error;
    const char *standard = "GET /healthz HTTP/1.1";
    const char *query = "POST /v1/check?format=json HTTP/1.1";
    const char *options = "OPTIONS * HTTP/1.1";
    const char *extension = "CuStOm_1 /v1/check HTTP/1.1";
    unsigned char overlong[REAPER_HTTP_REQUEST_LINE_MAX + 1u];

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

    expect_failure("bad\\tmethod /healthz HTTP/1.1", REAPER_HTTP_INVALID_METHOD);
    expect_failure("GET http://example.test/ HTTP/1.1", REAPER_HTTP_INVALID_TARGET);
    expect_failure("GET /healthz#fragment HTTP/1.1", REAPER_HTTP_INVALID_TARGET);
    expect_failure("GET /bad%2 HTTP/1.1", REAPER_HTTP_INVALID_TARGET);
    expect_failure("GET * HTTP/1.1", REAPER_HTTP_INVALID_TARGET);
    expect_failure("GET /healthz HTTP/2.0", REAPER_HTTP_UNSUPPORTED_VERSION);
    expect_failure("GET  /healthz HTTP/1.1", REAPER_HTTP_INVALID_TARGET);
    expect_failure("GET /healthz HTTP/1.1\\r\\n", REAPER_HTTP_INVALID_ARGUMENT);

    memset(overlong, (int)'A', sizeof(overlong));
    assert(reaper_http_parse_request_line(overlong, sizeof(overlong), &parsed, &error) ==
           REAPER_HTTP_LINE_TOO_LARGE);
    assert(strcmp(reaper_http_status_name(REAPER_HTTP_INVALID_TARGET), "invalid_target") == 0);
    assert(reaper_http_parse_request_line(NULL, 1u, &parsed, &error) ==
           REAPER_HTTP_INVALID_ARGUMENT);

    puts("native HTTP request-line parser tests passed");
    return 0;
}
