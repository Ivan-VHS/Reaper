(() => {
  "use strict";

  const DECLARATIONS = new Set(["make","vary","change","craft","пусть","переменная","изменить","функция"]);
  const CONTROL = new Set(["yield","emit","when","otherwise","each","in","loop","while","and","or","not","вернуть","вывести","если","иначе","для","в","цикл","пока","и","или","не"]);
  const IMPORTS = new Set(["import","export","as","импорт","экспорт","как"]);
  const RESERVED = new Set(["module","pub","fn","struct","enum","trait","impl","type","const","let","mut","return","if","else","match","region","raw","arena","signal","async","await","test","comptime","requires","ensures","unsafe","extern","drop","where","for","break","continue","defer","модуль","публичный","процедура","структура","перечисление","типаж","реализация","тип","константа","связать","изменяемый","возврат","условие","альтернатива","выбор","область","сырой","арена","сигнал","асинхронно","ожидать","тест","вычислить_при_сборке","требует","гарантирует","небезопасно","внешний","где","уничтожить","для_каждого","прервать","продолжить","отложить","попытка","обработать","наконец","бросить"]);
  const BUILTINS = new Set(["text","number","length","range","map","keep","fold","sum","min","max","sort","reverse","unique","join","split","maza_status","maza_links","maza_refresh","maza_detach"]);
  const TYPES = new Set(["i8","i16","i32","i64","u8","u16","u32","u64","f32","f64","bool","string","unit","option","result"]);
  const TOKEN = /#[^\r\n]*|"(?:\\.|[^"\\\r\n])*"|[0-9]+(?:\.[0-9]+)?|[\p{L}_][\p{L}\p{N}_]*|(::|:=|==|!=|<=|>=|\/\/|\*\*|\+\+|\.\.|->|\|>|[+\-*\/%<>=!])|([()[\]{}.,;])/gu;
  const VALID_ESCAPE = /^\\[nrt"\\]$/;
  const MAX_CODE_UNITS = 200000;

  function isExplicitReaper(node) {
    const hint = [node.className,node.parentElement?.className,node.getAttribute("data-language"),node.getAttribute("data-lang")].filter(Boolean).join(" ").toLowerCase();
    if (/(^|[\s_-])(reaper|rpr|most)([\s_-]|$)|language-reaper|source-reaper/.test(hint)) return true;
    return /\.(?:rpr|most)(?:$|[?#])/.test(location.pathname);
  }

  function looksLikeReaper(source) {
    return /:=/.test(source) && /^\s*(?:make|vary|change|craft|emit|when|otherwise|each|loop|пусть|переменная|изменить|функция|вывести|если|иначе|для|цикл|пока)\b/m.test(source);
  }

  function tokenClass(value, nextText, previousWord) {
    if (value.startsWith("#")) return "reaper-token-comment";
    if (value.startsWith('"')) return "reaper-token-string";
    if (/^[0-9]/.test(value)) return "reaper-token-number";
    if (/^(?:true|false|nothing|истина|ложь|ничего)$/.test(value)) return "reaper-token-constant";
    if (DECLARATIONS.has(value)) return "reaper-token-declaration";
    if (CONTROL.has(value)) return "reaper-token-control";
    if (IMPORTS.has(value)) return "reaper-token-import";
    if (RESERVED.has(value)) return "reaper-token-reserved";
    if (TYPES.has(value)) return "reaper-token-type";
    if (BUILTINS.has(value)) return "reaper-token-builtin";
    if (value === "::") return "reaper-token-pipeline";
    if (/^(?::=|==|!=|<=|>=|\/\/|\*\*|\+\+|\.\.|->|\|>|[+\-*\/%<>=!])$/.test(value)) return "reaper-token-operator";
    if (/^[()[\]{}.,;]$/.test(value)) return "reaper-token-punctuation";
    if (previousWord === "craft" || previousWord === "функция") return "reaper-token-function-declaration";
    if (previousWord === ".") return "reaper-token-property";
    if (/^[\p{L}_]/u.test(value) && /^\s*\(/.test(nextText)) return "reaper-token-function";
    return "reaper-token-identifier";
  }

  function appendStringTokens(parent, value) {
    let cursor = 0;
    const escapes = /\\./g;
    let match;
    while ((match = escapes.exec(value)) !== null) {
      if (match.index > cursor) parent.append(document.createTextNode(value.slice(cursor, match.index)));
      const token = document.createElement("span");
      token.className = VALID_ESCAPE.test(match[0]) ? "reaper-token-escape" : "reaper-token-invalid";
      token.textContent = match[0];
      parent.append(token);
      cursor = escapes.lastIndex;
    }
    if (cursor < value.length) parent.append(document.createTextNode(value.slice(cursor)));
  }

  function renderCode(element) {
    if (element.dataset.reaperHighlighted === "true" || element.isContentEditable || element.closest("[contenteditable='true']")) return;
    const source = element.textContent || "";
    if (!source || source.length > MAX_CODE_UNITS || (!isExplicitReaper(element) && !looksLikeReaper(source))) return;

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
      if (value.startsWith('"')) appendStringTokens(span, value);
      else span.textContent = value;
      fragment.append(span);
      previousWord = /^[\p{L}_][\p{L}\p{N}_]*$/u.test(value) ? value : (value === "." ? "." : "");
      cursor = TOKEN.lastIndex;
    }
    if (cursor < source.length) fragment.append(document.createTextNode(source.slice(cursor)));
    element.replaceChildren(fragment);
    element.dataset.reaperHighlighted = "true";
    element.classList.add("reaper-highlighted");
  }

  function scan(root) {
    if (!(root instanceof Element || root instanceof Document)) return;
    if (root instanceof Element && root.matches("pre,code,.blob-code-inner")) renderCode(root);
    root.querySelectorAll("pre code,pre > .blob-code-inner,.blob-code-inner,code[data-language],pre[data-language]").forEach(renderCode);
  }

  scan(document);
  const observer = new MutationObserver(records => {
    for (const record of records) {
      for (const node of record.addedNodes) if (node.nodeType === Node.ELEMENT_NODE) scan(node);
    }
  });
  observer.observe(document.documentElement, {childList:true,subtree:true});
})();
