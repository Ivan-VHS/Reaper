#include "locale_tag.h"

#include <stdbool.h>
#include <string.h>

#define NLI_MAX_PARTS 128u

typedef struct {
    size_t start;
    size_t length;
} NliPart;

typedef enum {
    NLI_CASE_LOWER = 0,
    NLI_CASE_TITLE,
    NLI_CASE_UPPER
} NliCase;

static bool nli_alpha(unsigned char c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

static bool nli_digit(unsigned char c)
{
    return c >= '0' && c <= '9';
}

static bool nli_alnum(unsigned char c)
{
    return nli_alpha(c) || nli_digit(c);
}

static unsigned char nli_lower(unsigned char c)
{
    return c >= 'A' && c <= 'Z' ? (unsigned char)(c + ('a' - 'A')) : c;
}

static unsigned char nli_upper(unsigned char c)
{
    return c >= 'a' && c <= 'z' ? (unsigned char)(c - ('a' - 'A')) : c;
}

static bool nli_all_alpha(const char *s, NliPart p)
{
    for (size_t i = 0u; i < p.length; ++i) {
        if (!nli_alpha((unsigned char)s[p.start + i])) return false;
    }
    return true;
}

static bool nli_all_digits(const char *s, NliPart p)
{
    for (size_t i = 0u; i < p.length; ++i) {
        if (!nli_digit((unsigned char)s[p.start + i])) return false;
    }
    return true;
}

static bool nli_part_is(const char *s, NliPart p, char expected)
{
    return p.length == 1u &&
           nli_lower((unsigned char)s[p.start]) == (unsigned char)expected;
}

static bool nli_part_equal_ci(const char *s, NliPart p, const char *expected)
{
    size_t n = strlen(expected);
    if (p.length != n) return false;
    for (size_t i = 0u; i < n; ++i) {
        if (nli_lower((unsigned char)s[p.start + i]) != (unsigned char)expected[i]) {
            return false;
        }
    }
    return true;
}

static bool nli_grandfathered(const char *s, size_t length)
{
    static const char *const tags[] = {
        "en-gb-oed", "i-ami", "i-bnn", "i-default", "i-enochian",
        "i-hak", "i-klingon", "i-lux", "i-mingo", "i-navajo",
        "i-pwn", "i-tao", "i-tay", "i-tsu", "sgn-be-fr",
        "sgn-be-nl", "sgn-ch-de", "art-lojban", "cel-gaulish",
        "no-bok", "no-nyn", "zh-guoyu", "zh-hakka", "zh-min",
        "zh-min-nan", "zh-xiang"
    };

    for (size_t i = 0u; i < sizeof tags / sizeof tags[0]; ++i) {
        if (strlen(tags[i]) != length) continue;
        size_t j = 0u;
        while (j < length &&
               nli_lower((unsigned char)s[j]) == (unsigned char)tags[i][j]) {
            ++j;
        }
        if (j == length) return true;
    }
    return false;
}

static bool nli_variant(const char *s, NliPart p)
{
    return (p.length >= 5u && p.length <= 8u) ||
           (p.length == 4u && nli_digit((unsigned char)s[p.start]));
}

static bool nli_region(const char *s, NliPart p)
{
    return (p.length == 2u && nli_all_alpha(s, p)) ||
           (p.length == 3u && nli_all_digits(s, p));
}

static bool nli_script(const char *s, NliPart p)
{
    return p.length == 4u && nli_all_alpha(s, p);
}

static void nli_append(
    char *out,
    size_t *out_length,
    const char *input,
    NliPart part,
    NliCase mode
)
{
    if (*out_length != 0u) out[(*out_length)++] = '-';
    for (size_t i = 0u; i < part.length; ++i) {
        unsigned char c = (unsigned char)input[part.start + i];
        if (mode == NLI_CASE_TITLE) c = i == 0u ? nli_upper(c) : nli_lower(c);
        else if (mode == NLI_CASE_UPPER) c = nli_upper(c);
        else c = nli_lower(c);
        out[(*out_length)++] = (char)c;
    }
}

static ReaperLocaleTagStatus nli_fail(ReaperLocaleTag *out, ReaperLocaleTagStatus status)
{
    if (out != NULL) memset(out, 0, sizeof *out);
    return status;
}

ReaperLocaleTagStatus reaper_locale_tag_parse(const char *input, ReaperLocaleTag *out)
{
    NliPart parts[NLI_MAX_PARTS];
    size_t tag_length = 0u;
    size_t part_count = 0u;
    size_t cursor = 0u;
    size_t index = 0u;
    char normalized[REAPER_LOCALE_TAG_MAX_BYTES + 1u] = {0};
    size_t normalized_length = 0u;

    if (input == NULL || out == NULL) return nli_fail(out, REAPER_LOCALE_TAG_INVALID_ARGUMENT);
    while (tag_length <= REAPER_LOCALE_TAG_MAX_BYTES && input[tag_length] != '\0') ++tag_length;
    if (tag_length == 0u) return nli_fail(out, REAPER_LOCALE_TAG_EMPTY);
    if (tag_length > REAPER_LOCALE_TAG_MAX_BYTES) return nli_fail(out, REAPER_LOCALE_TAG_TOO_LONG);

    while (cursor < tag_length) {
        size_t start = cursor;
        while (cursor < tag_length && input[cursor] != '-') {
            if (!nli_alnum((unsigned char)input[cursor])) {
                return nli_fail(out, REAPER_LOCALE_TAG_MALFORMED);
            }
            ++cursor;
        }
        size_t length = cursor - start;
        if (length == 0u || length > 8u || part_count >= NLI_MAX_PARTS) {
            return nli_fail(out, REAPER_LOCALE_TAG_MALFORMED);
        }
        parts[part_count].start = start;
        parts[part_count].length = length;
        ++part_count;
        if (cursor < tag_length) {
            ++cursor;
            if (cursor == tag_length) return nli_fail(out, REAPER_LOCALE_TAG_MALFORMED);
        }
    }

    if (nli_grandfathered(input, tag_length)) {
        for (size_t i = 0u; i < part_count; ++i) {
            nli_append(normalized, &normalized_length, input, parts[i], NLI_CASE_LOWER);
        }
    } else if (nli_part_is(input, parts[0], 'x')) {
        if (part_count < 2u) return nli_fail(out, REAPER_LOCALE_TAG_MALFORMED);
        for (size_t i = 0u; i < part_count; ++i) {
            nli_append(normalized, &normalized_length, input, parts[i], NLI_CASE_LOWER);
        }
    } else {
        NliPart language = parts[0];
        if (!nli_all_alpha(input, language) ||
            !((language.length >= 2u && language.length <= 3u) ||
              language.length == 4u ||
              (language.length >= 5u && language.length <= 8u))) {
            return nli_fail(out, REAPER_LOCALE_TAG_MALFORMED);
        }

        nli_append(normalized, &normalized_length, input, language, NLI_CASE_LOWER);
        index = 1u;

        if (language.length <= 3u) {
            size_t extlangs = 0u;
            while (index < part_count && extlangs < 3u &&
                   parts[index].length == 3u && nli_all_alpha(input, parts[index])) {
                nli_append(normalized, &normalized_length, input, parts[index], NLI_CASE_LOWER);
                ++index;
                ++extlangs;
            }
        }

        if (index < part_count && nli_script(input, parts[index])) {
            nli_append(normalized, &normalized_length, input, parts[index], NLI_CASE_TITLE);
            ++index;
        }
        if (index < part_count && nli_region(input, parts[index])) {
            nli_append(normalized, &normalized_length, input, parts[index], NLI_CASE_UPPER);
            ++index;
        }

        size_t variant_start = index;
        while (index < part_count && nli_variant(input, parts[index])) {
            for (size_t previous = variant_start; previous < index; ++previous) {
                if (parts[previous].length != parts[index].length) continue;
                bool equal = true;
                for (size_t j = 0u; j < parts[index].length; ++j) {
                    if (nli_lower((unsigned char)input[parts[previous].start + j]) !=
                        nli_lower((unsigned char)input[parts[index].start + j])) {
                        equal = false;
                        break;
                    }
                }
                if (equal) return nli_fail(out, REAPER_LOCALE_TAG_DUPLICATE_SUBTAG);
            }
            nli_append(normalized, &normalized_length, input, parts[index], NLI_CASE_LOWER);
            ++index;
        }

        bool seen_singletons[36] = {false};
        while (index < part_count && parts[index].length == 1u &&
               !nli_part_is(input, parts[index], 'x')) {
            unsigned char singleton = nli_lower((unsigned char)input[parts[index].start]);
            size_t slot = nli_digit(singleton)
                ? (size_t)(singleton - '0')
                : 10u + (size_t)(singleton - 'a');
            if (seen_singletons[slot]) return nli_fail(out, REAPER_LOCALE_TAG_DUPLICATE_SUBTAG);
            seen_singletons[slot] = true;
            nli_append(normalized, &normalized_length, input, parts[index], NLI_CASE_LOWER);
            ++index;

            size_t extension_start = index;
            while (index < part_count && parts[index].length >= 2u) {
                nli_append(normalized, &normalized_length, input, parts[index], NLI_CASE_LOWER);
                ++index;
            }
            if (index == extension_start) return nli_fail(out, REAPER_LOCALE_TAG_MALFORMED);
        }

        if (index < part_count && nli_part_is(input, parts[index], 'x')) {
            nli_append(normalized, &normalized_length, input, parts[index], NLI_CASE_LOWER);
            ++index;
            if (index == part_count) return nli_fail(out, REAPER_LOCALE_TAG_MALFORMED);
            while (index < part_count) {
                nli_append(normalized, &normalized_length, input, parts[index], NLI_CASE_LOWER);
                ++index;
            }
        }
        if (index != part_count) return nli_fail(out, REAPER_LOCALE_TAG_MALFORMED);
    }

    normalized[normalized_length] = '\0';
    memcpy(out->value, normalized, normalized_length + 1u);
    out->length = normalized_length;
    return REAPER_LOCALE_TAG_OK;
}

const char *reaper_locale_tag_status_name(ReaperLocaleTagStatus status)
{
    switch (status) {
    case REAPER_LOCALE_TAG_OK: return "ok";
    case REAPER_LOCALE_TAG_INVALID_ARGUMENT: return "invalid_argument";
    case REAPER_LOCALE_TAG_EMPTY: return "empty";
    case REAPER_LOCALE_TAG_TOO_LONG: return "too_long";
    case REAPER_LOCALE_TAG_MALFORMED: return "malformed";
    case REAPER_LOCALE_TAG_DUPLICATE_SUBTAG: return "duplicate_subtag";
    default: return "unknown_status";
    }
}
