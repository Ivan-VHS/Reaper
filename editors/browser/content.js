(() => {
  "use strict";

  const CORE_KEYWORDS = new Set([
    "make", "vary", "change", "craft", "yield", "emit", "when", "otherwise",
    "each", "in", "loop", "while", "and", "or", "not", "import", "export", "as",
    "пусть", "переменная", "изменить", "функция", "вернуть", "вывести", "если",
    "иначе", "для", "в", "цикл", "пока", "истина", "ложь", "ничего", "и", "или",
    "не", "импорт", "экспорт", "как"
  ]);
  const RESERVED_KEYWORDS = new Set([
    "module", "pub", "fn", "struct", "enum", "trait", "impl", "type", "const",
    "let", "mut", "return", "if", "else", "match", "region", "raw", "arena",
    "signal", "async", "await", "test", "comptime", "requires", "ensures", "unsafe",
    "extern", "drop", "where", "for", "break", "continue", "defer",
    "модуль", "публичный", "процедура", "структура", "перечисление", "типаж",
    "реализация", "тип", "константа", "связать", "изменяемый", "возврат",
    "условие", "альтернатива", "выбор", "область", "сырой", "арена", "сигнал",
    "асинхронно", "ожидать", "тест", "вычислить_при_сборке", "требует",
    "гарантирует", "небезопасно", "внешний", "где", "уничтожить", "для_каждого",
    "прервать", "продолжить", "отложить"
  ]);
  const BUILTINS = new Set([
    "text", "number", "length", "range", "map", "keep", "fold", "sum", "min", "max",
    "sort", "reverse", "unique", "join", "split", "maza_status", "maza_links",
    "maza_refresh", "maza_detach"
  ]);
  const TYPES = new Set(["i8", "i16", "i32", "i64", "u8", "u16", "u32", "u64", "f32", "f64", "bool", "string", "unit", "option", "result"]);
  const TOKEN = /#[^\r\n]*|"(?:\\[nrt"\\]|[^"\\\r\n])*"|[0-9]+(?:\.[0-9]+)?|[\p{L}_][\p{L}\p{N}_]*|(::|:=|==|!=|<=|>=|\/\/|\*\*|\+\+|\.\.|->|\|>|[+\-*\/%<>=!])|([()[\]{}.,;])/gu;
  const MAX_CODE_UNITS = 200000;

  function isExplicitReaper(node) {
    const languageHint = [node.className, node.parentElement?.className, node.getAttribute("data-language"), node.getAttribute("data-lang")]
      .filter(Boolean).join(" ").toLowerCase();
    if (/(^|[\s_-])(reaper|rpr)([\s_-]|$)|language-reaper|source-reaper/.test(languageHint)) return true;
    if (/\.rpr(?:$|[?#])/.test(location.pathname)) return true;
    return false;
  }

  function looksLikeReaper(source) {
    const hasAssignment = /:=/.test(source);
    if (!hasAssignment) return false;
    const statementCount = (source.match(/^\s*(?:make|vary|change|craft|emit|when|otherwise|each|loop|пусть|переменная|изменить|функция|вывести|если|иначе|для|цикл|пока)\b/gm) || []).length;
    return statementCount >= 1;
  }

  function tokenClass(value, nextText, previousWord) {
    if (value.startsWith("#")) return "reaper-token-comment";
    if (value.startsWith("\"")) return "reaper-token-string";
    if (/^[0-9]/.test(value)) return "reaper-token-number";
    if (/^(?:true|false|nothing)$/.test(value)) return "reaper-token-constant";
    if (CORE_KEYWORDS.has(value)) return "reaper-token-keyword";
    if (RESERVED_KEYWORDS.has(value)) return "reaper-token-reserved";
    if (TYPES.has(value)) return "reaper-token-type";
    if (BUILTINS.has(value)) return "reaper-token-builtin";
    if (/^(?:::|:=|==|!=|<=|>=|\/\/|\*\*|\+\+|\.\.|->|\|>|[+\-*\/%<>=!])$/.test(value)) return "reaper-token-operator";
    if (/^[()[\]{}.,;]$/.test(value)) return "reaper-token-punctuation";
    if (previousWord === "craft" || previousWord === "функция") return "reaper-token-function-declaration";
    if (/^[\p{L}_]/u.test(value) && /^\s*\(/.test(nextText)) return "reaper-token-function";
    return "reaper-token-variable";
  }

  function renderCode(element) {
    if (element.dataset.reaperHighlighted === "true") return;
    if (element.isContentEditable || element.closest("[contenteditable='true']")) return;
    const source = element.textContent || "";
    if (!source || source.length > MAX_CODE_UNITS) return;
    if (!isExplicitReaper(element) && !looksLikeReaper(source)) return;

    const fragment = document.createDocumentFragment();
    let cursor = 0;
    let previousWord = "";
    TOKEN.lastIndex = 0;
    let match;
    while ((match = TOKEN.exec(source)) !== null) {
      if (match.index > cursor) fragment.append(document.createTextNode(source.slice(cursor, match.index)));
      const value = match[0];
      const nextText = source.slice(TOKEN.lastIndex);
      const span = document.createElement("span");
      span.className = tokenClass(value, nextText, previousWord);
      span.textContent = value;
      fragment.append(span);
      previousWord = /^[\p{L}_][\p{L}\p{N}_]*$/u.test(value) ? value : "";
      cursor = TOKEN.lastIndex;
    }
    if (cursor < source.length) fragment.append(document.createTextNode(source.slice(cursor)));
    element.replaceChildren(fragment);
    element.dataset.reaperHighlighted = "true";
    element.classList.add("reaper-highlighted");
  }

  function scan(root) {
    if (!(root instanceof Element || root instanceof Document)) return;
    if (root instanceof Element && root.matches("pre, code, .blob-code-inner")) renderCode(root);
    root.querySelectorAll("pre code, pre > .blob-code-inner, .blob-code-inner, code[data-language], pre[data-language]")
      .forEach(renderCode);
  }

  scan(document);
  const observer = new MutationObserver(records => {
    for (const record of records) {
      for (const node of record.addedNodes) {
        if (node.nodeType === Node.ELEMENT_NODE) scan(node);
      }
    }
  });
  observer.observe(document.documentElement, { childList: true, subtree: true });
})();
