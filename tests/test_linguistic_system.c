#include "reaper/linguistic_system.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_catalogue_integrity(void) {
    assert(reaper_linguistic_system_count() == 34u);
    assert(reaper_linguistic_system_validate());
    assert(reaper_linguistic_system_at(0u) != NULL);
    assert(reaper_linguistic_system_at(33u) != NULL);
    assert(reaper_linguistic_system_at(34u) == NULL);
    assert(reaper_linguistic_system_find_id("natural_language") != NULL);
    assert(reaper_linguistic_system_find_id("missing_concept") == NULL);
}

static void test_exact_lookup_and_polysemy(void) {
    const ReaperLinguisticConcept *matches[4] = { NULL, NULL, NULL, NULL };
    size_t count = reaper_linguistic_system_lookup("IDIOM", matches, 4u);
    assert(count == 2u);
    assert(matches[0] != NULL && matches[1] != NULL);
    assert(strcmp(matches[0]->id, "idiom_variety") == 0);
    assert(strcmp(matches[1]->id, "idiom_expression") == 0);

    count = reaper_linguistic_system_lookup("Mother Tongue", matches, 4u);
    assert(count == 1u && strcmp(matches[0]->id, "native_language") == 0);
    count = reaper_linguistic_system_lookup("formal language", matches, 4u);
    assert(count == 1u && strcmp(matches[0]->id, "formal_language") == 0);
    count = reaper_linguistic_system_lookup("not a linguistic term", matches, 4u);
    assert(count == 0u);
    assert(reaper_linguistic_system_lookup(NULL, matches, 4u) == 0u);
}

static void test_bounded_results(void) {
    const ReaperLinguisticConcept *matches[1] = { NULL };
    size_t count = reaper_linguistic_system_lookup("idiom", matches, 1u);
    assert(count == 2u);
    assert(matches[0] != NULL);
    assert(reaper_linguistic_system_lookup("idiom", NULL, 0u) == 2u);
}

int main(void) {
    test_catalogue_integrity();
    test_exact_lookup_and_polysemy();
    test_bounded_results();
    puts("Reaper linguistic system v1 tests: PASS");
    return 0;
}
