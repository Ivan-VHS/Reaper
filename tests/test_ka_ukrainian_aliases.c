#include "reaper/lexer.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    const char *ukrainian;
    const char *canonical;
} UkrainianAliasCase;

static const UkrainianAliasCase cases[] = {
    {"нехай", "make"},
    {"створити", "make"},
    {"змінна", "vary"},
    {"змінити", "change"},
    {"оновити", "change"},
    {"функція", "craft"},
    {"повернути", "yield"},
    {"вивести", "emit"},
    {"надрукувати", "emit"},
    {"якщо", "when"},
    {"інакше", "otherwise"},
    {"кожен", "each"},
    {"для", "each"},
    {"у", "in"},
    {"в", "in"},
    {"цикл", "loop"},
    {"поки", "while"},
    {"істина", "true"},
    {"хиба", "false"},
    {"нічого", "nothing"},
    {"і", "and"},
    {"або", "or"},
    {"не", "not"},
    {"імпорт", "import"},
    {"імпортувати", "import"},
    {"експорт", "export"},
    {"експортувати", "export"},
    {"як", "as"},
    {"продовжити", "continue"}
};

int main(void)
{
    for (size_t index = 0; index < sizeof cases / sizeof cases[0]; ++index) {
        ReaperTokenArray tokens = {0};
        ReaperLexError error = {{0}, 0u, 0u};
        assert(reaper_lex(cases[index].ukrainian, &tokens, &error));
        assert(tokens.length == 2u);
        assert(tokens.items[0].kind == REAPER_TOK_KEYWORD);
        assert(strcmp(tokens.items[0].text, cases[index].ukrainian) == 0);
        assert(strcmp(reaper_token_canonical_text(&tokens.items[0]), cases[index].canonical) == 0);
        assert(tokens.items[1].kind == REAPER_TOK_EOF);
        reaper_tokens_free(&tokens);
    }
    {
        ReaperTokenArray tokens = {0};
        ReaperLexError error = {{0}, 0u, 0u};
        assert(reaper_lex("нехай сума := 9", &tokens, &error));
        assert(tokens.length >= 3u);
        assert(tokens.items[0].kind == REAPER_TOK_KEYWORD);
        assert(tokens.items[1].kind == REAPER_TOK_IDENTIFIER);
        assert(strcmp(tokens.items[1].text, "сума") == 0);
        reaper_tokens_free(&tokens);
    }
    printf("native KA Ukrainian aliases: %zu cases passed\n", sizeof cases / sizeof cases[0]);
    return 0;
}
