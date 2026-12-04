if exists("b:current_syntax")
  finish
endif

syn case match
syn match reaperComment "#.*$"
syn region reaperString start=+"+ skip=+\\\\[nrt"\\\\]+ end=+"+ contains=reaperEscape,reaperInvalidEscape
syn match reaperEscape "\\\\[nrt"\\\\]" contained
syn match reaperInvalidEscape "\\\\." contained
syn match reaperNumber "\\<\\d\\+\\(\\.\\d\\+\\)\\?\\>"
syn keyword reaperConstant true false nothing истина ложь ничего
syn keyword reaperDeclaration make vary change craft пусть переменная изменить функция
syn keyword reaperControl yield emit when otherwise each in loop while and or not вернуть вывести если иначе для в цикл пока и или не
syn keyword reaperImport import export as импорт экспорт как
syn keyword reaperReserved module pub fn struct enum trait impl type const let mut return if else match region raw arena signal async await test comptime requires ensures unsafe extern drop where for break continue defer попытка обработать наконец бросить
syn keyword reaperType i8 i16 i32 i64 u8 u16 u32 u64 f32 f64 bool string unit option result
syn keyword reaperBuiltin text number length range map keep fold sum min max sort reverse unique join split maza_status maza_links maza_refresh maza_detach
syn match reaperOperator "::\\|:=\\|==\\|!=\\|<=\\|>=\\|//\\|\\*\\*\\|++\\|\\.\\.\\|->\\||>\\|[+*/%<>=!-]"
syn match reaperFunction "\\k\\+\\ze\\s*("
syn match reaperProperty "\\.\\zs\\k\\+"

hi def link reaperComment Comment
hi def link reaperString String
hi def link reaperEscape SpecialChar
hi def link reaperInvalidEscape Error
hi def link reaperNumber Number
hi def link reaperConstant Constant
hi def link reaperDeclaration Statement
hi def link reaperControl Conditional
hi def link reaperImport Include
hi def link reaperReserved Special
hi def link reaperType Type
hi def link reaperBuiltin Function
hi def link reaperOperator Operator
hi def link reaperFunction Function
hi def link reaperProperty Identifier

let b:current_syntax = "reaper"
