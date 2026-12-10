#include "reaper/source_extension.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_pair_normalization_and_ordered_composition(void)
{
    char normalized[3];
    char combined[5];
    assert(reaper_source_extension_pair_normalize("NE", normalized, sizeof normalized) ==
           REAPER_SOURCE_EXTENSION_OK);
    assert(strcmp(normalized, "ne") == 0);
    assert(reaper_source_extension_compose("NE", "Ka", combined, sizeof combined) ==
           REAPER_SOURCE_EXTENSION_OK);
    assert(strcmp(combined, "neka") == 0);
    assert(reaper_source_extension_compose("ka", "ne", combined, sizeof combined) ==
           REAPER_SOURCE_EXTENSION_OK);
    assert(strcmp(combined, "kane") == 0);
}

static void test_invalid_pairs_and_output_bounds(void)
{
    char normalized[3];
    char combined[5];
    assert(reaper_source_extension_pair_normalize("n", normalized, sizeof normalized) ==
           REAPER_SOURCE_EXTENSION_INVALID_PAIR);
    assert(reaper_source_extension_pair_normalize("n3", normalized, sizeof normalized) ==
           REAPER_SOURCE_EXTENSION_INVALID_PAIR);
    assert(reaper_source_extension_pair_normalize("ne", normalized, 2u) ==
           REAPER_SOURCE_EXTENSION_OUTPUT_TOO_SMALL);
    assert(reaper_source_extension_compose("ne", "k", combined, sizeof combined) ==
           REAPER_SOURCE_EXTENSION_INVALID_PAIR);
    assert(reaper_source_extension_compose("ne", "ka", combined, 4u) ==
           REAPER_SOURCE_EXTENSION_OUTPUT_TOO_SMALL);
    assert(reaper_source_extension_pair_normalize(NULL, normalized, sizeof normalized) ==
           REAPER_SOURCE_EXTENSION_INVALID_ARGUMENT);
}

static void test_extracts_pair_and_composed_chains(void)
{
    char code[REAPER_SOURCE_EXTENSION_MAX_CODE_LENGTH + 1u];
    size_t length = 0u;
    assert(reaper_source_extension_extract("src/code.ne.rpr", code, sizeof code, &length) ==
           REAPER_SOURCE_EXTENSION_OK);
    assert(strcmp(code, "ne") == 0 && length == 2u);
    assert(reaper_source_extension_extract("src.code/merged.NEKA.RPR", code, sizeof code, &length) ==
           REAPER_SOURCE_EXTENSION_OK);
    assert(strcmp(code, "neka") == 0 && length == 4u);
    assert(reaper_source_extension_extract("merged.nekacp.rpr", code, sizeof code, &length) ==
           REAPER_SOURCE_EXTENSION_OK);
    assert(strcmp(code, "nekacp") == 0 && length == 6u);
}

static void test_role_chain_length_limit(void)
{
    char filename[80];
    char code[REAPER_SOURCE_EXTENSION_MAX_CODE_LENGTH + 1u];
    size_t length = 0u;
    memcpy(filename, "m.", 2u);
    for (size_t i = 0u; i < REAPER_SOURCE_EXTENSION_MAX_CODE_LENGTH; ++i) {
        filename[2u + i] = (i % 2u) == 0u ? 'n' : 'e';
    }
    memcpy(filename + 2u + REAPER_SOURCE_EXTENSION_MAX_CODE_LENGTH, ".rpr", 5u);
    assert(reaper_source_extension_extract(filename, code, sizeof code, &length) ==
           REAPER_SOURCE_EXTENSION_OK);
    assert(length == REAPER_SOURCE_EXTENSION_MAX_CODE_LENGTH);

    filename[2u + REAPER_SOURCE_EXTENSION_MAX_CODE_LENGTH] = 'n';
    filename[3u + REAPER_SOURCE_EXTENSION_MAX_CODE_LENGTH] = 'e';
    memcpy(filename + 2u + REAPER_SOURCE_EXTENSION_MAX_CODE_LENGTH + 2u, ".rpr", 5u);
    assert(reaper_source_extension_extract(filename, code, sizeof code, &length) ==
           REAPER_SOURCE_EXTENSION_NOT_FOUND);
}

static void test_rejects_unmarked_or_malformed_names(void)
{
    char code[REAPER_SOURCE_EXTENSION_MAX_CODE_LENGTH + 1u];
    size_t length = 99u;
    assert(reaper_source_extension_extract("plain.rpr", code, sizeof code, &length) ==
           REAPER_SOURCE_EXTENSION_NOT_FOUND);
    assert(length == 0u && code[0] == '\0');
    assert(reaper_source_extension_extract("plain.ne.rflow", code, sizeof code, &length) ==
           REAPER_SOURCE_EXTENSION_INVALID_FILENAME);
    assert(reaper_source_extension_extract("plain.abc.rpr", code, sizeof code, &length) ==
           REAPER_SOURCE_EXTENSION_NOT_FOUND);
    assert(reaper_source_extension_extract("plain.n3.rpr", code, sizeof code, &length) ==
           REAPER_SOURCE_EXTENSION_NOT_FOUND);
    assert(reaper_source_extension_extract("plain.ne.rpr", code, 2u, &length) ==
           REAPER_SOURCE_EXTENSION_OUTPUT_TOO_SMALL);
    assert(reaper_source_extension_extract(NULL, code, sizeof code, &length) ==
           REAPER_SOURCE_EXTENSION_INVALID_ARGUMENT);
}

int main(void)
{
    test_pair_normalization_and_ordered_composition();
    test_invalid_pairs_and_output_bounds();
    test_extracts_pair_and_composed_chains();
    test_role_chain_length_limit();
    test_rejects_unmarked_or_malformed_names();
    puts("native Reaper source-extension tests: 5 groups passed");
    return 0;
}
