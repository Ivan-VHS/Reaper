#include "reaper/ka_profile.h"

#include <stddef.h>

#define KA_MAX_KEYWORD_BYTES 64u

typedef struct {
    const char *source;
    const char *canonical;
} KaKeywordAlias;

static const KaKeywordAlias ka_keyword_aliases[] = {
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
    {"спробувати", "attempt"},
    {"обробити", "recover"},
    {"нарешті", "finally"},
    {"кинути", "throw"},
    {"випадок", "case"},
    {"за_умови", "if"},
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
    {"відкладена_дія", "defer"}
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
