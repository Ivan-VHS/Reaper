"""Optional Pygments lexer and terminal style for the Reaper language."""

from pygments.lexer import RegexLexer, bygroups, words
from pygments.style import Style
from pygments.token import Comment, Error, Keyword, Name, Number, Operator, Punctuation, String, Text, Whitespace


CORE_KEYWORDS = (
    "make", "vary", "change", "craft", "yield", "emit", "when", "otherwise",
    "each", "in", "loop", "while", "and", "or", "not", "import", "export", "as",
    "пусть", "переменная", "изменить", "функция", "вернуть", "вывести", "если",
    "иначе", "для", "в", "цикл", "пока", "истина", "ложь", "ничего", "и", "или",
    "не", "импорт", "экспорт", "как",
)
RESERVED_KEYWORDS = (
    "module", "pub", "fn", "struct", "enum", "trait", "impl", "type", "const", "let",
    "mut", "return", "if", "else", "match", "region", "raw", "arena", "signal", "async",
    "await", "test", "comptime", "requires", "ensures", "unsafe", "extern", "drop", "where",
    "for", "break", "continue", "defer", "модуль", "публичный", "процедура",
    "структура", "перечисление", "типаж", "реализация", "тип", "константа",
    "связать", "изменяемый", "возврат", "условие", "альтернатива", "выбор",
    "область", "сырой", "арена", "сигнал", "асинхронно", "ожидать", "тест",
    "вычислить_при_сборке", "требует", "гарантирует", "небезопасно", "внешний",
    "где", "уничтожить", "для_каждого", "прервать", "продолжить", "отложить",
)
BUILTINS = (
    "text", "number", "length", "range", "map", "keep", "fold", "sum", "min", "max",
    "sort", "reverse", "unique", "join", "split", "maza_status", "maza_links",
    "maza_refresh", "maza_detach",
)


class ReaperGhostCableLexer(RegexLexer):
    name = "Reaper"
    aliases = ["reaper", "rpr"]
    filenames = ["*.rpr"]
    mimetypes = ["text/x-reaper"]
    flags = 0
    tokens = {
        "root": [
            (r"\s+", Whitespace),
            (r"#[^\n]*", Comment.Single),
            (r'"(?:\\[nrt"\\]|[^"\\\n])*"', String.Double),
            (words(("true", "false", "nothing"), suffix=r"\b"), Keyword.Constant),
            (words(CORE_KEYWORDS, suffix=r"\b"), Keyword),
            (words(RESERVED_KEYWORDS, suffix=r"\b"), Keyword.Reserved),
            (words(BUILTINS, suffix=r"\b"), Name.Builtin),
            (r"\b(?:i8|i16|i32|i64|u8|u16|u32|u64|f32|f64|bool|string|unit|option|result)\b", Keyword.Type),
            (r"\b(craft|функция)(\s+)([^\W\d]\w*)", bygroups(Keyword.Declaration, Whitespace, Name.Function)),
            (r"[0-9]+(?:\.[0-9]+)?", Number),
            (r"[^\W\d]\w*(?=\s*\()", Name.Function),
            (r"(?::=|::|==|!=|<=|>=|//|\*\*|\+\+|\.\.|->|\|>|[+*\/%<>=!-])", Operator),
            (r"[(){}\[\],;]", Punctuation),
            (r"[^\W\d]\w*", Name),
            (r".", Text),
        ]
    }


class ReaperGhostCableStyle(Style):
    name = "reaper-ghost-cable"
    background_color = "#0B1015"
    default_style = "#D5DCE2"
    styles = {
        Comment: "#71818F italic",
        Keyword: "#57B9FF bold",
        Keyword.Reserved: "#C47B55 italic",
        Keyword.Constant: "#83C8D7 bold",
        Keyword.Type: "#91B8C9",
        Keyword.Declaration: "#57B9FF bold",
        Name: "#D5DCE2",
        Name.Function: "#E4A56D",
        Name.Builtin: "#E4A56D",
        Number: "#E2AE5C",
        Operator: "#C96D64",
        Punctuation: "#9AA8B3",
        String: "#92A76C",
        Error: "#FF8C80 underline",
    }
