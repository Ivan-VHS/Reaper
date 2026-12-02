#include "reaper/locale_tag.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    const char *input;
    const char *expected;
} AcceptedCase;

static void test_well_formed_tags_and_casing(void)
{
    static const AcceptedCase cases[] = {
        {"en", "en"},
        {"EN-us", "en-US"},
        {"sr-latn-rs", "sr-Latn-RS"},
        {"zh-Hant-TW", "zh-Hant-TW"},
        {"zh-cmn-Hans-CN", "zh-cmn-Hans-CN"},
        {"sl-rozaj-biske-1994", "sl-rozaj-biske-1994"},
        {"de-DE-u-co-phonebk", "de-DE-u-co-phonebk"},
        {"en-US-u-ca-gregory-nu-latn", "en-US-u-ca-gregory-nu-latn"},
        {"en-t-en-us-h0-hybrid", "en-t-en-us-h0-hybrid"},
        {"en-x-Acme-Theme", "en-x-acme-theme"},
        {"x-Reaper-Local", "x-reaper-local"},
        {"i-KLINGON", "i-klingon"},
        {"EN-gb-OED", "en-gb-oed"},
        {"de-CH-1901", "de-CH-1901"},
        {"und", "und"},
        {"mul", "mul"}
    };
    ReaperLocaleTag parsed;
    for (size_t i = 0u; i < sizeof cases / sizeof cases[0]; ++i) {
        assert(reaper_locale_tag_parse(cases[i].input, &parsed) == REAPER_LOCALE_TAG_OK);
        assert(strcmp(parsed.value, cases[i].expected) == 0);
        assert(parsed.length == strlen(cases[i].expected));
    }
}

static void test_malformed_tags(void)
{
    static const char *const cases[] = {
        "", "e", "en--US", "en_US", "en-abcdefghi", "en-u",
        "en-abcde-ABCDE", "en-x", "x", "en-@", "-en", "en-",
        "en-Latn-Latn", "en-US-US"
    };
    ReaperLocaleTag parsed;
    for (size_t i = 0u; i < sizeof cases / sizeof cases[0]; ++i) {
        assert(reaper_locale_tag_parse(cases[i], &parsed) != REAPER_LOCALE_TAG_OK);
        assert(parsed.value[0] == '\0');
        assert(parsed.length == 0u);
    }
}

static void test_duplicate_subtags(void)
{
    ReaperLocaleTag parsed;
    assert(reaper_locale_tag_parse("en-a-foo-A-bar", &parsed) == REAPER_LOCALE_TAG_DUPLICATE_SUBTAG);
    assert(reaper_locale_tag_parse("en-rozaj-ROZAJ", &parsed) == REAPER_LOCALE_TAG_DUPLICATE_SUBTAG);
}

static void test_arguments_and_length_bound(void)
{
    char tag[REAPER_LOCALE_TAG_MAX_BYTES + 2u];
    ReaperLocaleTag parsed;
    assert(reaper_locale_tag_parse(NULL, &parsed) == REAPER_LOCALE_TAG_INVALID_ARGUMENT);
    assert(reaper_locale_tag_parse("en", NULL) == REAPER_LOCALE_TAG_INVALID_ARGUMENT);

    tag[0] = 'x';
    for (size_t i = 1u; i < REAPER_LOCALE_TAG_MAX_BYTES; i += 2u) {
        tag[i] = '-';
        tag[i + 1u] = 'a';
    }
    tag[REAPER_LOCALE_TAG_MAX_BYTES] = '\0';
    assert(strlen(tag) == REAPER_LOCALE_TAG_MAX_BYTES);
    assert(reaper_locale_tag_parse(tag, &parsed) == REAPER_LOCALE_TAG_OK);
    tag[REAPER_LOCALE_TAG_MAX_BYTES] = 'a';
    tag[REAPER_LOCALE_TAG_MAX_BYTES + 1u] = '\0';
    assert(reaper_locale_tag_parse(tag, &parsed) == REAPER_LOCALE_TAG_TOO_LONG);
}

int main(void)
{
    test_well_formed_tags_and_casing();
    test_malformed_tags();
    test_duplicate_subtags();
    test_arguments_and_length_bound();
    puts("native locale-tag tests: 4 groups passed");
    return 0;
}
