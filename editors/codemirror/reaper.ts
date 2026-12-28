/* Reaper Spectrum language package for CodeMirror 6. */
import { StreamLanguage, LanguageSupport } from "@codemirror/language";
import { HighlightStyle, tags as t } from "@lezer/highlight";
import { syntaxHighlighting } from "@codemirror/language";

type ReaperState = { inString: boolean };

const declaration = new Set(["make", "vary", "change", "craft", "reg", "scenario", "пусть", "переменная", "изменить", "функция"]);
const control = new Set(["yield", "emit", "when", "otherwise", "each", "in", "loop", "while", "continue", "and", "or", "not", "attempt", "recover", "finally", "throw", "raise", "fail", "match", "case", "вернуть", "вывести", "если", "иначе", "для", "в", "цикл", "пока", "продолжить", "попытка", "обработать", "наконец", "бросить"]);
const imports = new Set(["import", "export", "as", "импорт", "экспорт", "как"]);
const reserved = new Set(["module", "pub", "fn", "struct", "enum", "trait", "impl", "type", "const", "let", "mut", "return", "if", "else", "region", "raw", "arena", "signal", "async", "await", "test", "comptime", "requires", "ensures", "unsafe", "extern", "drop", "where", "for", "break", "defer"]);
const types = new Set(["i8", "i16", "i32", "i64", "u8", "u16", "u32", "u64", "isize", "usize", "f32", "f64", "bool", "string", "unit", "option", "result", "Int", "Float", "Number", "Text", "Bool", "Unit", "Result", "Option", "List", "Map", "String"]);
const builtins = new Set(["absolute_path", "accumulate", "aggregate", "amplify", "analysis_empty", "angle_between", "app_run", "ask", "assert", "calculate", "contains", "filter", "first", "flatten", "fold", "get", "has_key", "join", "len", "lower", "map", "max", "min", "none", "ok", "err", "some", "range", "reduce", "say", "split", "sum", "text", "to_float", "to_int", "to_str", "trim", "upper", "write_json", "read_json"]);

export const reaperHighlightStyle = HighlightStyle.define([
  { tag: t.keyword, color: "#C792EA", fontWeight: "bold" },
  { tag: t.controlKeyword, color: "#FF9E64", fontWeight: "bold" },
  { tag: t.moduleKeyword, color: "#B4A0F5" },
  { tag: t.modifier, color: "#B7A1C8", fontStyle: "italic" },
  { tag: t.typeName, color: "#56D6C9" },
  { tag: t.function(t.variableName), color: "#82AAFF" },
  { tag: t.standard(t.function(t.variableName)), color: "#4FC1FF" },
  { tag: t.variableName, color: "#E7EDF5" },
  { tag: t.propertyName, color: "#A8C8B3" },
  { tag: t.definition(t.variableName), color: "#E3CBA5" },
  { tag: t.string, color: "#C3E88D" },
  { tag: t.special(t.string), color: "#D9A5ED" },
  { tag: t.number, color: "#F78C6C" },
  { tag: t.bool, color: "#FFCB6B", fontWeight: "bold" },
  { tag: t.operator, color: "#D6DEEB" },
  { tag: t.punctuation, color: "#AEB9C5" },
  { tag: t.comment, color: "#A1ADB8", fontStyle: "italic" },
  { tag: t.invalid, color: "#FF7777", textDecoration: "underline wavy" }
]);

export const reaperLanguage = StreamLanguage.define<ReaperState>({
  startState: () => ({ inString: false }),
  token(stream) {
    if (stream.sol()) stream.eatSpace();
    if (stream.eatSpace()) return null;
    if (stream.match(/#.*$/)) return "comment";
    if (stream.match(/"(?:\\.|[^"\\])*"/)) return "string";
    if (stream.match(/::/)) return "operator";
    if (stream.match(/:=|==|!=|<=|>=|\/\/|\*\*|\+\+|\.\.|->|[+\-*\/%<>=!]/)) return "operator";
    if (stream.match(/[()[\]{}.,;:]/)) return "punctuation";
    if (stream.match(/(?:0x[0-9a-fA-F]+|[0-9]+(?:\.[0-9]+)?)/)) return "number";
    const word = stream.match(/[\p{L}_][\p{L}\p{N}_]*/u);
    if (word) {
      const value = word[0];
      if (["true", "false", "nothing", "истина", "ложь", "ничего"].includes(value) || /^[A-Z][A-Z0-9_]*$/.test(value)) return "bool";
      if (declaration.has(value)) return "keyword";
      if (control.has(value)) return "controlKeyword";
      if (imports.has(value)) return "moduleKeyword";
      if (reserved.has(value)) return "modifier";
      if (types.has(value) || (/^[\p{Lu}][\p{L}\p{N}_]*$/u.test(value) && value !== value.toUpperCase())) return "typeName";
      if (builtins.has(value)) return "standard function";
      if (stream.match(/^\s*\(/, false)) return "function variableName";
      return "variableName";
    }
    stream.next();
    return null;
  }
});

export function reaper(): LanguageSupport {
  return new LanguageSupport(reaperLanguage, [syntaxHighlighting(reaperHighlightStyle)]);
}
