#include "reaper/ka_profile.h"
#include "reaper/lexer.h"

#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

typedef struct { const char *source; const char *canonical; } AliasCase;

static void test_all_ka_core_aliases(void)
{
    static const AliasCase cases[] = {
        {"нехай", "make"}, {"змінна", "vary"}, {"змінити", "change"},
        {"функція", "craft"}, {"повернути", "yield"}, {"вивести", "emit"},
        {"якщо", "when"}, {"інакше", "otherwise"}, {"кожен", "each"},
        {"у", "in"}, {"в", "in"}, {"цикл", "loop"}, {"поки", "while"},
        {"істина", "true"}, {"хиба", "false"}, {"нічого", "nothing"},
        {"і", "and"}, {"або", "or"}, {"не", "not"}, {"імпорт", "import"},
        {"експорт", "export"}, {"як", "as"}
    };
    for (size_t index = 0u; index < sizeof cases / sizeof cases[0]; ++index) {
        const char *canonical = reaper_ka_canonical_keyword(cases[index].source);
        assert(canonical != NULL);
        assert(strcmp(canonical, cases[index].canonical) == 0);
    }
}

static void test_ka_aliases_are_exact_and_not_global_lexer_keywords(void)
{
    ReaperTokenArray tokens = {0};
    ReaperLexError error = {{0}, 0u, 0u};
    assert(reaper_lex("і у нехай", &tokens, &error));
    assert(tokens.length >= 4u);
    assert(tokens.items[0].kind == REAPER_TOK_IDENTIFIER);
    assert(tokens.items[1].kind == REAPER_TOK_IDENTIFIER);
    assert(tokens.items[2].kind == REAPER_TOK_IDENTIFIER);
    assert(strcmp(reaper_ka_canonical_keyword(tokens.items[0].text), "and") == 0);
    assert(strcmp(reaper_ka_canonical_keyword(tokens.items[1].text), "in") == 0);
    assert(strcmp(reaper_ka_canonical_keyword(tokens.items[2].text), "make") == 0);
    assert(reaper_ka_canonical_keyword("змінні") == NULL);
    assert(reaper_ka_canonical_keyword("функції") == NULL);
    reaper_tokens_free(&tokens);
}

static void test_invalid_inputs_are_rejected_without_allocation(void)
{
    assert(reaper_ka_canonical_keyword(NULL) == NULL);
    assert(reaper_ka_canonical_keyword("") == NULL);
    assert(reaper_ka_canonical_keyword("ordinary_identifier") == NULL);
    assert(reaper_ka_canonical_keyword("нехай_і_ще_багато_символів") == NULL);
    assert(reaper_ka_canonical_keyword("функціяя") == NULL);
}

int main(void)
{
    test_all_ka_core_aliases();
    test_ka_aliases_are_exact_and_not_global_lexer_keywords();
    test_invalid_inputs_are_rejected_without_allocation();
    puts("Перевірки профілю KA: пройдено 3 групи");
    return 0;
}
