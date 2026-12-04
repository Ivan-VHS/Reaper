if exists("b:current_syntax")
  finish
endif

syn case match
syn match reaperComment "#.*$"
syn region reaperString start=+"+ skip=+\\[nrt"\\]+ end=+"+ contains=reaperEscape
syn match reaperEscape "\\[nrt"\\]" contained
syn match reaperNumber "\<\d\+\(\.\d\+\)\?\>"
syn keyword reaperConstant true false nothing
syn keyword reaperKeyword make vary change craft yield emit when otherwise each in loop while and or not import export as
syn keyword reaperKeyword пусть переменная изменить функция вернуть вывести если иначе для в цикл пока истина ложь ничего и или не импорт экспорт как
syn keyword reaperReserved module pub fn struct enum trait impl type const let mut return if else match region raw arena signal async await test comptime requires ensures unsafe extern drop where for break continue defer модуль публичный процедура структура перечисление типаж реализация тип константа связать изменяемый возврат условие альтернатива выбор область сырой арена сигнал асинхронно ожидать тест вычислить_при_сборке требует гарантирует небезопасно внешний где уничтожить для_каждого прервать продолжить отложить
syn keyword reaperType i8 i16 i32 i64 u8 u16 u32 u64 f32 f64 bool string unit option result
syn keyword reaperBuiltin text number length range map keep fold sum min max sort reverse unique join split maza_status maza_links maza_refresh maza_detach
syn match reaperOperator "::\|:=\|==\|!=\|<=\|>=\|//\|\*\*\|++\|\.\.\|->\||>\|[+*/%<>=!-]"
syn match reaperFunction "\k\+\ze\s*("

hi def link reaperComment Comment
hi def link reaperString String
hi def link reaperEscape SpecialChar
hi def link reaperNumber Number
hi def link reaperConstant Constant
hi def link reaperKeyword Keyword
hi def link reaperReserved Special
hi def link reaperType Type
hi def link reaperBuiltin Function
hi def link reaperOperator Operator
hi def link reaperFunction Function

let b:current_syntax = "reaper"
