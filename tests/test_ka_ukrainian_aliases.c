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
    {"сполучити", "let"},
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
    {"сполучення", "let"},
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

    printf("native KA Ukrainian aliases: %zu cases passed\n",
           sizeof cases / sizeof cases[0]);
    return 0;
}
