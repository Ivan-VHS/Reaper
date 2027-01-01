#include "reaper/lexer.h"
#include "reaper/token_catalog.h"
#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *const keywords[] = {
    "make",
    "vary",
    "change",
    "craft",
    "yield",
    "emit",
    "when",
    "otherwise",
    "each",
    "in",
    "loop",
    "while",
    "true",
    "false",
    "nothing",
    "and",
    "or",
    "not",
    "module",
    "import",
    "as",
    "pub",
    "export",
    "fn",
    "struct",
    "enum",
    "trait",
    "impl",
    "type",
    "const",
    "let",
    "mut",
    "return",
    "if",
    "else",
    "match",
    "region",
    "raw",
    "arena",
    "signal",
    "async",
    "await",
    "test",
    "comptime",
    "requires",
    "ensures",
    "unsafe",
    "extern",
    "drop",
    "where",
    "for",
    "break",
    "continue",
    "defer",
    "пусть",
    "переменная",
    "изменить",
    "функция",
    "вернуть",
    "вывести",
    "если",
    "иначе",
    "для",
    "в",
    "цикл",
    "пока",
    "истина",
    "ложь",
    "ничего",
    "и",
    "или",
    "не",
    "импорт",
    "экспорт",
    "как",
    "модуль",
    "публичный",
    "процедура",
    "структура",
    "перечисление",
    "типаж",
    "реализация",
    "тип",
    "константа",
    "связать",
    "изменяемый",
    "возврат",
    "условие",
    "альтернатива",
    "выбор",
    "область",
    "сырой",
    "арена",
    "сигнал",
    "асинхронно",
    "ожидать",
    "тест",
    "вычислить_при_сборке",
    "требует",
    "гарантирует",
    "небезопасно",
    "внешний",
    "где",
    "уничтожить",
    "для_каждого",
    "прервать",
    "продолжить",
    "отложить",
    "объявить",
    "создать",
    "присвоить",
    "перезаписать",
    "напечатать",
    "показать",
    "когда",
    "каждый",
    "среди",
    "повторять",
    "верно",
    "неверно",
    "пусто",
    "либо",
    "подключить",
    "опубликовать",
    "под_именем",
    "пакет",
    "открытый",
    "ритуал",
    "каркас",
    "вариант",
    "контракт",
    "воплощение",
    "объявление_типа",
    "неизменная",
    "связка",
    "изменяемая",
    "вернуть_из",
    "сопоставление",
    "контур",
    "необработанный",
    "память_арены",
    "сигнальный_поток",
    "асинхронный",
    "дождаться",
    "испытание",
    "сборочно",
    "предусловие",
    "постусловие",
    "опасный",
    "внешний_модуль",
    "ограничение",
    "освободить",
    "для_каждого_элемента",
    "выйти_из_цикла",
    "следующий_элемент",
    "отложенное_действие",
    "нехай",
    "створити",
    "змінна",
    "змінити",
    "оновити",
    "функція",
    "повернути",
    "вивести",
    "якщо",
    "інакше",
    "кожен",
    "у",
    "істина",
    "хиба",
    "нічого",
    "і",
    "або",
    "імпорт",
    "імпортувати",
    "експортувати",
    "експорт",
    "як",
    "продовжити",
    "надрукувати",
    "поки",
    "публічний",
    "перелік",
    "ознака",
    "реалізація",
    "визначити",
    "змінюваний",
    "повернення",
    "умова",
    "вибір",
    "сирий",
    "очікувати",
    "обчислити_під_час_компіляції",
    "потребує",
    "гарантує",
    "небезпечний",
    "зовнішній",
    "де",
    "знищити",
    "для_кожного",
    "перервати",
    "відкласти",
    "оголосити",
    "присвоїти",
    "показати",
    "коли",
    "повторювати",
    "вірно",
    "неправда",
    "порожнеча",
    "чи",
    "під_іменем",
    "пакунок",
    "відкритий",
    "підпрограма",
    "варіант",
    "втілення",
    "оголошення_типу",
    "незмінна",
    "визначення",
    "змінювана",
    "повернути_з",
    "зіставлення",
    "необроблений",
    "аренне_сховище",
    "сигнальний_потік",
    "асинхронний",
    "дочекатися",
    "випробування",
    "під_час_збирання",
    "передумова",
    "постумова",
    "небезпечна_операція",
    "зовнішній_модуль",
    "обмеження",
    "звільнити",
    "для_кожного_елемента",
    "вийти_з_циклу",
    "наступний_елемент",
    "відкладена_дія",
    "attempt",
    "recover",
    "finally",
    "throw",
    "case",
    "попытка",
    "обработать",
    "наконец",
    "бросить",
    "случай",
    "при_условии",
    "var",
    "set",
    "print",
    "raise",
    "fail",
    "випадок",
    "за_умови",
    "спробувати",
    "обробити",
    "нарешті",
    "кинути"
};
static int is_keyword(const char *s){for(size_t i=0;i<sizeof keywords/sizeof keywords[0];++i)if(strcmp(s,keywords[i])==0)return 1;return 0;}

