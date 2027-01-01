#include "assistant_guard.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_named_credentials_are_redacted(void) {
    const char input[] =
        "{\"title\":\"cache bug\",\"api_key\":\"sk-proj-SECRET123\","
        "\"comment\":\"token=ghp_PRIVATE456\"}";
    char output[1024];
    size_t output_size = 0u;

    assert(assistant_guard_sanitize(input, strlen(input), output,
                                    sizeof(output), &output_size) == 0);
    assert(output_size == strlen(output));
    assert(strstr(output, "SECRET123") == NULL);
    assert(strstr(output, "PRIVATE456") == NULL);
    assert(strstr(output, "[REDACTED]") != NULL);
    assert(strstr(output, "cache bug") != NULL);
}

static void test_bearer_and_github_tokens_are_redacted(void) {
    const char input[] =
        "Authorization: Bearer abcdef123456 ghp_abcdef123 github_pat_XYZ";
    char output[1024];
    size_t output_size = 0u;

    assert(assistant_guard_sanitize(input, strlen(input), output,
                                    sizeof(output), &output_size) == 0);
    assert(strstr(output, "abcdef123456") == NULL);
    assert(strstr(output, "abcdef123") == NULL);
    assert(strstr(output, "github_pat_XYZ") == NULL);
    assert(strstr(output, "[REDACTED]") != NULL);
}

static void test_safe_context_is_preserved(void) {
    const char input[] =
        "repo=Ivan-VHS/Reaper\nevent=pull_request\ntitle=Parser regression";
    char output[256];
    size_t output_size = 0u;

    assert(assistant_guard_sanitize(input, strlen(input), output,
                                    sizeof(output), &output_size) == 0);
    assert(strcmp(input, output) == 0);
}

static void test_invalid_and_oversized_inputs_are_rejected(void) {
    char output[8];
    size_t output_size = 0u;
    char oversized[ASSISTANT_GUARD_MAX_INPUT + 2u];

    memset(oversized, 'A', sizeof(oversized));
    assert(assistant_guard_sanitize(NULL, 0u, output,
                                    sizeof(output), &output_size) == -1);
    assert(assistant_guard_sanitize(oversized, sizeof(oversized), output,
                                    sizeof(output), &output_size) == -2);
}

static void test_small_output_buffer_is_rejected(void) {
    const char input[] = "ordinary metadata that cannot fit";
    char output[4];
    size_t output_size = 0u;

    assert(assistant_guard_sanitize(input, strlen(input), output,
                                    sizeof(output), &output_size) == -3);
}

int main(void) {
    test_named_credentials_are_redacted();
    test_bearer_and_github_tokens_are_redacted();
    test_safe_context_is_preserved();
    test_invalid_and_oversized_inputs_are_rejected();
    test_small_output_buffer_is_rejected();
    puts("assistant_guard: all tests passed");
    return 0;
}
