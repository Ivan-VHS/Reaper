#include "reaper/framework_next10.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static const char *EXPECTED_NAMES[] = {
    "Flow123",
    "RepRep",
    "Beppo Grillo",
    "Silican",
    "So Sweetie",
    "Pacific Planet",
    "JUI-fennemen",
    "HlopCHINSO",
    "BARRE",
    "Treath"
};

static void catalogue_is_complete_and_well_formed(void) {
    assert(reaper_next10_framework_count() == 10U);
    assert(reaper_next10_framework_catalog_validate());
    assert(reaper_next10_framework_at(0U) != NULL);
    assert(reaper_next10_framework_at(9U) != NULL);
    assert(reaper_next10_framework_at(10U) == NULL);
}

static void public_names_and_order_are_stable(void) {
    size_t index;

    assert(sizeof(EXPECTED_NAMES) / sizeof(EXPECTED_NAMES[0]) == 10U);
    for (index = 0U; index < 10U; ++index) {
        const ReaperNext10FrameworkSpec *spec = reaper_next10_framework_at(index);
        assert(spec != NULL);
        assert(strcmp(spec->name, EXPECTED_NAMES[index]) == 0);
        assert(strncmp(spec->source_path, "frameworks/next10/", 18U) == 0);
        assert(strstr(spec->source_path, ".rpr") != NULL);
    }
}

static void lookup_is_case_insensitive_and_fails_closed(void) {
    const ReaperNext10FrameworkSpec *by_name =
        reaper_next10_framework_find("JUI-fennemen");
    const ReaperNext10FrameworkSpec *by_id =
        reaper_next10_framework_find("JUI-FENNEMEN");

    assert(by_name != NULL);
    assert(by_id == by_name);
    assert(reaper_next10_framework_find("unknown") == NULL);
    assert(reaper_next10_framework_find(NULL) == NULL);
    assert(reaper_next10_framework_find("") == NULL);
}

static void each_framework_has_its_own_domain_and_source(void) {
    size_t left_index;

    for (left_index = 0U; left_index < reaper_next10_framework_count(); ++left_index) {
        const ReaperNext10FrameworkSpec *left =
            reaper_next10_framework_at(left_index);
        size_t right_index;

        assert(left != NULL);
        assert(left->id[0] != '\0');
        assert(left->domain[0] != '\0');
        assert(left->responsibility[0] != '\0');

        for (right_index = left_index + 1U;
             right_index < reaper_next10_framework_count();
             ++right_index) {
            const ReaperNext10FrameworkSpec *right =
                reaper_next10_framework_at(right_index);
            assert(right != NULL);
            assert(strcmp(left->domain, right->domain) != 0);
            assert(strcmp(left->source_path, right->source_path) != 0);
        }
    }
}

int main(void) {
    catalogue_is_complete_and_well_formed();
    public_names_and_order_are_stable();
    lookup_is_case_insensitive_and_fails_closed();
    each_framework_has_its_own_domain_and_source();
    puts("native Next10 framework registry tests: 4 groups passed");
    return 0;
}
