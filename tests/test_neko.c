#include "reaper/neko.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void test_pair_and_chain_composition(void)
{
    char pair[3], code[REAPER_NEKO_MAX_CODE_LENGTH + 1u];
    size_t length = 0u;
    assert(reaper_neko_pair_normalize("TX", pair, sizeof pair) == REAPER_NEKO_OK);
    assert(strcmp(pair, "tx") == 0);
    assert(reaper_neko_compose_codes("TX", "Pn", code, sizeof code, &length) == REAPER_NEKO_OK);
    assert(strcmp(code, "txpn") == 0 && length == 4u);
    assert(reaper_neko_compose_codes("qz", "qz", code, sizeof code, &length) == REAPER_NEKO_OK);
    assert(strcmp(code, "qzqz") == 0);
    assert(reaper_neko_code_chain_validate("qzqz", &length) == REAPER_NEKO_OK && length == 4u);
}
static void test_arbitrary_file_extensions(void)
{
    char code[5], first[3], second[3];
    assert(reaper_neko_extension_pair("photo.JPEG", first, sizeof first) == REAPER_NEKO_OK);
    assert(strcmp(first, "je") == 0);
    assert(reaper_neko_extension_pair("archive.tar.GZ", second, sizeof second) == REAPER_NEKO_OK);
    assert(strcmp(second, "gz") == 0);
    assert(reaper_neko_compose_file_extension("photo.JPEG", "archive.tar.GZ", code, sizeof code) == REAPER_NEKO_OK);
    assert(strcmp(code, "jegz") == 0);
    assert(reaper_neko_extension_pair("notes.x", first, sizeof first) == REAPER_NEKO_OK);
    assert(first[0] == 'x' && first[1] >= 'a' && first[1] <= 'z');
    assert(reaper_neko_extension_pair(".gitignore", first, sizeof first) == REAPER_NEKO_OK);
    assert(first[0] >= 'a' && first[0] <= 'z' && first[1] >= 'a' && first[1] <= 'z');
    assert(reaper_neko_extension_pair("archive.123", first, sizeof first) == REAPER_NEKO_OK);
    assert(first[0] >= 'a' && first[0] <= 'z' && first[1] >= 'a' && first[1] <= 'z');
}
static void test_rpr_compatibility_extraction(void)
{
    char code[REAPER_NEKO_MAX_CODE_LENGTH + 1u];
    size_t length = 0u;
    assert(reaper_neko_extract_rpr_code("src/code.NEKA.RPR", code, sizeof code, &length) == REAPER_NEKO_OK);
    assert(strcmp(code, "neka") == 0 && length == 4u);
    assert(reaper_neko_extract_rpr_code("plain.rpr", code, sizeof code, &length) == REAPER_NEKO_CODE_NOT_FOUND);
    assert(reaper_neko_extract_rpr_code("plain.ne.rflow", code, sizeof code, &length) == REAPER_NEKO_INVALID_FILENAME);
}
static void test_invalid_inputs_and_capacity(void)
{
    char pair[3], code[5];
    size_t length = 0u;
    assert(reaper_neko_pair_normalize("n3", pair, sizeof pair) == REAPER_NEKO_INVALID_PAIR);
    assert(reaper_neko_pair_normalize("ne", pair, 2u) == REAPER_NEKO_OUTPUT_TOO_SMALL);
    assert(reaper_neko_compose_codes("ne", "ka", code, 4u, &length) == REAPER_NEKO_OUTPUT_TOO_SMALL);
    assert(reaper_neko_compose_codes("n", "ka", code, sizeof code, &length) == REAPER_NEKO_INVALID_CODE_CHAIN);
    assert(reaper_neko_compose_codes(NULL, "ka", code, sizeof code, &length) == REAPER_NEKO_INVALID_ARGUMENT);
}
int main(void)
{
    test_pair_and_chain_composition();
    test_arbitrary_file_extensions();
    test_rpr_compatibility_extraction();
    test_invalid_inputs_and_capacity();
    puts("NEKO native tests: 4 groups passed");
    return 0;
}
