/* Reaper Spectrum language definition for PrismJS. */
(function (Prism) {
  "use strict";
  if (!Prism || !Prism.languages) return;

  Prism.languages.reaper = {
    comment: { pattern: /#[^\r\n]*/, greedy: true },
    string: {
      pattern: /"(?:\\.|[^"\\\r\n])*"/,
      greedy: true,
      inside: {
        escape: /\\(?:[nrt"\\])/,
        invalid: /\\./
      }
    },
    "function-definition": {
      pattern: /\b(?:craft|scenario|функція)\s+[\p{L}_][\p{L}\p{N}_]*/u,
      inside: {
        keyword: /^(?:craft|scenario|функція)\b/,
        function: /[\p{L}_][\p{L}\p{N}_]*$/u
      }
    },
    constant: /\b(?:true|false|nothing|истина|ложь|ничего)\b|(?<![\p{L}\p{N}_])[A-Z][A-Z0-9_]*\b/u,
    declaration: /\b(?:make|vary|change|craft|reg|scenario|пусть|переменная|изменить|функция)\b/,
    control: /\b(?:yield|emit|when|otherwise|each|in|loop|while|continue|and|or|not|attempt|recover|finally|throw|raise|fail|match|case|вернуть|вывести|если|иначе|для|в|цикл|пока|продолжить|попытка|обработать|наконец|бросить)\b/,
    import: /\b(?:import|export|as|импорт|экспорт|как)\b/,
    reserved: /\b(?:module|pub|fn|struct|enum|trait|impl|type|const|let|mut|return|if|else|region|raw|arena|signal|async|await|test|comptime|requires|ensures|unsafe|extern|drop|where|for|break|defer|модуль|публичный|процедура|структура|перечисление|типаж|реализация|тип|константа|связать|изменяемый|возврат|условие|альтернатива|выбор|область|сырой|арена|сигнал|асинхронно|ожидать|тест|вычислить_при_сборке|требует|гарантирует|небезопасно|внешний|где|уничтожить|для_каждого|прервать|отложить)\b/,
    type: /\b(?:i8|i16|i32|i64|u8|u16|u32|u64|isize|usize|f32|f64|bool|string|unit|option|result|Int|Float|Number|Text|Bool|Unit|Result|Option|List|Map|String)\b/,
    builtin: /\b(?:absolute_path|accumulate|aggregate|amplify|analysis_empty|angle_between|app_run|ask|assert|calculate|contains|convolve|filter|first|flatten|fold|get|has_key|join|len|lower|map|map_err|map_ok|max_or|min|max|none|ok|err|some|option_value|path_exists|path_is_dir|path_is_file|product|range|reduce|result_value|say|split|sum|text|to_float|to_int|to_str|trim|upper|write_json|read_json)\b/,
    function: /\b[\p{L}_][\p{L}\p{N}_]*(?=\s*\()/u,
    pipeline: /::/,
    operator: /:=|==|!=|<=|>=|\/\/|\*\*|\+\+|\.\.|->|[+\-*\/%<>=!]/,
    number: /\b(?:0x[0-9a-fA-F]+|[0-9]+(?:\.[0-9]+)?)\b/,
    punctuation: /[()[\]{}.,;:]/
  };

  Prism.languages.rpr = Prism.languages.reaper;
})(typeof Prism !== "undefined" ? Prism : null);
