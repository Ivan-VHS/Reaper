# frozen_string_literal: true

# Reaper Spectrum lexer for Rouge-compatible hosts (including GitLab server-side
# syntax highlighting when this lexer is installed and registered upstream).
module Rouge
  module Lexers
    class Reaper < RegexLexer
      title "Reaper"
      desc "Reaper language source with Spectrum semantic token roles"
      tag "reaper"
      aliases "rpr", "most"
      filenames "*.rpr", "*.most"
      mimetypes "text/x-reaper"

      KEYWORD_DECLARATIONS = %w[make vary change craft reg scenario пусть переменная изменить функция].freeze
      KEYWORD_CONTROL = %w[yield emit when otherwise each in loop while continue and or not attempt recover finally throw raise fail match case вернуть вывести если иначе для в цикл пока продолжить попытка обработать наконец бросить].freeze
      KEYWORD_IMPORTS = %w[import export as импорт экспорт как].freeze
      KEYWORD_RESERVED = %w[module pub fn struct enum trait impl type const let mut return if else region raw arena signal async await test comptime requires ensures unsafe extern drop where for break defer модуль публичный процедура структура перечисление типаж реализация тип константа связать изменяемый возврат условие альтернатива выбор область сырой арена сигнал асинхронно ожидать тест вычислить_при_сборке требует гарантирует небезопасно внешний где уничтожить для_каждого прервать отложить].freeze
      KEYWORD_TYPES = %w[i8 i16 i32 i64 u8 u16 u32 u64 isize usize f32 f64 bool string unit option result Int Float Number Text Bool Unit Result Option List Map String].freeze
      KEYWORD_BUILTINS = %w[absolute_path accumulate aggregate amplify analysis_empty angle_between app_run ask assert calculate contains filter first flatten fold get has_key join len lower map max min none ok err some range reduce say split sum text to_float to_int to_str trim upper write_json read_json].freeze
      KEYWORD_CONSTANTS = %w[true false nothing истина ложь ничего].freeze

      state :root do
        rule %r/\s+/, Text
        rule %r/#[^\r\n]*/, Comment::Single
        rule %r/"/, Str::Double, :string
        rule %r/(?:0x[0-9A-Fa-f]+|[0-9]+(?:\.[0-9]+)?)/, Num
        rule %r/::/, Operator
        rule %r/(?::=|==|!=|<=|>=|\/\/|\*\*|\+\+|\.\.|->|[+\-*\/%<>=!])/, Operator
        rule %r/[()[\]{}.,;:]/, Punctuation

        rule words(KEYWORD_CONSTANTS), Keyword::Constant
        rule words(KEYWORD_DECLARATIONS), Keyword::Declaration
        rule words(KEYWORD_CONTROL), Keyword::Control
        rule words(KEYWORD_IMPORTS), Keyword::Namespace
        rule words(KEYWORD_RESERVED), Keyword::Reserved
        rule words(KEYWORD_TYPES), Keyword::Type
        rule words(KEYWORD_BUILTINS), Name::Builtin

        rule %r/[\p{L}_][\p{L}\p{N}_]*(?=\s*\()/, Name::Function
        rule %r/[\p{L}_][\p{L}\p{N}_]*/, Name::Variable
        rule %r/./, Text
      end

      state :string do
        rule %r/\\[nrt"\\]/, Str::Escape
        rule %r/\\./, Error
        rule %r/[^"\\\r\n]+/, Str::Double
        rule %r/"/, Str::Double, :pop!
        rule %r/\\/, Error
        rule %r/[\r\n]/, Error, :pop!
      end
    end
  end
end
