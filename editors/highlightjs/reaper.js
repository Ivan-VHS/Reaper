/* Reaper Spectrum grammar for highlight.js 11+. */
export default function reaper(hljs) {
  const KEYWORDS = {
    keyword: [
      "make", "vary", "change", "craft", "reg", "scenario", "yield", "emit",
      "when", "otherwise", "each", "in", "loop", "while", "continue", "and",
      "or", "not", "import", "export", "as", "attempt", "recover", "finally",
      "throw", "raise", "fail", "match", "case",
      "пусть", "переменная", "изменить", "функция", "вернуть", "вывести",
      "если", "иначе", "для", "в", "цикл", "пока", "продолжить", "импорт",
      "экспорт", "как", "попытка", "обработать", "наконец", "бросить"
    ].join(" "),
    literal: "true false nothing истина ложь ничего",
    built_in: [
      "absolute_path", "accumulate", "aggregate", "amplify", "analysis_empty",
      "angle_between", "app_run", "ask", "assert", "calculate", "contains",
      "filter", "first", "flatten", "fold", "get", "has_key", "join", "len",
      "lower", "map", "max", "min", "none", "ok", "err", "some", "range",
      "reduce", "say", "split", "sum", "text", "to_float", "to_int", "to_str",
      "trim", "upper", "write_json", "read_json"
    ].join(" ")
  };

  return {
    name: "Reaper",
    aliases: ["rpr", "most"],
    case_insensitive: false,
    keywords: KEYWORDS,
    contains: [
      hljs.HASH_COMMENT_MODE,
      hljs.QUOTE_STRING_MODE,
      hljs.C_NUMBER_MODE,
      { className: "meta", begin: /::/, relevance: 2 },
      { className: "type", begin: /\b(?:i8|i16|i32|i64|u8|u16|u32|u64|isize|usize|f32|f64|bool|string|unit|option|result|Int|Float|Number|Text|Bool|Unit|Result|Option|List|Map|String)\b/ },
      { className: "function", begin: /\b[\p{L}_][\p{L}\p{N}_]*(?=\s*\()/u },
      { className: "title.function", begin: /\b(?:craft|scenario|функція)\s+[\p{L}_][\p{L}\p{N}_]*/u },
      { className: "operator", begin: /:=|==|!=|<=|>=|\/\/|\*\*|\+\+|\.\.|->|[+\-*\/%<>=!]/ },
      { className: "punctuation", begin: /[()[\]{}.,;:]/ }
    ]
  };
}
