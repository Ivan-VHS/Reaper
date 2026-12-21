#include "reaper/style_fabric.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_catalogue(void) {
    static const char *const expected[] = {
        "MORPH", "RAIL", "THEATRE", "PULSE", "FORGE", "CONTRACT",
        "QUERY", "PARALLEL", "PROOF", "LENS", "CANVAS"
    };
    assert(reaper_style_fabric_count() == REAPER_STYLE_FABRIC_MAX_STYLES);
    for (size_t index = 0u; index < REAPER_STYLE_FABRIC_MAX_STYLES; ++index) {
        const ReaperStyleDescriptor *style = reaper_style_fabric_at(index);
        assert(style != NULL);
        assert(strcmp(style->id, expected[index]) == 0);
        assert(style->label[0] != '\0');
        assert(strncmp(style->ir_target, "FlowIR.", 7u) == 0);
        assert(reaper_style_fabric_find(style->id) == style);
    }
    assert(reaper_style_fabric_at(REAPER_STYLE_FABRIC_MAX_STYLES) == NULL);
    assert(reaper_style_fabric_find("missing") == NULL);
    assert(reaper_style_fabric_find(NULL) == NULL);
}

static void test_valid_selection(void) {
    const char *const enabled[] = {"MORPH", "RAIL", "PULSE"};
    ReaperStyleError error = {REAPER_STYLE_INVALID_ARGUMENT, 0u, NULL};
    assert(reaper_style_fabric_validate_selection(enabled, 3u, "RAIL", &error));
    assert(error.code == REAPER_STYLE_OK);
}

static void test_selection_failures(void) {
    const char *const duplicate[] = {"RAIL", "RAIL"};
    const char *const unknown[] = {"MORPH", "UNKNOWN"};
    const char *const missing_default[] = {"MORPH", "PULSE"};
    ReaperStyleError error = {REAPER_STYLE_OK, 0u, NULL};

    assert(!reaper_style_fabric_validate_selection(duplicate, 2u, "RAIL", &error));
    assert(error.code == REAPER_STYLE_DUPLICATE_ID);
    assert(!reaper_style_fabric_validate_selection(unknown, 2u, "MORPH", &error));
    assert(error.code == REAPER_STYLE_UNKNOWN_ID);
    assert(!reaper_style_fabric_validate_selection(missing_default, 2u, "RAIL", &error));
    assert(error.code == REAPER_STYLE_DEFAULT_NOT_ENABLED);
    assert(!reaper_style_fabric_validate_selection(duplicate, 0u, "RAIL", &error));
    assert(error.code == REAPER_STYLE_EMPTY_SELECTION);
    assert(!reaper_style_fabric_validate_selection(duplicate, 12u, "RAIL", &error));
    assert(error.code == REAPER_STYLE_TOO_MANY_ENABLED);
    assert(!reaper_style_fabric_validate_selection(NULL, 1u, "RAIL", &error));
    assert(error.code == REAPER_STYLE_INVALID_ARGUMENT);
}

int main(void) {
    test_catalogue();
    test_valid_selection();
    test_selection_failures();
    puts("Reaper Style Fabric v1 C17 tests: PASS");
    return 0;
}
