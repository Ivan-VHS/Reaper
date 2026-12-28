/* Reaper Spectrum Monarch grammar and theme registration for Monaco Editor. */
export type MonacoLike = typeof import("monaco-editor");

export function registerReaper(monaco: MonacoLike): void {
  monaco.languages.register({
    id: "reaper",
    extensions: [".rpr", ".most"],
    aliases: ["Reaper", "reaper", "RPR", "MOST"]
  });

  monaco.languages.setMonarchTokensProvider("reaper", {
    defaultToken: "identifier",
    tokenPostfix: ".reaper",
    keywords: [
      "make", "vary", "change", "craft", "reg", "scenario", "yield", "emit",
      "when", "otherwise", "each", "in", "loop", "while", "continue", "and",
      "or", "not", "import", "export", "as", "attempt", "recover", "finally",
      "throw", "raise", "fail", "match", "case",
      "пусть", "переменная", "изменить", "функция", "вернуть", "вывести",
      "если", "иначе", "для", "в", "цикл", "пока", "продолжить", "импорт",
      "экспорт", "как", "попытка", "обработать", "наконец", "бросить"
    ],
    declarationKeywords: ["make", "vary", "change", "craft", "reg", "scenario", "пусть", "переменная", "изменить", "функция"],
    controlKeywords: ["yield", "emit", "when", "otherwise", "each", "in", "loop", "while", "continue", "and", "or", "not", "attempt", "recover", "finally", "throw", "raise", "fail", "match", "case", "вернуть", "вывести", "если", "иначе", "для", "в", "цикл", "пока", "продолжить", "попытка", "обработать", "наконец", "бросить"],
    importKeywords: ["import", "export", "as", "импорт", "экспорт", "как"],
    reservedKeywords: ["module", "pub", "fn", "struct", "enum", "trait", "impl", "type", "const", "let", "mut", "return", "if", "else", "region", "raw", "arena", "signal", "async", "await", "test", "comptime", "requires", "ensures", "unsafe", "extern", "drop", "where", "for", "break", "defer"],
    typeKeywords: ["i8", "i16", "i32", "i64", "u8", "u16", "u32", "u64", "isize", "usize", "f32", "f64", "bool", "string", "unit", "option", "result", "Int", "Float", "Number", "Text", "Bool", "Unit", "Result", "Option", "List", "Map", "String"],
    builtins: ["absolute_path", "accumulate", "aggregate", "amplify", "analysis_empty", "angle_between", "app_run", "ask", "assert", "calculate", "contains", "filter", "first", "flatten", "fold", "get", "has_key", "join", "len", "lower", "map", "max", "min", "none", "ok", "err", "some", "range", "reduce", "say", "split", "sum", "text", "to_float", "to_int", "to_str", "trim", "upper", "write_json", "read_json"],
    operators: [":=", "==", "!=", "<=", ">=", "//", "**", "++", "..", "->", "+", "-", "*", "/", "%", "<", ">", "=", "!"],
    tokenizer: {
      root: [
        [/#.*$/, "comment"],
        [/"(?:\\.|[^"\\])*"/, "string"],
        [/@[A-Za-z_][\w]*/, "annotation"],
        [/[A-Z][A-Z0-9_]*/, "constant"],
        [/[0-9]+(?:\.[0-9]+)?/, "number"],
        [/[a-zA-Z_\u00C0-\uFFFF][\w\u00C0-\uFFFF]*/, {
          cases: {
            "@declarationKeywords": "keyword.declaration",
            "@controlKeywords": "keyword.control",
            "@importKeywords": "keyword.import",
            "@reservedKeywords": "keyword.reserved",
            "@typeKeywords": "type",
            "@builtins": "function.builtin",
            "true|false|nothing|истина|ложь|ничего": "constant",
            "@default": "identifier"
          }
        }],
        [/::/, "operator.pipeline"],
        [/@operators/, "operator"],
        [/[()[\]{}.,;:]/, "delimiter"]
      ]
    }
  });

  monaco.editor.defineTheme("reaper-spectrum-dark", {
    base: "vs-dark",
    inherit: true,
    rules: [
      { token: "keyword.declaration", foreground: "C792EA", fontStyle: "bold" },
      { token: "keyword.control", foreground: "FF9E64", fontStyle: "bold" },
      { token: "keyword.import", foreground: "B4A0F5" },
      { token: "keyword.reserved", foreground: "B7A1C8", fontStyle: "italic" },
      { token: "type", foreground: "56D6C9" },
      { token: "function.builtin", foreground: "4FC1FF" },
      { token: "identifier", foreground: "E7EDF5" },
      { token: "constant", foreground: "FFCB6B", fontStyle: "bold" },
      { token: "string", foreground: "C3E88D" },
      { token: "number", foreground: "F78C6C" },
      { token: "operator", foreground: "D6DEEB" },
      { token: "operator.pipeline", foreground: "56D6C9", fontStyle: "bold" },
      { token: "delimiter", foreground: "AEB9C5" },
      { token: "comment", foreground: "A1ADB8", fontStyle: "italic" },
      { token: "annotation", foreground: "D9A5ED" }
    ],
    colors: {
      "editor.background": "#101010",
      "editor.foreground": "#E7EDF5",
      "editorCursor.foreground": "#FFD700",
      "editor.selectionBackground": "#3B3000"
    }
  });

  monaco.editor.defineTheme("reaper-spectrum-light", {
    base: "vs",
    inherit: true,
    rules: [
      { token: "keyword.declaration", foreground: "70409B", fontStyle: "bold" },
      { token: "keyword.control", foreground: "A94D20", fontStyle: "bold" },
      { token: "keyword.import", foreground: "5B4A9E" },
      { token: "keyword.reserved", foreground: "73577F", fontStyle: "italic" },
      { token: "type", foreground: "08766F" },
      { token: "function.builtin", foreground: "006D9E" },
      { token: "identifier", foreground: "17212B" },
      { token: "constant", foreground: "875C00", fontStyle: "bold" },
      { token: "string", foreground: "426E1D" },
      { token: "number", foreground: "A64D20" },
      { token: "operator", foreground: "34465D" },
      { token: "operator.pipeline", foreground: "08766F", fontStyle: "bold" },
      { token: "delimiter", foreground: "52606A" },
      { token: "comment", foreground: "596A73", fontStyle: "italic" },
      { token: "annotation", foreground: "744F8C" }
    ],
    colors: {
      "editor.background": "#FFFFFF",
      "editor.foreground": "#17212B",
      "editorCursor.foreground": "#155D9B",
      "editor.selectionBackground": "#D8E9F7"
    }
  });
}
