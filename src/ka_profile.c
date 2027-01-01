#include "reaper/ka_profile.h"

#include <stddef.h>

#define KA_MAX_KEYWORD_BYTES 32u

typedef struct {
    const char *source;
    const char *canonical;
} KaKeywordAlias;

static const KaKeywordAlias ka_keyword_aliases[] = {
    {"нехай", "make"}, {"змінна", "vary"}, {"змінити", "change"},
    {"функція", "craft"}, {"повернути", "yield"}, {"вивести", "emit"},
    {"якщо", "when"}, {"інакше", "otherwise"}, {"кожен", "each"},
    {"у", "in"}, {"в", "in"}, {"цикл", "loop"}, {"поки", "while"},
    {"істина", "true"}, {"хиба", "false"}, {"нічого", "nothing"},
    {"і", "and"}, {"або", "or"}, {"не", "not"}, {"імпорт", "import"},
    {"експорт", "export"}, {"як", "as"}
};

static int ka_keyword_equal_bounded(const char *source, const char *expected)
{
    for (size_t index = 0u; index <= KA_MAX_KEYWORD_BYTES; ++index) {
        const unsigned char source_byte = (unsigned char)source[index];
        const unsigned char expected_byte = (unsigned char)expected[index];

        if (source_byte != expected_byte) {
            return 0;
        }
        if (source_byte == 0u) {
            return 1;
        }
    }
    return 0;
}

const char *reaper_ka_canonical_keyword(const char *source_word)
{
    if (source_word == NULL || source_word[0] == '\0') {
        return NULL;
    }

    for (size_t index = 0u;
         index < sizeof ka_keyword_aliases / sizeof ka_keyword_aliases[0];
         ++index) {
        if (ka_keyword_equal_bounded(source_word, ka_keyword_aliases[index].source)) {
            return ka_keyword_aliases[index].canonical;
        }
    }
    return NULL;
}