static int mood_word_in(const char *word, const char *const *items, size_t count)
{
    if (word == NULL) {
        return 0;
    }
    for (size_t index = 0u; index < count; ++index) {
        if (strcmp(word, items[index]) == 0) {
            return 1;
        }
    }
    return 0;
}

ReaperMoodModifierFamily reaper_mood_modifier_family(const char *word)
{
    static const char *const intensity[] = {
    "super",
    "ultra",
    "hyper",
    "mega",
    "supreme",
    "overdrive",
    "hypersonic",
    "colossal",
    "mammoth",
    "titan",
    "titanic",
    "monumental",
    "gargantuan",
    "cosmic",
    "astral",
    "celestial",
    "transcendent",
    "godlike",
    "mythic",
    "legendary",
    "epic",
    "heroic",
    "unstoppable",
    "invincible",
    "relentless",
    "ferocious",
    "furious",
    "blazing",
    "scorching",
    "volcanic",
    "seismic",
    "thunderous",
    "booming",
    "crushing",
    "heavyweight",
    "maximum",
    "maxed",
    "peak",
    "apex",
    "zenith",
    "prime",
    "sovereign",
    "alpha",
    "omega",
    "supercharged",
    "turbocharged",
    "amplified",
    "magnified",
    "high-voltage",
    "electric",
    "untamed"
    };
    static const char *const positive[] = {
    "happy",
    "joyful",
    "joyous",
    "cheerful",
    "merry",
    "jovial",
    "gleeful",
    "elated",
    "euphoric",
    "ecstatic",
    "blissful",
    "radiant",
    "sunny",
    "sunlit",
    "bright",
    "luminous",
    "beaming",
    "bubbly",
    "buoyant",
    "upbeat",
    "uplifting",
    "exuberant",
    "vibrant",
    "lively",
    "sprightly",
    "playful",
    "carefree",
    "lighthearted",
    "breezy",
    "warm",
    "golden",
    "festive",
    "celebratory",
    "jubilant",
    "triumphant",
    "hopeful",
    "optimistic",
    "grateful",
    "serene",
    "content",
    "tranquil",
    "peppy",
    "perky",
    "zesty",
    "sparkling",
    "shimmering",
    "feel-good",
    "heartwarming",
    "spirited",
    "vivacious",
    "sun-drenched"
    };
    static const char *const negative[] = {
    "sad",
    "melancholic",
    "melancholy",
    "sorrowful",
    "mournful",
    "woeful",
    "gloomy",
    "somber",
    "bleak",
    "dismal",
    "dreary",
    "forlorn",
    "desolate",
    "lonely",
    "lonesome",
    "isolated",
    "hollow",
    "empty",
    "numb",
    "heartbroken",
    "anguished",
    "grief-stricken",
    "tearful",
    "weeping",
    "wistful",
    "nostalgic",
    "regretful",
    "remorseful",
    "heavy-hearted",
    "downcast",
    "dejected",
    "despondent",
    "hopeless",
    "melancholia",
    "dirge-like",
    "elegiac",
    "lamenting",
    "plaintive",
    "bittersweet",
    "fading",
    "dim",
    "shadowed",
    "ashy",
    "cold",
    "frostbitten",
    "rain-soaked",
    "midnight",
    "brooding",
    "sullen",
    "morose",
    "tragic"
    };
    static const char *const compound[] = {"superhappy", "supersad"};

    if (mood_word_in(word, compound, sizeof compound / sizeof compound[0])) {
        return REAPER_MOOD_COMPOUND;
    }
    if (mood_word_in(word, intensity, sizeof intensity / sizeof intensity[0])) {
        return REAPER_MOOD_INTENSITY;
    }
    if (mood_word_in(word, positive, sizeof positive / sizeof positive[0])) {
        return REAPER_MOOD_POSITIVE;
    }
    if (mood_word_in(word, negative, sizeof negative / sizeof negative[0])) {
        return REAPER_MOOD_NEGATIVE;
    }
    return REAPER_MOOD_NONE;
}

/* Count UTF-8 code points, not bytes, in the public 1-based source column. */
static void advance_column(size_t *column,unsigned char byte){if((byte&0xC0u)!=0x80u)++*column;}

