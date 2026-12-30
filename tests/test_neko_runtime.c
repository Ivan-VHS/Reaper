#include "reaper/neko_runtime.h"

#include <assert.h>
#include <stdio.h>

static void test_valid_header(void)
{
    const unsigned char header[REAPER_NEKO_RUNTIME_HEADER_SIZE] = {
        'R', 'N', 'E', 'K', 'O', '\r', '\n', 0x1au,
        0u, 0u, 0u, 42u
    };
    uint32_t length = 0u;

    assert(reaper_neko_runtime_header_parse(
        header, sizeof header, &length
    ) == REAPER_NEKO_RUNTIME_OK);
    assert(length == 42u);
}

static void test_invalid_headers(void)
{
    unsigned char header[REAPER_NEKO_RUNTIME_HEADER_SIZE] = {
        'R', 'N', 'E', 'K', 'O', '\r', '\n', 0x1au,
        0u, 0u, 0u, 2u
    };
    uint32_t length = 99u;

    assert(reaper_neko_runtime_header_parse(
        header, sizeof header - 1u, &length
    ) == REAPER_NEKO_RUNTIME_TRUNCATED_HEADER);
    assert(length == 0u);

    header[0] = (unsigned char)'X';
    assert(reaper_neko_runtime_header_parse(
        header, sizeof header, &length
    ) == REAPER_NEKO_RUNTIME_INVALID_MAGIC);

    header[0] = (unsigned char)'R';
    header[11] = 1u;
    assert(reaper_neko_runtime_header_parse(
        header, sizeof header, &length
    ) == REAPER_NEKO_RUNTIME_INVALID_MANIFEST_LENGTH);

    header[9] = 0x10u;
    header[11] = 1u;
    assert(reaper_neko_runtime_header_parse(
        header, sizeof header, &length
    ) == REAPER_NEKO_RUNTIME_INVALID_MANIFEST_LENGTH);

    assert(reaper_neko_runtime_header_parse(
        NULL, sizeof header, &length
    ) == REAPER_NEKO_RUNTIME_INVALID_ARGUMENT);
    assert(reaper_neko_runtime_header_parse(
        header, sizeof header, NULL
    ) == REAPER_NEKO_RUNTIME_INVALID_ARGUMENT);
}

int main(void)
{
    test_valid_header();
    test_invalid_headers();
    puts("NEKO runtime envelope tests: 2 groups passed");
    return 0;
}
