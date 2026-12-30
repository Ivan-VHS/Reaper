#include "vhs_agent_host.h"
#include <stdio.h>
#include <string.h>

static int check(int condition, const char *label) {
    if (condition) {
        printf("[PASS] %s\n", label);
        return 0;
    }
    printf("[FAIL] %s\n", label);
    return 1;
}

int main(void) {
    int failures = 0;
    const char *good =
        "{\"id\":\"resp_test_1\",\"output\":[{\"type\":\"message\",\"content\":["
        "{\"type\":\"output_text\",\"text\":\"Line one\\nLine two \\u2014 Reaper\"}]}]}";
    const char *bad = "{\"id\":\"resp_bad\",\"error\":{\"message\":\"invalid request\"}}";
    const char *dual = "{\"id\":\"resp_dual\",\"output_text\":\"direct text\",\"output\":[{\"content\":[{\"type\":\"output_text\",\"text\":\"array text\"}]}]}";

    failures += check(reaper_vhs_agent_test_parse_response(good) == 1, "parses a Responses API text block");
    failures += check(reaper_vhs_agent_test_parse_response(dual) == 1, "accepts a convenience output_text property");
    failures += check(strcmp(reaper_vhs_agent_last_output_text(), "direct text") == 0, "does not duplicate direct and array output text");
    failures += check(reaper_vhs_agent_test_parse_response(good) == 1, "re-parses canonical output array after dual-shape check");
    failures += check(strcmp(reaper_vhs_agent_last_response_id(), "resp_test_1") == 0, "extracts response id");
    failures += check(strcmp(reaper_vhs_agent_last_output_text(), "Line one\nLine two — Reaper") == 0, "decodes JSON escapes and Unicode");
    failures += check(reaper_vhs_agent_test_parse_response("{broken") == 0, "rejects malformed JSON");
    failures += check(strstr(reaper_vhs_agent_last_error(), "malformed JSON") != NULL, "reports malformed response");
    failures += check(reaper_vhs_agent_test_parse_response(bad) == 0, "rejects provider error envelope as output");
    failures += check(strstr(reaper_vhs_agent_last_error(), "invalid request") != NULL, "extracts provider error message");
    failures += check(reaper_vhs_agent_epoch_seconds() > 0u, "returns a UTC epoch timestamp for cache TTL");
    failures += check(reaper_vhs_agent_write_text_under("/tmp", "../outside.txt", "blocked") != 0,
                      "rejects path traversal before writing");
    failures += check(reaper_vhs_agent_write_text_under("/tmp", "/absolute.txt", "blocked") != 0,
                      "rejects absolute paths before writing");

    if (failures) {
        printf("%d check(s) failed\n", failures);
        return 1;
    }
    printf("REAPER_VHS_AGENT_HOST_TESTS:PASS\n");
    return 0;
}