typedef struct { const char *alias; const char *canonical; } ReaperKeywordAlias;
static const ReaperKeywordAlias russian_aliases[] = {
    {"пусть", "make"},
    {"переменная", "vary"},
    {"изменить", "change"},
    {"функция", "craft"},
    {"вернуть", "yield"},
    {"вывести", "emit"},
    {"если", "when"},
    {"иначе", "otherwise"},
    {"для", "each"},
    {"в", "in"},
    {"цикл", "loop"},
    {"пока", "while"},
    {"истина", "true"},
    {"ложь", "false"},
    {"ничего", "nothing"},
    {"и", "and"},
    {"или", "or"},
    {"не", "not"},
    {"импорт", "import"},
    {"экспорт", "export"},
    {"как", "as"},
    {"попытка", "attempt"},
    {"обработать", "recover"},
    {"наконец", "finally"},
    {"бросить", "throw"},
    {"случай", "case"},
    {"при_условии", "if"},
    {"модуль", "module"},
    {"публичный", "pub"},
    {"процедура", "fn"},
    {"структура", "struct"},
    {"перечисление", "enum"},
    {"типаж", "trait"},
    {"реализация", "impl"},
    {"тип", "type"},
    {"константа", "const"},
    {"связать", "let"},
    {"изменяемый", "mut"},
    {"возврат", "return"},
    {"условие", "if"},
    {"альтернатива", "else"},
    {"выбор", "match"},
    {"область", "region"},
    {"сырой", "raw"},
    {"арена", "arena"},
    {"сигнал", "signal"},
    {"асинхронно", "async"},
    {"ожидать", "await"},
    {"тест", "test"},
    {"вычислить_при_сборке", "comptime"},
    {"требует", "requires"},
    {"гарантирует", "ensures"},
    {"небезопасно", "unsafe"},
    {"внешний", "extern"},
    {"где", "where"},
    {"уничтожить", "drop"},
    {"для_каждого", "for"},
    {"прервать", "break"},
    {"продолжить", "continue"},
    {"отложить", "defer"},
    {"объявить", "make"},
    {"создать", "make"},
    {"присвоить", "change"},
    {"перезаписать", "change"},
    {"напечатать", "emit"},
    {"показать", "emit"},
    {"когда", "when"},
    {"каждый", "each"},
    {"среди", "in"},
    {"повторять", "loop"},
    {"верно", "true"},
    {"неверно", "false"},
    {"пусто", "nothing"},
    {"либо", "or"},
    {"подключить", "import"},
    {"опубликовать", "export"},
    {"под_именем", "as"},
    {"пакет", "module"},
    {"открытый", "pub"},
    {"ритуал", "fn"},
    {"каркас", "struct"},
    {"вариант", "enum"},
    {"контракт", "trait"},
    {"воплощение", "impl"},
    {"объявление_типа", "type"},
    {"неизменная", "const"},
    {"связка", "let"},
    {"изменяемая", "mut"},
    {"вернуть_из", "return"},
    {"сопоставление", "match"},
    {"контур", "region"},
    {"необработанный", "raw"},
    {"память_арены", "arena"},
    {"сигнальный_поток", "signal"},
    {"асинхронный", "async"},
    {"дождаться", "await"},
    {"испытание", "test"},
    {"сборочно", "comptime"},
    {"предусловие", "requires"},
    {"постусловие", "ensures"},
    {"опасный", "unsafe"},
    {"внешний_модуль", "extern"},
    {"ограничение", "where"},
    {"освободить", "drop"},
    {"для_каждого_элемента", "for"},
    {"выйти_из_цикла", "break"},
    {"следующий_элемент", "continue"},
    {"отложенное_действие", "defer"}
};
static const ReaperKeywordAlias ukrainian_aliases[] = {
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
const char *reaper_token_canonical_text(const ReaperToken *token){
 if(!token||!token->text)return "";
 if(token->kind!=REAPER_TOK_KEYWORD)return token->text;
 for(size_t i=0;i<sizeof russian_aliases/sizeof russian_aliases[0];++i)
  if(strcmp(token->text,russian_aliases[i].alias)==0)return russian_aliases[i].canonical;
 for(size_t i=0;i<sizeof ukrainian_aliases/sizeof ukrainian_aliases[0];++i)
  if(strcmp(token->text,ukrainian_aliases[i].alias)==0)return ukrainian_aliases[i].canonical;
 return token->text;
}
static int append_token(ReaperTokenArray *o,ReaperTokenKind k,const char *s,size_t n,size_t l,size_t c,size_t start_offset,size_t end_offset){
 if(o->length==o->capacity){size_t z=o->capacity?o->capacity*2:32;if(z<o->capacity||z>SIZE_MAX/sizeof *o->items)return 0;ReaperToken *p=realloc(o->items,z*sizeof *p);if(!p)return 0;o->items=p;o->capacity=z;}
 char *v=malloc(n+1);if(!v)return 0;memcpy(v,s,n);v[n]='\0';o->items[o->length++]=(ReaperToken){k,v,l,c,start_offset,end_offset};return 1;
}
static int fail(ReaperLexError *e,size_t l,size_t c,const char *m){if(e){snprintf(e->message,sizeof e->message,"%s",m);e->line=l;e->column=c;}return 0;}
static int ident_start(unsigned char c){return isalpha(c)||c=='_'||c>=0x80;}
static int ident_more(unsigned char c){return isalnum(c)||c=='_'||c>=0x80;}
static int one_op(char c){return strchr("+-*/%<>(){}[],=:;.!?@|~&^",c)!=NULL;}
static int glyph_char(char c){return c==':'||c==';'||c=='='||c=='+';}
static int is_pair_operator(const char *p){
 static const char *const ops[]={"!=","<=",">=","//","**","??","+%","+|","->","=>","&&","||","<<",">>","&=","|=","+-","--","=+"};
 for(size_t i=0;i<sizeof ops/sizeof ops[0];++i)if(p[0]==ops[i][0]&&p[1]==ops[i][1])return 1;
 return 0;
}

static int append_token(
    ReaperTokenArray *tokens,
    ReaperTokenKind kind,
    const char *source,
    size_t text_length,
    size_t byte_start,
    size_t byte_end,
    size_t line,
    size_t column,
    int *limit_exceeded
)
{
    (void)start_offset;
    (void)end_offset;
    if (tokens->length >= REAPER_MAX_TOKENS) {
        if (limit_exceeded != NULL) {
            *limit_exceeded = 1;
        }
        return 0;
    }

    if (tokens->length == tokens->capacity) {
        size_t new_capacity = tokens->capacity == 0u
            ? 32u
            : tokens->capacity * 2u;

        if (new_capacity < tokens->capacity ||
            new_capacity > SIZE_MAX / sizeof *tokens->items) {
            return 0;
        }

        if (new_capacity > REAPER_MAX_TOKENS) {
            new_capacity = REAPER_MAX_TOKENS;
        }

        ReaperToken *new_items = realloc(
            tokens->items,
            new_capacity * sizeof *new_items
        );
        if (new_items == NULL) {
            return 0;
        }

        tokens->items = new_items;
        tokens->capacity = new_capacity;
    }

    char *text = malloc(text_length + 1u);
    if (text == NULL) {
        return 0;
    }

    if (byte_end < byte_start) {
        free(text);
        return 0;
    }

    memcpy(text, source, text_length);
    text[text_length] = '\0';

    tokens->items[tokens->length++] = (ReaperToken) {
        .kind = kind,
        .text = text,
        .line = line,
        .column = column,
        .byte_start = byte_start,
        .byte_end = byte_end
    };

    return 1;
}

static int fail(
    ReaperLexError *error,
    size_t line,
    size_t column,
    const char *message
)
{
    if (error != NULL) {
        snprintf(error->message, sizeof error->message, "%s", message);
        error->line = line;
        error->column = column;
    }

    return 0;
}

/* Reject overlong encodings, surrogate code points and values beyond U+10FFFF. */
static int validate_utf8_source(
    const unsigned char *source,
    size_t *bad_line,
    size_t *bad_column
)
{
    size_t line = 1u;
    size_t column = 1u;

    for (size_t offset = 0u; source[offset] != '\0';) {
        const unsigned char lead = source[offset];
        size_t width;

        if (lead < 0x80u) {
            width = 1u;
        } else if (lead >= 0xC2u && lead <= 0xDFu) {
            width = 2u;
        } else if (lead >= 0xE0u && lead <= 0xEFu) {
            width = 3u;
        } else if (lead >= 0xF0u && lead <= 0xF4u) {
            width = 4u;
        } else {
            goto invalid;
        }

        for (size_t index = 1u; index < width; ++index) {
            const unsigned char next = source[offset + index];

            if (next == '\0' || (next & 0xC0u) != 0x80u) {
                goto invalid;
            }

            if (index == 1u) {
                if ((lead == 0xE0u && next < 0xA0u) ||
                    (lead == 0xEDu && next > 0x9Fu) ||
                    (lead == 0xF0u && next < 0x90u) ||
                    (lead == 0xF4u && next > 0x8Fu)) {
                    goto invalid;
                }
            }
        }

        if (width == 1u && lead == '\n') {
            ++line;
            column = 1u;
        } else {
            ++column;
        }

        offset += width;
    }

    return 1;

invalid:
    if (bad_line != NULL) {
        *bad_line = line;
    }
    if (bad_column != NULL) {
        *bad_column = column;
    }

    return 0;
}

static int ident_start(unsigned char byte)
{
    return isalpha(byte) || byte == '_' || byte >= 0x80u;
}

static int ident_more(unsigned char byte)
{
    return isalnum(byte) || byte == '_' || byte >= 0x80u;
}


/* RFS recovery operators include a word suffix and must remain one token. */
static int matches_rfs_word_operator(
    const char *source,
    const char *operator_text,
    size_t operator_length
)
{
    for (size_t index = 0u; index < operator_length; ++index) {
        if (source[index] == '\0' || source[index] != operator_text[index]) {
            return 0;
        }
    }

    return source[operator_length] == '\0' ||
           !ident_more((unsigned char)source[operator_length]);
}

static int one_op(char character)
{
    return strchr("+-*/%<>(){}[],=:;.!?@|~&^", character) != NULL;
}

static int starts_structural_punctuation(char character)
{
    return strchr("()[]{},", character) != NULL;
}

static int is_pair_operator(const char *source)
{
    static const char *const operators[] = {
        ":=",
        "==",
        "!=",
        "<=",
        ">=",
        "//",
        "**",
        "++",
        "??",
        "+%",
        "+|",
        "->",
        "=>",
        "::",
        "<>",
        "~>",
        "^^",
        "&&",
        "||",
        "<<",
        ">>",
        "&=",
        "|=",
        "+-", "--", "=+"
    };
    const size_t operator_count = sizeof operators / sizeof operators[0];

    for (size_t index = 0; index < operator_count; ++index) {
        if (source[0] == operators[index][0] &&
            source[1] == operators[index][1]) {
            return 1;
        }
    }

    return 0;
}

static int reaper_lex_internal(
    const char *source,
    int expressive_v2,
    ReaperTokenArray *out,
    ReaperLexError *error
)
{
    if (source == NULL || out == NULL) {
        return fail(error, 1u, 1u, "source and output are required");
    }

    memset(out, 0, sizeof *out);
    if (error != NULL) {
        memset(error, 0, sizeof *error);
    }

    int token_limit_exceeded = 0;
    size_t source_bytes = 0u;

    while (source_bytes <= REAPER_MAX_SOURCE_BYTES &&
           source[source_bytes] != '\0') {
        ++source_bytes;
    }

    if (source_bytes > REAPER_MAX_SOURCE_BYTES) {
        return fail(
            error,
            1u,
            1u,
            "source exceeds the 16 MiB lexer input limit"
        );
    }

    size_t bad_line = 1u;
    size_t bad_column = 1u;

    if (!validate_utf8_source(
            (const unsigned char *)source,
            &bad_line,
            &bad_column)) {
        return fail(
            error,
            bad_line,
            bad_column,
            "source is not valid UTF-8"
        );
    }

    const char *cursor = source;
    size_t line = 1u;
    size_t column = 1u;

    while (*cursor != '\0') {
        const unsigned char byte = (unsigned char)*cursor;

        if (byte == ' ' || byte == '\t' || byte == '\r') {
            ++cursor;
            ++column;
            continue;
        }

        if (byte == '\n') {
            if (!append_token(
                    out,
                    REAPER_TOK_NEWLINE,
                    cursor,
                    1u,
                    (size_t)(cursor - source),
                    (size_t)(cursor - source) + 1u,
                    line,
                    column,
                    &token_limit_exceeded)) {
                goto out_of_memory;
            }

            ++cursor;
            ++line;
            column = 1u;
            continue;
        }

        if (byte == '#') {
            while (*cursor != '\0' && *cursor != '\n') {
                advance_column(&column, (unsigned char)*cursor);
                ++cursor;
            }
            continue;
        }

        if (byte == '"') {
            const char *string_start = cursor;
            const size_t string_line = line;
            const size_t string_column = column;
            char *decoded;
            size_t decoded_length = 0u;
            int closed = 0;

            ++cursor;
            ++column;

            decoded = malloc(strlen(cursor) + 1u);
            if (decoded == NULL) {
                goto out_of_memory;
            }

            while (*cursor != '\0') {
                if (*cursor == '"') {
                    ++cursor;
                    ++column;
                    closed = 1;
                    break;
                }

                if (*cursor == '\n') {
                    free(decoded);
                    reaper_tokens_free(out);
                    return fail(
                        error,
                        string_line,
                        string_column,
                        "string literal cannot span lines"
                    );
                }

                char value = *cursor++;
                advance_column(&column, (unsigned char)value);

                if (value == '\\') {
                    const char escape = *cursor;

                    if (escape == '\0') {
                        break;
                    }

                    ++cursor;
                    advance_column(&column, (unsigned char)escape);

                    switch (escape) {
                    case 'n':
                        value = '\n';
                        break;
                    case 'r':
                        value = '\r';
                        break;
                    case 't':
                        value = '\t';
                        break;
                    case '"':
                        value = '"';
                        break;
                    case '\\':
                        value = '\\';
                        break;
                    default:
                        free(decoded);
                        reaper_tokens_free(out);
                        return fail(
                            error,
                            line,
                            column - 1u,
                            "unknown string escape"
                        );
                    }
                }

                decoded[decoded_length++] = value;
            }

            if (!closed) {
                free(decoded);
                reaper_tokens_free(out);
                return fail(
                    error,
                    string_line,
                    string_column,
                    "unterminated string literal"
                );
            }

            decoded[decoded_length] = '\0';

            if (!append_token(
                    out,
                    REAPER_TOK_STRING,
                    decoded,
                    decoded_length,
                    (size_t)(string_start - source),
                    (size_t)(cursor - source),
                    string_line,
                    string_column,
                    &token_limit_exceeded)) {
                free(decoded);
                goto out_of_memory;
            }

            free(decoded);
            continue;
        }

        if (isdigit(byte)) {
            const char *number_start = cursor;
            const size_t number_column = column;

            while (isdigit((unsigned char)*cursor)) {
                ++cursor;
                ++column;
            }

            if (*cursor == '.' &&
                isdigit((unsigned char)cursor[1])) {
                ++cursor;
                ++column;

                while (isdigit((unsigned char)*cursor)) {
                    ++cursor;
                    ++column;
                }
            }

            if (!append_token(
                    out,
                    REAPER_TOK_NUMBER,
                    number_start,
                    (size_t)(cursor - number_start),
                    (size_t)(number_start - source),
                    (size_t)(cursor - source),
                    line,
                    number_column,
                    &token_limit_exceeded)) {
                goto out_of_memory;
            }

            continue;
        }

        if (ident_start(byte)) {
            const char *identifier_start = cursor;
            const size_t identifier_column = column;
            char *word;
            size_t identifier_length;
            ReaperTokenKind kind;

            while (ident_more((unsigned char)*cursor)) {
                advance_column(&column, (unsigned char)*cursor);
                ++cursor;
            }

            identifier_length = (size_t)(cursor - identifier_start);
            word = malloc(identifier_length + 1u);
            if (word == NULL) {
                goto out_of_memory;
            }

            memcpy(word, identifier_start, identifier_length);
            word[identifier_length] = '\0';

            kind = is_keyword(word)
                ? REAPER_TOK_KEYWORD
                : REAPER_TOK_IDENTIFIER;
            free(word);

            if (!append_token(
                    out,
                    kind,
                    identifier_start,
                    identifier_length,
                    (size_t)(identifier_start - source),
                    (size_t)(cursor - source),
                    line,
                    identifier_column,
                    &token_limit_exceeded)) {
                goto out_of_memory;
            }

            continue;
        }

        const size_t operator_column = column;

        /* The three-byte Obscura sigil is executable syntax, not a catalog-only glyph. */
        if (cursor[0] == '=' && cursor[1] == 36 && cursor[2] == '=') {
            if (!append_token(
                    out, REAPER_TOK_OPERATOR, cursor, 3u,
                    (size_t)(cursor - source), (size_t)(cursor - source) + 3u,
                    line, operator_column,
                    (size_t)(cursor - source), (size_t)(cursor - source) + 3u,
                    &token_limit_exceeded)) {
                goto out_of_memory;
            }
            cursor += 3;
            column += 3u;
            continue;
        }

        if (cursor[0] != '\\0' && cursor[1] != '\\0' && cursor[2] != '\\0') {
            const char candidate[] = { cursor[0], cursor[1], cursor[2], '\\0' };
            if (!starts_structural_punctuation(cursor[0]) &&
                reaper_token_catalog_lookup(candidate) != NULL) {
                if (!append_token(
                        out, REAPER_TOK_CATALOG_OPERATOR, cursor, 3u,
                        (size_t)(cursor - source), (size_t)(cursor - source) + 3u,
                        line, operator_column,
                        (size_t)(cursor - source), (size_t)(cursor - source) + 3u,
                        &token_limit_exceeded)) {
                    goto out_of_memory;
                }
                cursor += 3;
                column += 3u;
                continue;
            }
        }
        if (matches_rfs_word_operator(cursor, "<-root", 6u) ||
            matches_rfs_word_operator(cursor, "^core", 5u)) {
            const size_t operator_length = cursor[0] == '<' ? 6u : 5u;

            if (!append_token(
                    out,
                    REAPER_TOK_OPERATOR,
                    cursor,
                    operator_length,
                    line,
                    operator_column,
                    &token_limit_exceeded)) {
                goto out_of_memory;
            }

            cursor += operator_length;
            column += operator_length;
            continue;
        }

        if (cursor[1] != '\0' && is_pair_operator(cursor)) {
            if (!append_token(
                    out,
                    REAPER_TOK_OPERATOR,
                    cursor,
                    2u,
                    (size_t)(cursor - source),
                    (size_t)(cursor - source) + 2u,
                    line,
                    operator_column,
                    (size_t)(cursor - source),
                    (size_t)(cursor - source) + 2u,
                    &token_limit_exceeded)) {
                goto out_of_memory;
            }

            cursor += 2;
            column += 2u;
            continue;
        }

        if (one_op((char)byte)) {
            const ReaperTokenKind kind =
                strchr("(){}[],;.", (char)byte) != NULL
                    ? REAPER_TOK_PUNCTUATION
                    : REAPER_TOK_OPERATOR;

            if (!append_token(
                    out,
                    kind,
                    cursor,
                    1u,
                    (size_t)(cursor - source),
                    (size_t)(cursor - source) + 1u,
                    line,
                    operator_column,
                    (size_t)(cursor - source),
                    (size_t)(cursor - source) + 1u,
                    &token_limit_exceeded)) {
                goto out_of_memory;
            }

            ++cursor;
            ++column;
            continue;
        }

        reaper_tokens_free(out);
        return fail(error, line, column, "unexpected character");
    }

    if (!append_token(
            out,
            REAPER_TOK_EOF,
            "",
            0u,
            source_bytes,
            source_bytes,
            line,
            column,
            source_bytes,
            source_bytes,
            &token_limit_exceeded)) {
        goto out_of_memory;
    }

    return 1;

out_of_memory:
    reaper_tokens_free(out);

    if (token_limit_exceeded) {
        return fail(
            error,
            line,
            column,
            "token count exceeds the 262144-token limit"
        );
    }

    return fail(
        error,
        line,
        column,
        "out of memory while tokenizing source"
    );
}

void reaper_tokens_free(ReaperTokenArray *tokens)
{
    if (tokens == NULL) {
        return;
    }

    for (size_t index = 0; index < tokens->length; ++index) {
        free(tokens->items[index].text);
    }

    free(tokens->items);
    memset(tokens, 0, sizeof *tokens);
}

const char *reaper_token_kind_name(ReaperTokenKind kind)
{
    switch (kind) {
    case REAPER_TOK_EOF:
        return "EOF";
    case REAPER_TOK_NEWLINE:
        return "NEWLINE";
    case REAPER_TOK_IDENTIFIER:
        return "IDENT";
    case REAPER_TOK_KEYWORD:
        return "KEYWORD";
    case REAPER_TOK_NUMBER:
        return "NUMBER";
    case REAPER_TOK_STRING:
        return "STRING";
    case REAPER_TOK_OPERATOR:
        return "OPERATOR";
    case REAPER_TOK_CATALOG_OPERATOR:
        return "CATALOG_OPERATOR";
    case REAPER_TOK_PUNCTUATION:
        return "PUNCTUATION";
    default:
        return "UNKNOWN";
    }
}
void reaper_tokens_free(ReaperTokenArray *t){if(!t)return;for(size_t i=0;i<t->length;++i)free(t->items[i].text);free(t->items);memset(t,0,sizeof *t);}
const char *reaper_token_kind_name(ReaperTokenKind k){switch(k){case REAPER_TOK_EOF:return "EOF";case REAPER_TOK_NEWLINE:return "NEWLINE";case REAPER_TOK_IDENTIFIER:return "IDENT";case REAPER_TOK_KEYWORD:return "KEYWORD";case REAPER_TOK_NUMBER:return "NUMBER";case REAPER_TOK_STRING:return "STRING";case REAPER_TOK_OPERATOR:return "OPERATOR";case REAPER_TOK_CATALOG_OPERATOR:return "CATALOG_OPERATOR";case REAPER_TOK_PUNCTUATION:return "PUNCTUATION";default:return "UNKNOWN";}}
 && cursor[2] == '=') {
            if (!append_token(
                    out, REAPER_TOK_OPERATOR, cursor, 3u,
                    (size_t)(cursor - source), (size_t)(cursor - source) + 3u,
                    line, operator_column,
                    (size_t)(cursor - source), (size_t)(cursor - source) + 3u,
                    &token_limit_exceeded)) {
                goto out_of_memory;
            }
            cursor += 3;
            column += 3u;
            continue;
        }

        if (cursor[0] != '\0' &&
            cursor[1] != '\0' &&
            cursor[2] != '\0') {
            const char candidate[] = {
                cursor[0],
                cursor[1],
                cursor[2],
                '\0'
            };

            if (!starts_structural_punctuation(cursor[0]) &&
                reaper_token_catalog_lookup(candidate) != NULL) {
                if (!append_token(
                        out,
                        REAPER_TOK_CATALOG_OPERATOR,
                        cursor,
                        3u,
                        (size_t)(cursor - source),
                        (size_t)(cursor - source) + 3u,
                        line,
                        operator_column,
                        &token_limit_exceeded)) {
                    goto out_of_memory;
                }

                cursor += 3;
                column += 3u;
                continue;
            }
        }

        if (matches_rfs_word_operator(cursor, "<-root", 6u) ||
            matches_rfs_word_operator(cursor, "^core", 5u)) {
            const size_t operator_length = cursor[0] == '<' ? 6u : 5u;

            if (!append_token(
                    out,
                    REAPER_TOK_OPERATOR,
                    cursor,
                    operator_length,
                    (size_t)(cursor - source),
                    (size_t)(cursor - source) + operator_length,
                    line,
                    operator_column,
                    (size_t)(cursor - source),
                    (size_t)(cursor - source) + operator_length,
                    &token_limit_exceeded)) {
                goto out_of_memory;
            }

            cursor += operator_length;
            column += operator_length;
            continue;
        }

        if (cursor[1] != '\0' && is_pair_operator(cursor)) {
            if (!append_token(
                    out,
                    REAPER_TOK_OPERATOR,
                    cursor,
                    2u,
                    (size_t)(cursor - source),
                    (size_t)(cursor - source) + 2u,
                    line,
                    operator_column,
                    &token_limit_exceeded)) {
                goto out_of_memory;
            }

            cursor += 2;
            column += 2u;
            continue;
        }

        if (one_op((char)byte)) {
            const ReaperTokenKind kind =
                strchr("(){}[],;.", (char)byte) != NULL
                    ? REAPER_TOK_PUNCTUATION
                    : REAPER_TOK_OPERATOR;

            if (!append_token(
                    out,
                    kind,
                    cursor,
                    1u,
                    (size_t)(cursor - source),
                    (size_t)(cursor - source) + 1u,
                    line,
                    operator_column,
                    &token_limit_exceeded)) {
                goto out_of_memory;
            }

            ++cursor;
            ++column;
            continue;
        }

        reaper_tokens_free(out);
        return fail(error, line, column, "unexpected character");
    }

    if (!append_token(
            out,
            REAPER_TOK_EOF,
            "",
            0u,
            source_bytes,
            source_bytes,
            line,
            column,
            &token_limit_exceeded)) {
        goto out_of_memory;
    }

    return 1;

