"""Pygments lexer and MORA terminal styles for Reaper source."""
from pygments.lexer import RegexLexer, bygroups, words
from pygments.style import Style
from pygments.token import (
    Comment, Error, Keyword, Name, Number, Operator, Punctuation,
    String, Text, Whitespace,
)

DECLARATIONS = (
    "make", "vary", "change", "craft", "пусть", "переменная",
    "изменить", "функция",
)
CONTROL = (
    "yield", "emit", "when", "otherwise", "each", "in", "loop",
    "while", "and", "or", "not", "вернуть", "вывести", "если",
    "иначе", "для", "в", "цикл", "пока", "и", "или", "не",
)
IMPORTS = ("import", "export", "as", "импорт", "экспорт", "как")
RESERVED = (
    "module", "pub", "fn", "struct", "enum", "trait", "impl", "type",
    "const", "let", "mut", "return", "if", "else", "match", "region",
    "raw", "arena", "signal", "async", "await", "test", "comptime",
    "requires", "ensures", "unsafe", "extern", "drop", "where", "for",
    "break", "continue", "defer", "модуль", "публичный", "процедура",
    "структура", "перечисление", "типаж", "реализация", "тип",
    "константа", "связать", "изменяемый", "возврат", "условие",
    "альтернатива", "выбор", "область", "сырой", "арена", "сигнал",
    "асинхронно", "ожидать", "тест", "вычислить_при_сборке",
    "требует", "гарантирует", "небезопасно", "внешний", "где",
    "уничтожить", "для_каждого", "прервать", "продолжить", "отложить",
    "попытка", "обработать", "наконец", "бросить",
)
BUILTINS = (
    "text", "number", "length", "range", "map", "keep", "fold", "sum",
    "min", "max", "sort", "reverse", "unique", "join", "split",
    "maza_status", "maza_links", "maza_refresh", "maza_detach",
)
CONSTANTS = ("true", "false", "nothing", "истина", "ложь", "ничего")
TYPES = (
    "i8", "i16", "i32", "i64", "u8", "u16", "u32", "u64",
    "f32", "f64", "bool", "string", "unit", "option", "result",
)


class ReaperMoraLexer(RegexLexer):
    """Tokenize the implemented Reaper surface and keep reserved words distinct."""

    name = "Reaper"
    aliases = ["reaper", "rpr"]
    filenames = ["*.rpr", "*.most"]
    mimetypes = ["text/x-reaper"]
    flags = 0
    tokens = {
        "root": [
            (r"\s+", Whitespace),
            (r"\#[^\n]*", Comment.Single),
            (r'"', String.Double, "string"),
            (words(CONSTANTS, suffix=r"\b"), Keyword.Constant),
            (r"\b(craft|функция)(\s+)([^\W\d]\w*)", bygroups(
                Keyword.Declaration, Whitespace, Name.Function
            )),
            (words(DECLARATIONS, suffix=r"\b"), Keyword.Declaration),
            (words(CONTROL, suffix=r"\b"), Keyword.Control),
            (words(IMPORTS, suffix=r"\b"), Keyword.Namespace),
            (words(RESERVED, suffix=r"\b"), Keyword.Reserved),
            (words(TYPES, suffix=r"\b"), Keyword.Type),
            (words(BUILTINS, suffix=r"\b"), Name.Builtin),
            (r"[0-9]+(?:\.[0-9]+)?", Number),
            (r"[^\W\d]\w*(?=\s*\()", Name.Function),
            (r"::", Operator.Word),
            (r"(?::=|==|!=|<=|>=|//|\*\*|\+\+|\.\.|->|\|>|[+*/%<>=!-])", Operator),
            (r"[(){}\[\],;.]", Punctuation),
            (r"[^\W\d]\w*", Name),
            (r".", Text),
        ],
        "string": [
            (r'\\[nrt"\\]', String.Escape),
            (r"\\.", Error),
            (r'[^"\\\n]+', String),
            (r'"', String.Double, "#pop"),
            (r"\\", Error),
            (r"\n", Error),
        ],
    }


class ReaperMoraDarkStyle(Style):
    name = "reaper-mora-dark"
    background_color = "#101010"
    default_style = "#F2F2F2"
    styles = {
        Comment: "#A4ADB5 italic",
        Keyword.Declaration: "#79B8FF bold",
        Keyword.Control: "#FF8A80 bold",
        Keyword.Namespace: "#E8C477",
        Keyword.Reserved: "#B88B78 italic",
        Keyword.Constant: "#84DCC6 bold",
        Keyword.Type: "#8ED7E8",
        Name: "#F2F2F2",
        Name.Function: "#E6AE78",
        Name.Builtin: "#FFD36E",
        Number: "#F4BD73",
        Operator: "#E18A9A",
        Operator.Word: "#73BCE0 bold",
        Punctuation: "#B5BEC7",
        String: "#A9C981",
        String.Escape: "#D9A5ED bold",
        Error: "#FF7777 underline",
    }


class ReaperMoraLightStyle(Style):
    name = "reaper-mora-light"
    background_color = "#FFFFFF"
    default_style = "#17212B"
    styles = {
        Comment: "#596A73 italic",
        Keyword.Declaration: "#155D9B bold",
        Keyword.Control: "#9A3449 bold",
        Keyword.Namespace: "#795A17",
        Keyword.Reserved: "#76564B italic",
        Keyword.Constant: "#17695B bold",
        Keyword.Type: "#126477",
        Name: "#17212B",
        Name.Function: "#894A1B",
        Name.Builtin: "#75520C",
        Number: "#875015",
        Operator: "#923B58",
        Operator.Word: "#1D5D89 bold",
        Punctuation: "#52606A",
        String: "#496C2B",
        String.Escape: "#744F8C bold",
        Error: "#B42332 underline",
    }
