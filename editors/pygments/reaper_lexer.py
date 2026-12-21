"""Pygments lexer and Ghost Cable terminal style for Reaper source."""
from pygments.lexer import RegexLexer, bygroups, words
from pygments.style import Style
from pygments.token import Comment, Error, Keyword, Name, Number, Operator, Punctuation, String, Text, Whitespace

DECLARATIONS = ("make","vary","change","craft","пусть","переменная","изменить","функция")
CONTROL = ("yield","emit","when","otherwise","each","in","loop","while","and","or","not","вернуть","вывести","если","иначе","для","в","цикл","пока","и","или","не")
IMPORTS = ("import","export","as","импорт","экспорт","как")
RESERVED = ("module","pub","fn","struct","enum","trait","impl","type","const","let","mut","return","if","else","match","region","raw","arena","signal","async","await","test","comptime","requires","ensures","unsafe","extern","drop","where","for","break","continue","defer","модуль","публичный","процедура","структура","перечисление","типаж","реализация","тип","константа","связать","изменяемый","возврат","условие","альтернатива","выбор","область","сырой","арена","сигнал","асинхронно","ожидать","тест","вычислить_при_сборке","требует","гарантирует","небезопасно","внешний","где","уничтожить","для_каждого","прервать","продолжить","отложить")
BUILTINS = ("text","number","length","range","map","keep","fold","sum","min","max","sort","reverse","unique","join","split","maza_status","maza_links","maza_refresh","maza_detach")
CONSTANTS = ("true","false","nothing","истина","ложь","ничего")
TYPES = ("i8","i16","i32","i64","u8","u16","u32","u64","f32","f64","bool","string","unit","option","result")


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
            (words(CONSTANTS, suffix=r"\b"), Keyword.Constant),
            (r"\b(craft|функция)(\s+)([^\W\d]\w*)", bygroups(Keyword.Declaration, Whitespace, Name.Function)),
            (words(DECLARATIONS, suffix=r"\b"), Keyword.Declaration),
            (words(CONTROL, suffix=r"\b"), Keyword.Control),
            (words(IMPORTS, suffix=r"\b"), Keyword.Namespace),
            (words(RESERVED, suffix=r"\b"), Keyword.Reserved),
            (words(TYPES, suffix=r"\b"), Keyword.Type),
            (words(BUILTINS, suffix=r"\b"), Name.Builtin),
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
    background_color = "#080E14"
    default_style = "#E1E8ED"
    styles = {
        Comment: "#91A0AA italic",
        Keyword: "#73C2F0 bold",
        Keyword.Declaration: "#73C2F0 bold",
        Keyword.Control: "#E17A70 bold",
        Keyword.Namespace: "#D5B477",
        Keyword.Reserved: "#BD927E italic",
        Keyword.Constant: "#91D4C3 bold",
        Keyword.Type: "#9DD7E7",
        Name: "#E1E8ED",
        Name.Function: "#E4B17B",
        Name.Builtin: "#E7C77C",
        Number: "#F0BD72",
        Operator: "#D98C8A",
        Punctuation: "#B1BEC7",
        String: "#AFC58A",
        Error: "#FF9C94 underline",
    }