out_of_memory:
    reaper_tokens_free(out);

    if (token_limit_exceeded) {
        return fail(
            error,
            line,
            column,
            "token count exceeds the 262144-token limit"
        );
    }

    return fail(
        error,
        line,
        column,
        "out of memory while tokenizing source"
    );
}

int reaper_lex(
    const char *source,
    ReaperTokenArray *out,
    ReaperLexError *error
)
{
    return reaper_lex_internal(source, 0, out, error);
}

int reaper_lex_expressive_v2(
    const char *source,
    ReaperTokenArray *out,
    ReaperLexError *error
)
{
    return reaper_lex_internal(source, 1, out, error);
}

void reaper_tokens_free(ReaperTokenArray *tokens)
{
    if (tokens == NULL) {
        return;
    }

    for (size_t index = 0; index < tokens->length; ++index) {
        free(tokens->items[index].text);
    }

    free(tokens->items);
    memset(tokens, 0, sizeof *tokens);
}

const char *reaper_token_kind_name(ReaperTokenKind kind)
{
    switch (kind) {
    case REAPER_TOK_EOF:
        return "EOF";
    case REAPER_TOK_NEWLINE:
        return "NEWLINE";
    case REAPER_TOK_IDENTIFIER:
        return "IDENT";
    case REAPER_TOK_KEYWORD:
        return "KEYWORD";
    case REAPER_TOK_NUMBER:
        return "NUMBER";
    case REAPER_TOK_STRING:
        return "STRING";
    case REAPER_TOK_OPERATOR:
        return "OPERATOR";
    case REAPER_TOK_CATALOG_OPERATOR:
        return "CATALOG_OPERATOR";
    case REAPER_TOK_PUNCTUATION:
        return "PUNCTUATION";
    default:
        return "UNKNOWN";
    }
}

