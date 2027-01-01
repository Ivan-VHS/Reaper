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
    {"змінна", "vary"},
    {"змінити", "change"},
    {"функція", "craft"},
    {"повернути", "yield"},
    {"вивести", "emit"},
    {"якщо", "when"},
    {"інакше", "otherwise"},
    {"для", "each"},
    {"у", "in"},
    {"цикл", "loop"},
    {"поки", "while"},
    {"істина", "true"},
    {"хиба", "false"},
    {"нічого", "nothing"},
    {"і", "and"},
    {"або", "or"},
    {"не", "not"},
    {"імпорт", "import"},
    {"експорт", "export"},
    {"як", "as"},
    {"модуль", "module"},
    {"публічний", "pub"},
    {"процедура", "fn"},
    {"структура", "struct"},
    {"перелік", "enum"},
    {"ознака", "trait"},
    {"реалізація", "impl"},
    {"тип", "type"},
    {"константа", "const"},
    {"визначити", "let"},
    {"змінюваний", "mut"},
    {"повернення", "return"},
    {"умова", "if"},
    {"альтернатива", "else"},
    {"вибір", "match"},
    {"область", "region"},
    {"сирий", "raw"},
    {"арена", "arena"},
    {"сигнал", "signal"},
    {"асинхронно", "async"},
    {"очікувати", "await"},
    {"тест", "test"},
    {"обчислити_під_час_компіляції", "comptime"},
    {"потребує", "requires"},
    {"гарантує", "ensures"},
    {"небезпечний", "unsafe"},
    {"зовнішній", "extern"},
    {"де", "where"},
    {"знищити", "drop"},
    {"для_кожного", "for"},
    {"перервати", "break"},
    {"продовжити", "continue"},
    {"відкласти", "defer"},
    {"оголосити", "make"},
    {"створити", "make"},
    {"присвоїти", "change"},
    {"оновити", "change"},
    {"надрукувати", "emit"},
    {"показати", "emit"},
    {"коли", "when"},
    {"кожен", "each"},
    {"в", "in"},
    {"повторювати", "loop"},
    {"вірно", "true"},
    {"неправда", "false"},
    {"порожнеча", "nothing"},
    {"чи", "or"},
    {"імпортувати", "import"},
    {"експортувати", "export"},
    {"під_іменем", "as"},
    {"пакунок", "module"},
    {"відкритий", "pub"},
    {"підпрограма", "fn"},
    {"каркас", "struct"},
    {"варіант", "enum"},
    {"контракт", "trait"},
    {"втілення", "impl"},
    {"оголошення_типу", "type"},
    {"незмінна", "const"},
    {"визначення", "let"},
    {"змінювана", "mut"},
    {"повернути_з", "return"},
    {"зіставлення", "match"},
    {"контур", "region"},
    {"необроблений", "raw"},
    {"аренне_сховище", "arena"},
    {"сигнальний_потік", "signal"},
    {"асинхронний", "async"},
    {"дочекатися", "await"},
    {"випробування", "test"},
    {"під_час_збирання", "comptime"},
    {"передумова", "requires"},
    {"постумова", "ensures"},
    {"небезпечна_операція", "unsafe"},
    {"зовнішній_модуль", "extern"},
    {"обмеження", "where"},
    {"звільнити", "drop"},
    {"для_кожного_елемента", "for"},
    {"вийти_з_циклу", "break"},
    {"наступний_елемент", "continue"},
    {"відкладена_дія", "defer"},
    {"спробувати", "attempt"},
    {"обробити", "recover"},
    {"нарешті", "finally"},
    {"кинути", "throw"},
    {"випадок", "case"},
    {"за_умови", "if"},
};

static void checks_strict_profile_routing(void)
{
    struct ProfileCase { const char *extension; const char *source; ReaperTokenKind kind; const char *canonical; };
    static const struct ProfileCase cases[] = {
        {".most", "объявить value := 1", REAPER_TOK_KEYWORD, "make"},
        {".ka", "нехай value := 1", REAPER_TOK_KEYWORD, "make"},
        {".most", "нехай value := 1", REAPER_TOK_IDENTIFIER, "нехай"},
        {".ka", "объявить value := 1", REAPER_TOK_IDENTIFIER, "объявить"}
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        ReaperTokenArray tokens = {0};
        ReaperLexError error = {{0}, 0u, 0u};
        assert(reaper_lex_for_extension(cases[i].source, cases[i].extension, &tokens, &error));
        assert(tokens.length >= 2u && tokens.items[0].kind == cases[i].kind);
        assert(strcmp(reaper_token_canonical_text(&tokens.items[0]), cases[i].canonical) == 0);
        reaper_tokens_free(&tokens);
    }
    ReaperTokenArray tokens = {0};
    ReaperLexError error = {{0}, 0u, 0u};
    assert(!reaper_lex_for_extension("make x := 1", ".unknown", &tokens, &error));
    assert(strcmp(error.message, "unsupported source extension") == 0);
}

static void checks_unicode_identifier_categories(void)
{
    static const struct {
        const char *extension;
        const char *source;
        int expected_success;
    } cases[] = {
        {".most", "\xD0\xB5\xCC\x81name := 1", 1},
        {".ka", "\xD0\xB5\xCC\x81name := 1", 1},
        {".most", "\xF0\x9F\x98\x80name := 1", 0},
        {".ka", "\xCC\x81name := 1", 0},
        {".ka", "\xD0\xB6\xE2\x98\x85name := 1", 0}
    };

    for (size_t index = 0u; index < sizeof cases / sizeof cases[0]; ++index) {
        ReaperTokenArray tokens = {0};
        ReaperLexError error = {{0}, 0u, 0u};
        const int result = reaper_lex_for_extension(
            cases[index].source, cases[index].extension, &tokens, &error
        );
        assert((result != 0) == (cases[index].expected_success != 0));
        if (result) {
            assert(tokens.length >= 2u);
            assert(tokens.items[0].kind == REAPER_TOK_IDENTIFIER);
        } else {
            assert(error.message[0] != '\0');
        }
        reaper_tokens_free(&tokens);
    }
}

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
    checks_strict_profile_routing();
    checks_unicode_identifier_categories();
    printf("native KA Ukrainian aliases: %zu cases and profile routing passed\n", sizeof cases / sizeof cases[0]);
    return 0;
}
