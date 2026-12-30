# Reaper — полная спецификация языка, компилятора и среды исполнения

**Документ:** Reaper Language Complete Specification  
**Идентификатор:** `reaper.language.complete.v1`  
**Версия документа:** 1.0.0  
**Язык документа:** русский  
**Язык программирования:** Reaper, исходные файлы `.rpr`  
**Владелец семантики:** Reaper  
**Целевой нативный исполнительный слой:** Pytyliki  
**Статус:** сводная спецификация, архитектурная цель и миграционный контракт; не утверждает, что все описанные возможности реализованы  
**Дата фиксации:** 2026-12-02

---

## 0. Назначение и правило достоверности

Этот документ описывает язык Reaper от исходного текста до результата исполнения: назначение, принципы, лексику, грамматику, AST, разрешение имён, типизацию, эффекты, память, IR, оптимизацию, VM, нативные backend-ы, ABI, модули, стандартную библиотеку, инструменты, безопасность, тестирование, документацию и эволюцию.

Он предназначен разработчикам компилятора, runtime-инженерам, авторам библиотек, инженерам платформ, сопровождающим CI и потребителям межрепозиторных контрактов. Он не превращает план в работающую функцию. Каждый раздел относится к одной из трёх категорий:

1. **Действующее ядро v1** — поведение, закреплённое `docs/REAPER_SEMANTIC_CORE_V1.md`, `language/semantic_core.v1.json`, `docs/REAPER_LANGUAGE_GRAMMAR_V1.md` и `conformance/manifest.v1.json`. Только эта категория является нормативным описанием текущего поддерживаемого языкового среза.
2. **Частично реализованная возможность** — компонент существует, но имеет ограниченный набор конструкций, backend-ов или сценариев. Для него указываются конкретные границы.
3. **Целевая возможность** — проектное направление, которое становится частью исполняемой спецификации только после grammar, формального контракта, реализации, диагностики, тестов, совместимости и CI-доказательств.

При конфликте сводного текста с действующим контрактом приоритет у Semantic Core v1 и его conformance corpus. Изменение поведения проводится новой версией контракта, а не молчаливым редактированием описания. Схема, каталог токенов, пример, roadmap-строка или документ сами по себе не доказывают наличие работающей функции.

Утверждение о реализации допустимо, только если названы исходный модуль, публичная граница, тесты и команда проверки. Отсутствие сведений означает «не подтверждено», а не «поддерживается по умолчанию». Для незавершённой возможности используются статусы `implemented`, `partial`, `specified`, `planned`, `missing`, `deprecated` или `not_applicable`. Статус `implemented` требует сквозного пути и положительных, отрицательных, граничных и регрессионных проверок.

## 1. Идентичность и назначение Reaper

Reaper — самостоятельный системный язык программирования с исходным форматом `.rpr`, собственными lexer/parser, семантикой, диагностикой, промежуточными представлениями и несколькими путями исполнения. Он должен давать выразительность высокого уровня, сохраняя наблюдаемость выполнения, стоимости операций и границ взаимодействия с платформой.

Предметные области: системная и прикладная логика, детерминированные преобразования, инструменты разработчика, доменные библиотеки, вычислительные процедуры, политика и безопасная оркестрация нативных механизмов. Язык не должен прятать существенные расходы и полномочия за синтаксическим сахаром. Вызов, способный читать файл, отправлять данные, запускать процесс, обращаться к устройству или менять конфигурацию платформы, должен быть виден в контракте эффектов и требовать явного разрешения.

Архитектурная формула:

[
	ext{Reaper} = 	ext{явная семантика} + 	ext{проверяемые преобразования} + 	ext{ограниченное исполнение}.
]

Читается: «Рипер равен явной семантике плюс проверяемые преобразования плюс ограниченное исполнение». Это не численное равенство, а правило проектирования: смысл программы должен быть прослеживаемым, преобразования — проверяемыми, ресурсы и полномочия — ограниченными.

Цикл разработчика: `Write → Inspect → Execute` — написать программу, исследовать её структуру и диагностику, выполнить в явно выбранной среде. Компиляция и исполнение не смешиваются с анализом исходного текста.

### 1.1. Неподвижные принципы

- Один владелец семантики: только Reaper определяет смысл `.rpr`.
- Один канонический смысл: tree-walk, VM, native backend и будущие backend-ы следуют одной версии Semantic Core.
- Разделение языка и реализации: язык не определяется тем, на каком языке написан временный интерпретатор.
- Явные эффекты: отсутствие полномочий — состояние по умолчанию.
- Проверяемая память: размеры, переполнения, владение, время жизни и освобождение имеют точные правила.
- Детерминированность там, где это возможно: фиксированные входы, версия контракта и окружение дают одинаковый наблюдаемый результат.
- Обратная совместимость: изменение синтаксиса или ABI сопровождается версией, миграцией и тестовым доказательством.
- Никакого фиктивного завершения: схема, заголовок, пример или документ не означают готовность backend-а.
- Local-first: компиляция, анализ и тесты работают локально и офлайн, если конкретный сценарий не требует разрешённого внешнего источника.
- Читаемость и точность важнее количества синтаксических конструкций.

### 1.2. Целевая аудитория

Язык предназначен системным программистам, разработчикам компиляторов, runtime и VM, инженерам платформ, авторам нативных библиотек, научно-вычислительным разработчикам и сопровождающим большие репозитории. Высокоуровневые авторы получают ясную поверхность языка; низкоуровневые авторы — точные контракты ABI, памяти и эффектов. Ни одна аудитория не должна угадывать семантику по реализации.

## 2. Владение и разделение ответственности Reaper/Pytyliki

### 2.1. Reaper — владелец языка

Reaper единолично владеет исходным форматом `.rpr`, lexer, grammar и parser; canonical AST и `Span`/`SourceMap`; resolver; типами и диагностикой языка; семантикой операторов и управления потоком; эффектами и capability-проверками; семантикой модулей; стандартной библиотекой и package format; Typed AST, HIR, MIR, LIR и независимым от цели IR; оптимизатором и общим conformance corpus; CLI, REPL, formatter, LSP, DAP, документацией, совместимостью и выпуском языка.

### 2.2. Pytyliki — нативный исполнительный контур

Pytyliki является целевым нативным партнёром для вычислительных и платформенных примитивов: ограниченных операций над памятью, численных ядер, CPU и доступных ISA-возможностей, DSP-анализа, target descriptors, ABI и caller-owned buffers. Он предоставляет проверяемую нативную границу, но не определяет грамматику Reaper и не создаёт конкурирующий интерпретатор `.rpr`.

Pytyliki не должен самостоятельно принимать альтернативный синтаксис Reaper; переопределять `make`, `vary`, `change`, `yield`, `emit` или `::`; переносить в себя доменную политику; выдавать декларативный аппаратный контракт за физический доступ; подменять compiler backend набором эвристик C11; автоматически запускать неизвестные бинарные файлы, загружать плагины, менять драйверы или прошивки.

### 2.3. Текущая граница интеграции

В Reaper существует опциональный мост к `pytyliki.c-abi.v1` для ограниченных нативных метрик при явном выборе доверенной библиотеки. В Pytyliki существует C11 ABI с caller-owned buffers и диагностическим расширением. Это интеграция ограниченного набора операций, а не готовый ABI общего компилятора.

Отдельный целевой Reaper→Pytyliki execution bridge должен получить собственную версию и спецификацию. Нельзя объявлять его частью `pytyliki.c-abi.v1`, если существующие структуры, calling convention, назначение и тесты этого не подтверждают. DABI64 Desktop Host Reaper — отдельный pointer-free wire-контракт настольной host boundary; он не тождествен ABI native backend-а Pytyliki. Эти контракты запрещено смешивать под общим названием «ABI v1».

### 2.4. Требования к будущему bridge

Контракт должен задавать идентификатор ABI и Semantic Core; target architecture, OS, word size, byte order и calling convention; типы аргументов и результатов; владение и время жизни каждого буфера; size limits; коды результата и диагностики; cancellation и deadline policy; partial result semantics; правила удержания указателей; capability validation; таблицу операций и платформ; concurrency contract; layout tests для size/alignment/offset; отрицательные проверки несовместимой версии, короткого буфера, неизвестного opcode и неподходящей цели.

До появления таких доказательств bridge имеет статус `specified`; существующие метрики остаются отдельной реализованной интеграцией.

## 3. Слои языка и конвейер

Целевой конвейер:

[
S 
ightarrow T 
ightarrow AST 
ightarrow R 
ightarrow TA 
ightarrow HIR 
ightarrow MIR 
ightarrow V 
ightarrow O 
ightarrow LIR 
ightarrow B.
]

Читается: «Исходный текст переходит в токены, затем в AST, разрешённую модель, типизированный AST, высокоуровневый IR, средний IR, проверку, оптимизацию, низкоуровневый IR и backend». Буквы обозначают стадии, а не новые конструкции языка.

### 3.1. Source layer

Вход — UTF-8 текст, source identity, версия языка и явный язык профиля, диагностический режим и параметры проверки. Если файл не содержит локального указания версии, используется объявленная версия проекта/пакета. Компилятор не должен молча выбирать разные версии по эвристике.

### 3.2. Lexer

Lexer преобразует исходные байты в токены. Токен хранит kind, исходное написание, нормализованное значение при необходимости, source identity, начало и конец в UTF-8 byte offsets, пользовательскую line/column проекцию, признак lexical error.

Целевой Span использует полуоткрытый интервал ([start,end)): начало включено, конец не включён. Каноническая позиция — байтовое смещение UTF-8. Code-point и UTF-16 координаты вычисляются через SourceMap и не заменяют byte offsets. Так сохраняется точность при Unicode, CRLF и редакторных протоколах.

Токенизация детерминирована. Канонический профиль `.rpr` использует только ASCII для ключевых слов и идентификаторов; идентификатор соответствует `[A-Za-z_][A-Za-z0-9_]*`. UTF-8 разрешён внутри строк и комментариев, а также в документации и интерфейсе. Явный профиль `.rpru` является отдельным исключением: он включает закреплённые Unicode XID-идентификаторы без изменения набора ключевых слов, грамматики и семантики. Не-ASCII символы вне строк и комментариев отвергаются в `.rpr`, а в `.rpru` допускаются только по XID-правилам.

### 3.3. Parser и canonical AST

Parser проверяет токены и создаёт AST. Узел содержит kind, typed payload, дочерние узлы и source span. AST не зависит от внутренних классов bootstrap runtime. Публичные сериализуемые формы версионируются.

Parser не выполняет программу, не вызывает внешние операции и не открывает объявленные модули. Импорт на стадии parse — синтаксическая конструкция; разрешение выполняется позднее в среде с явными search paths и trust policy.

Некорректный ввод приводит к ограниченным диагностическим данным, а не к аварийному завершению процесса. Восстановленный AST для IDE помечается как неполный и не передаётся на исполнение как достоверный.

### 3.4. Resolver

Resolver связывает каждое имя с конкретной декларацией и назначает стабильную binding identity в пределах compilation unit. Он строит lexical scope tree, проверяет повторные объявления, видимость, экспорт/импорт, closures, shadowing, доступность символов и циклические зависимости.

Binding identity стабильна в compilation snapshot и не зависит от случайного числа или порядка hash map. Для incremental compilation допускается долговременный символический ключ, но он не заменяет локальную binding identity.

### 3.5. Type checker и effect checker

Type checker проверяет допустимость операций, выражений, параметров, возвращаемых значений, контейнеров, преобразований, generic constraints и ABI. Вывод типов не превращает неизвестное значение в конкретный тип без основания. `Any` обозначает явную динамическую границу, а не обход type checking.

Effect checker вычисляет и проверяет внешние действия. Функция с файловым эффектом не становится чистой из-за вызова из чистого контекста. Вызывающий код должен получить capability или обработать отказ. Эффекты берутся из проверенной декларации и реализации, а не из названия функции.

### 3.6. Lowering

Lowering преобразует типизированные узлы в IR, сохраняя типы, binding identity, source span, effect и происхождение. Каждая стадия либо сохраняет смысл, либо выдаёт точную причину отказа. Нельзя пропускать type/effect validation и генерировать код из непроверенного AST.

## 4. Исходный формат, лексика и имена

Основной файл имеет расширение `.rpr` и UTF-8 кодировку. Некорректная последовательность UTF-8 диагностируется до построения токенов. Размер файла, число Unicode code points и количество строк — разные величины; лимит обязан указывать единицы измерения.

Действующий профиль: пробел, tab и CR пропускаются; LF выдаёт NEWLINE; CRLF означает один логический NEWLINE, потому что CR пропускается перед LF; одиночный CR — whitespace, а не разделитель statements. BOM, пустой файл, завершающий newline и смешанные окончания строк должны иметь тесты.

Комментарии распознаются только в реально реализованной форме. Неподтверждённая форма комментария не применяется в примерах как будто она уже является частью grammar. Комментарий не даёт полномочия и не меняет область видимости.

Идентификаторы имеют точное ASCII-правило: `[A-Za-z_][A-Za-z0-9_]*`; ключевые слова — только фиксированные английские написания в нижнем регистре. Не-ASCII символы вне строк и комментариев отклоняются. Локализованные формы не являются альтернативными токенами языка. Нейминг выражает предметный смысл: действие — в имени функции, устойчивый предмет — в типе, точная роль — в модуле. Избегаются шаблонные имена без контекста, шумовые суффиксы и случайные сокращения.

Исходный код имеет одну каноническую ASCII-форму. Локализованные слова могут использоваться в комментариях, строках, документации и подписях интерфейса, но не как ключевые слова или идентификаторы. Formatter сохраняет исходные имена и не переводит текст программы.

Числовые литералы различают целые и floating-point, знак и значение, exponent, допустимые разделители и malformed suffix. Лексическая длина числа ограничивается. Недопустимая последовательность не принимается частично как меньшее число.

Действующее ядро допускает целые числа и конечные floating-point значения. Ширина integer и overflow пока не унифицированы: reference tree-walk использует произвольную точность host integer, native AOT — проверяемый signed i64. Поэтому cross-backend parity на выходящих за i64 значениях не заявляется.

## 5. Действующая грамматика .rpr v1

Ниже приведён профиль `docs/REAPER_LANGUAGE_GRAMMAR_V1.md`. Он уже каталога зарезервированных токенов. Наличие слова в реестре не делает его допустимой конструкцией.

```ebnf
program              = { NEWLINE }, [ statement, { statement-separator, statement } ],
                       { NEWLINE }, EOF ;
statement-separator  = NEWLINE, { NEWLINE } ;
statement            = import-statement | export-statement | declaration
                     | reassignment | emit-statement | yield-statement
                     | function-declaration | when-statement
                     | each-statement | while-statement | expression-statement ;
import-statement     = "import", STRING, [ "as", IDENT ] ;
export-statement     = "export", ( declaration
                       | "craft", IDENT, "(", [ parameters ], ")", block
                       | IDENT ) ;
declaration          = ("make" | "vary"), IDENT, ":=", expression ;
reassignment         = "change", IDENT, ":=", expression ;
emit-statement       = "emit", expression ;
yield-statement      = "yield", [ expression ] ;
function-declaration = "craft", IDENT, "(", [ parameters ], ")", block ;
parameters           = IDENT, { ",", IDENT } ;
when-statement       = "when", expression, block, [ "otherwise", block ] ;
each-statement       = "each", IDENT, "in", expression, block ;
while-statement      = "loop", "while", expression, block ;
block                = "{", { NEWLINE }, [ statement,
                       { statement-separator, statement }, { NEWLINE } ], "}" ;
expression           = pipeline ;
pipeline             = disjunction, { "::", disjunction } ;
disjunction          = conjunction, { "or", conjunction } ;
conjunction          = comparison, { "and", comparison } ;
comparison           = concatenation, { ("==" | "!=" | "<" | "<=" | ">" | ">="),
                       concatenation } ;
concatenation        = sum, { "++", sum } ;
sum                  = product, { ("+" | "-"), product } ;
product              = exponent, { ("*" | "/" | "//" | "%"), exponent } ;
exponent             = unary, [ "**", exponent ] ;
unary                = ("not" | "-"), unary | postfix ;
postfix              = primary, { call-suffix | index-suffix } ;
call-suffix          = "(", [ arguments ], ")" ;
arguments            = expression, { ",", expression } ;
index-suffix         = "[", expression, "]" ;
primary              = NUMBER | STRING | "true" | "false" | "nothing"
                     | IDENT | "(", expression, ")" | "[", [ arguments ], "]" ;
```

### 5.1. Приоритет и ассоциативность

| Приоритет | Операторы | Ассоциативность |
|---:|---|---|
| 1 | `::` | левая |
| 2 | `or` | левая |
| 3 | `and` | левая |
| 4 | `== != < <= > >=` | левая |
| 5 | `++` | левая |
| 6 | `+ -` | левая |
| 7 | `* / // %` | левая |
| 8 | `**` | правая |
| 9 | префиксные `not -` | префиксные; связываются сильнее `**` в текущем parser |

Следовательно, `-2 ** 2` разбирается как `(-2) ** 2`. Это свойство действующего grammar profile, а не заимствованное правило другого языка.

### 5.2. Pipeline-оператор

`left :: operation(a, b)` вычисляет `left`, затем expression операции, затем явные аргументы слева направо и вызывает операцию с аргументами `(left, a, b)`. Левое значение становится первым параметром. Это не shell pipe и не запуск процесса.

```reaper
craft add_tax(amount, rate) {
    yield amount * (1 + rate)
}
make net := 100
make gross := net :: add_tax(0.2)
emit gross
```

Прочтение: «Объявить функцию add_tax с параметрами amount и rate; вернуть amount, умноженный на единицу плюс rate. Создать неизменяемое значение net, равное ста. Передать net первым аргументом add_tax, а 0.2 — вторым; сохранить результат в gross и вывести его». Допуск примера на конкретном backend определяется его support matrix.

### 5.3. Зарезервированные конструкции

Слова `module`, `pub`, `fn`, `struct`, `enum`, `trait`, `impl`, `type`, `const`, `let`, `mut`, `return`, `if`, `else`, `match`, `region`, `raw`, `arena`, `signal`, `async`, `await`, `test`, `comptime`, `requires`, `ensures`, `unsafe`, `extern`, `where`, `drop`, `for`, `break`, `continue` и `defer` не становятся исполняемыми statements из-за наличия в registry. Их productions требуют отдельной версии. Один токен `=` не является присваиванием; в профиле применяется `:=`.

## 6. Области видимости, объявления и функции

`make name := value` создаёт immutable binding. `vary name := value` создаёт mutable binding. `change name := value` изменяет ближайшую лексически видимую mutable binding. Повторное объявление в одной области — ошибка. Внешнее имя может быть затенено локальным объявлением, если правила текущей области допускают shadowing.

Присваивание не меняет binding identity. Новое объявление создаёт новую привязку. Resolver различает одинаковые имена из разных областей.

Каждый block вводит дочернюю lexical scope. Функция захватывает окружение места объявления. Параметры функции — локальные immutable bindings. Каждая итерация `each` получает свежую область; тело `loop while` выполняется в дочерней области каждой итерации.

Правило захвата изменяемого значения должно определить, захватывается ли binding или snapshot. Действующее ядро использует lexical environment; native реализация обязана сохранить наблюдаемое поведение closure. Нельзя заменить closure копированием без доказанной семантической эквивалентности.

`craft name(parameter, ...)` объявляет функцию. Вызов вычисляет callee первым, затем аргументы слева направо. `yield expression` немедленно завершает текущую функцию; `yield` без выражения возвращает `nothing`. На уровне модуля `yield` недопустим.

Универсальные generics, overload, variadic ABI и async не обещаются действующей v1. Параметры, типы, возвращаемое значение, эффекты и calling convention должны быть представлены общей моделью для resolver, type checker и backend.

`when condition { ... } otherwise { ... }` выбирает ветвь; `each name in collection { ... }` перебирает значения; `loop while condition { ... }` повторяет тело, пока условие истинно. Break/continue вне действующей grammar v1 до отдельного контракта. Циклы должны иметь предсказуемый порядок и общий execution budget.

## 7. Значения, операторы и ошибки

Действующая модель значений включает integers, finite floating-point, booleans, text, lists и `nothing`. Boolean не является числом. Арифметика требует numeric operands; сравнение порядка принимает совместимые пары чисел либо текстов; equality использует same-runtime-type equality. `++` соединяет текст. Недопустимые комбинации завершаются явной ошибкой, а не скрытым coercion.

Целевая типовая библиотека может включать `bool`, `i8`, `i16`, `i32`, `i64`, `u8`, `u16`, `u32`, `u64`, `f32`, `f64`, `text`, `unit`, `list<T>`, `array<T,N>`, `slice<T>`, `Result<T,E>`, `Option<T>` и составные пользовательские типы. Перечень — цель, не заявление о поддержке каждого типа. Для каждого типа задаются ширина, выравнивание, операции, ownership и ABI representation.

Floor division и modulo используют floor-based sign convention: (-7 // 3 = -3), (-7 % 3 = 2), (7 // -3 = -3), (7 % -3 = -2).

[
a = (a // b)cdot b + (a % b), quad b 
e 0.
]

Читается: «Число a равно целой части вниз от деления a на b, умноженной на b, плюс остаток, при условии, что b не равен нулю». Остаток согласован с делителем. Это инвариант тестирования целочисленных операций.

Деление на ноль, invalid operands, выход за диапазон, не конечный floating result и quota violation диагностируются. Поведение host language не может становиться правилом Reaper автоматически.

`and` и `or` выполняются с short-circuit и возвращают operand value, а не coercion в boolean. `a and b` возвращает a, если a falsey, иначе вычисляет b. `a or b` возвращает a, если a truthy, иначе вычисляет b. Правая часть может быть не выполнена; это проверяется fixture-ами с observable или потенциально ошибочной правой частью.

`emit expression` вычисляет выражение один раз и отправляет форматированное значение в output sink. Отображение типов стабильно. Locale не должна менять machine-readable числа, JSON envelope, diagnostic code или bytecode. Для машинного и пользовательского вывода применяются раздельные форматы.

Ошибки parse, compile, type, runtime, resource limit, I/O и ABI — разные категории. Публичная функция должна возвращать `Result<T,E>` или эквивалентный явный результат, а не скрытую глобальную переменную ошибки. Аварийная остановка допустима только для нарушения внутреннего инварианта.

Целевые комбинаторы могут включать `map_ok`, `map_err`, `zip3_ok`, `fold` и `split_limit` после согласования типов и семантики. Имена не становятся частью grammar или stdlib до реализации и тестов.

## 8. Типовая система

Типовая система снижает класс ошибок, обнаруживаемых до выполнения, но не скрывает динамические интеграционные границы. Её свойства: soundness для объявленного подмножества, явный unknown boundary, согласованность с IR и ABI, детерминированный inference, устойчивые diagnostics и отсутствие неявных опасных преобразований.

Тип определяет множество значений, операции, layout, alignment, ownership, lifetime constraints и ABI representation. Совместимость отличает identity, widening, explicit checked cast, lossy conversion, rejected cast и динамический `Any`. До утверждения numeric promotion предпочтителен точный тип или явное преобразование.

Generic constraint задаёт синтаксис, условие, алгоритм проверки, diagnostic code и стратегию специализации/monomorphization. Открытые типы имеют отдельные правила завершения и ограничения специализации.

Составные `struct`, `enum`, tuple, record и tagged union требуют точного layout, alignment, приватности полей, equality, serialization, lifecycle, IR representation и ABI passing convention. Изменение порядка полей или discriminant может ломать ABI.

Каждый обязательный узел Typed AST содержит `kind`, `type`, `binding_id`, `effects`, `span`, `value` и `children` либо версионированные аналоги. Имя должно быть resolved либо явно unknown. Структурная проверка schema не равна sound type inference. В текущем репозитории schema и Reaper-authored structural validator существуют; полноценный producer и coverage всех lexical scopes ещё являются миграционным контуром.

## 9. Эффекты и полномочия

Целевой каталог эффектов может включать `pure`, `alloc`, `filesystem.read`, `filesystem.write`, `network.connect`, `network.send`, `process.spawn`, `clock.read`, `device.read`, `device.write`, `thread.spawn`, `sync`, `ffi.call`, `unsafe.memory`, `logging` и `telemetry.local`. Это проектный каталог, не объявление всех API реализованными.

Функциональный контракт описывает типы и эффекты. Effect checker распространяет эффекты по вызовам. Чистая функция не может получить filesystem или network authority из окружения. Неизвестный effect трактуется консервативно. Оптимизатор не удаляет и не переставляет effectful вызов как pure expression.

Capability передаётся явно, проверяется на границе, имеет owner, scope, generation и revoke rule для долгоживущих полномочий. Неизвестный capability bit отвергается. Вложенный вызов не расширяет права молча. Отсутствие полномочия приводит к отказу до внешнего действия.

Обычное выражение не имеет implicit filesystem, network, process, clock или physical-device access. FFI остаётся opt-in, использует версионированный ABI и trusted library path. `unsafe`, если появится, маркирует проверяемый участок, но не разрешает произвольные host operations.

## 10. Память, владение и lifetime

Целевой systems profile отделяет управляемые значения от низкоуровневой памяти. Значение высокого уровня не превращается в raw pointer незаметно. Raw pointer ограничивается unsafe/region boundary и проверяется до использования.

Модель определяет stack frames, размер стека, heap allocator, arena capacity, typed views, slices, region/lifetime, ownership transfer, borrowing, deterministic drop, pinning, DMA eligibility, alignment, address space, zeroization и allocation failure.

Для буфера указываются base, length, element size, alignment и допустимый range. Все размеры проверяются до обращения к памяти. Умножение count на element size проверяется на overflow.

[
0 leq offset leq length,qquad count leq length-offset.
]

Читается: «Смещение неотрицательно и не превышает длину; количество элементов не превышает длину за вычетом смещения». Эта форма безопаснее проверки `offset + count <= length`, где сложение может переполниться.

Arena предоставляет ограниченный блок объектов с общим временем жизни. Checkpoint/rewind допустим только в заданной политике; rewind не должен инвалидировать действующие ссылки. Fixed-block pool детектирует double-free, неверный index и устаревший handle через generation counter.

Borrow/region rules предотвращают use-after-free, dangling pointer, double ownership и несовместимый aliasing write. Определяются immutable/mutable borrow, reborrow, escape, FFI transfer и cleanup. `no_alloc` является type/effect property, а не комментарием. IRQ-safe код не блокируется и не выделяет память. DMA buffer имеет направление, alignment, размер и sync contract; декларация сама не запускает DMA и не получает физический доступ.

## 11. Модули, пакеты и стандартная библиотека

В действующем профиле есть `import` строкового пути, optional alias и `export`. Загруженные модули имеют изолированные области, кэшированные exports, dependency graph и cycle diagnostics. Полная package resolution, semver и registry — отдельная миграционная работа.

Целевой пакет содержит manifest, name, version, language ID, public modules, dependencies, lock data, target constraints, integrity hashes, license metadata и provenance. Locked dependency resolution воспроизводим. Lockfile фиксирует точные версии и checksum; registry не меняет сборку, пока пользователь явно не обновил lock.

Локальный cache — первичный источник для locked dependency. При достаточном локальном решении offline mode не выполняет network request. Registry выбирается явно и доверенно. Подпись, source и lock проверяются до распаковки. Archive extraction ограничивает общий размер, число файлов, глубину пути, symlink policy и compression ratio.

Стандартная библиотека организуется по предметным областям: числа, текст, коллекции, Result/Option, iterators, formatting, serialization, time, randomness, filesystem, network, concurrency, synchronization, platform capabilities и diagnostics. Ни один модуль не получает скрытый effect из-за расположения в stdlib.

Публичная функция сопровождается signature, precondition, postcondition, complexity note, resource limit, error model, examples, implementation status и conformance test. Алгоритмы не копируются без подтверждённого владельца и лицензии.

## 12. HIR, MIR, LIR и проверка IR

HIR сохраняет структуру исходной программы и типизированную семантику. MIR отражает CFG, значения, эффекты и переходы. LIR отражает target constraints, register classes, calling convention, layout, alignment, atomicity и instructions.

Между стадиями есть versioned schemas и deterministic serializers. IR node сохраняет source identity/span либо точный mapping. Удаление source/type/effect обосновывается и компенсируется source map.

В репозитории существует Reaper-authored `reaper.ir.v1` basic-block record: module, entry block, blocks и instructions. Его verifier проверяет schema tag, имя, уникальность block IDs, terminators, opcode, result type, half-open spans, часть operand arity и существование CFG successors. Это structural/CFG verifier текущей формы.

Он пока не доказывает типовую soundness, SSA dominance, use-def validity, ownership, effects, memory aliasing или эквивалентность native program. Python stack IR, `reaper.ir.v1` и native compiler internal lowering не должны называться одним IR. Общий IR заявляется только после общего producer, serializer, verifier и consumer pipeline.

Обязательные invariants: уникальность block/symbol IDs; существование CFG targets; корректный terminator в конце блока; dominance/use-before-definition; типы opcode operands; source span в source bounds; сохранение effects; согласованность memory access с ownership; ABI layout; verifier до/после pass; deterministic round-trip; fail-closed для unknown opcode и schema.

SourceMap связывает AST/IR nodes, source files, machine ranges и editor coordinates. Он поддерживает inline/macro expansion, synthetic nodes и imported modules, когда эти возможности реализуются. Каждое преобразование маркируется exact, derived или no-source mapping. Фиктивные координаты запрещены.

## 13. Оптимизатор и сохранение семантики

Для каждого pass указываются имя/версия, входной IR, preconditions, output, postconditions, effect scope, budget, verifier, golden fixtures и differential tests. Классы оптимизаций: constant folding, propagation, DCE, CSE, control-flow simplification, loop transforms, inlining, specialization, strength reduction, register allocation и target lowering. Реализуются только те, для которых доказаны инварианты.

Pure expression можно удалить, если результат не используется и выражение не может завершиться ошибкой по контракту. Вызов с возможной ошибкой, IO, allocation, synchronization или effectful behavior не является автоматически dead. Перестановка вычислений запрещена, если observable order меняется.

Критические semantics: вычисление слева направо; порядок callee/arguments; short-circuit; floor division/modulo; finite float; checked integer; output order; error order; effect sequence; lifetime/cleanup order.

Fixed-point pass manager имеет iteration/time budget. При превышении компилятор сообщает ошибку/предупреждение и сохраняет корректный не оптимизированный IR. Бесконечный optimizer loop недопустим.

## 14. VM, runtime и планирование

VM — отдельная реализация семантики Reaper, а не скрытый способ запускать host language. Контракт VM включает bytecode version, verifier, operand stack, frames, locals, function calls, value representation, heap, limits, errors, cancellation и scheduling policy. Bytecode проверяется до исполнения.

Runtime host предоставляет только объявленные effects и проверяет inputs, quotas и capabilities до вызова backend-а. Ошибка host operation отображается в typed Reaper error. Host не повторяет destructive call молча, не пропускает отказ авторизации и не логирует secrets.

Execution budget включает source bytes, token count, AST nodes, recursion, call frames, heap, allocation count, collection length, loop iterations, output bytes, open handles, external call duration и concurrent tasks. Каждый quota имеет units, defaults, maximum, override policy, error code и tests.

Cancellation имеет безопасные poll points и cleanup path. Отмена не должна оставлять caller-owned output в неопределённом состоянии. Side effects объявляют atomicity или partial-result behavior. Изоляционная остановка обязана освобождать ресурсы и не продолжать недоверенный код.

Для deterministic replay фиксируются inputs, semantic version, package lock, target, random seed, разрешённые clock inputs, event order и effect transcript. Replay воспроизводит контролируемые inputs, но не доказывает корректность внешнего устройства или сети.

## 15. Backend и target profiles

Backend принимает verified IR и target description; он не должен повторно парсить source или переопределять semantics. Contract включает feature support matrix, layout, integer/float rules, calling convention, stack, alignment, atomics, object format, debug info и runtime dependencies.

Текущая кодовая база содержит tree-walk compatibility runtime, Python-hosted bytecode VM, частичный Reaper-authored frontend pipeline и experimental native AOT subset. Native AOT ограничен scalar subset и не доказывает полное исполнение grammar v1. Reaper-authored compiler pipeline обрабатывает bounded straight-line набор, строит Typed AST/HIR/MIR для своего среза и проверяет IR; он не является полноценным object-code compiler.

Python tree-walk runtime — временная executable compatibility implementation и differential oracle, не семантическая власть и не желаемая final runtime dependency. Native C17 путь — bootstrap/migration track, не доказательство полного backend-а Reaper. Миграция каждого компонента проводится после parity, а не массовым удалением bootstrap кода.

Первым квалифицируется Pytyliki native execution bridge, затем target-specific scalar lowering и ABI tests. После этого можно оценивать LLVM, WASM, x86-64, ARM64, RISC-V и иные цели. Каждая цель имеет самостоятельную feature matrix и conformance result. JIT не обязателен в начале; он рассматривается после стабильного AOT/VM, diagnostics, source maps и cancellation.

ELF/PE/COFF/Mach-O, relocations, symbol resolution, linking, loader и entrypoint — отдельные deliverables. Наличие IR не означает object writer; scalar codegen не означает linker. Object writer проверяет sections, alignment, relocation types, symbol visibility и размеры до записи.

## 16. FFI, ABI и нативные вызовы

FFI — изолированная opt-in boundary. Внешний вызов фиксирует symbol, library, ABI version, calling convention, types, ownership каждого argument, pointer lifetime, thread safety, error mapping и side effects.

C ABI не является переносимым serialization format: C structures имеют padding и могут различаться по платформам. Wire format использует fixed-width fields, endian rules, offsets и versioned records. Нельзя сериализовать pointer, `size_t` или compiler-specific struct layout как межпроцессный контракт без отдельного стандарта.

Для caller-owned buffers обязательны: проверка входной длины; отсутствие записи за capacity; отсутствие удержания pointer после sync call без lifetime registration; определённое состояние output при ошибке; безопасная обработка короткого/пустого buffer; overflow checks для размера и pointer arithmetic; правило reserved fields.

## 17. Диагностика и developer experience

Целевая diagnostic record включает code, severity, source identity, primary span, message, related spans, notes и fix-its. Code стабилен и машиночитаем; текст локализуется и не является API identifier.

Lexer/parser/type/runtime errors имеют отдельные категории. Diagnostic catalogue содержит code, severity, condition, origin, span, explanation, safe fix, invalid example, corrected example и test. Старый code не получает новую семантику без migration/major version.

LSP использует Semantic Core: CLI и IDE должны разделять resolver/type semantics. Incremental document model учитывает revision/cancellation; старый response не изменяет новое состояние. UTF-16 позиции LSP переводятся через SourceMap в byte spans. Completion не предлагает reserved syntax как ready feature.

DAP работает с source identity, frames, scopes, locals, breakpoints и stepping. Оптимизированная переменная отображается как optimized-out, а не заменяется вымышленным значением.

Formatter использует parser AST и сохраняет смысл. Нужны stable ordering, idempotence, comment preservation и явная alias policy. Он не добавляет неподдерживаемый синтаксис и не скрывает ошибки.

## 18. Безопасность и модель угроз

Reaper обрабатывает недоверенные source, imports, packages, plugins, host calls и, возможно, native code. Модель угроз включает большой файл, чрезмерную вложенность, циклические модули, злонамеренный package archive, неверный ABI buffer, подмену библиотеки, арифметическое переполнение и отказ внешнего ресурса.

Compiler защищается ограничением входа до декодирования/распаковки; depth limits; checked size arithmetic; rejection unknown schema/opcode; запретом выполнения source в static inspection; запретом загрузки plugin в list/inspect; отсутствием shell и сети в обычной компиляции; изоляцией archive extraction; проверкой source offsets; redaction секретов.

Driver installation, firmware update, MMIO, DMA, CPU register writes, process spawn, network send и privileged kernel entry не возникают из обычного выражения. Они требуют отдельного platform contract, capability, явного пользовательского выбора и fake backend tests там, где нет физической платформы.

Пакеты содержат provenance и hashes. Lockfile проверяется. Неизвестный origin не считается доверенным. Build scripts не запускаются автоматически. Подпись не заменяет review и не доказывает корректность кода.

Telemetry по умолчанию локальна или выключена. Отчёты не включают secrets, tokens, private paths и hardware identifiers без необходимости. Внешняя передача требует opt-in с описанием набора данных.

## 19. Тестирование и conformance

Нужны lexer token fixtures, parser positive/negative fixtures, AST goldens, resolver scope fixtures, type/effect fixtures, IR verifier tests, optimizer equivalence, VM/runtime tests, native ABI/layout, diagnostic/source-map, resource quota, deterministic replay, package reproducibility, LSP/DAP protocols, fuzzing и cross-repo checks.

Каждая новая функция имеет позитивный, отрицательный, граничный пример и контрпример, похожий на допустимый. Differential testing сравнивает stdout, return, error class/code, event order и side effects всех backend-ов, которые заявили её поддержку.

Нельзя выводить whole-language coverage из fixture count. Покрытие отчётно разбивается по feature inventory, semantic partitions, границам и backend matrix.

Fuzzer ограничивает размер входа и длительность теста. Генерация grammar строится из официальной версии. Crash triage сохраняет seed, source, compiler commit, target и environment. Корпус не содержит секретных или персональных данных.

CI выполняет быстрый набор на каждый PR, semantic corpus при изменениях языка, CTest/ABI для native слоя и cross-repo contract checks для общего ABI. CI не устанавливает драйверы и не меняет firmware. Toolchains pinned; среды тестирования объявлены.

Documentation examples проходят parser/runtime/backend в заявленном профиле. README синхронизируется с implementation status. Псевдокод помечен как псевдокод.

## 20. Формальная проверка и доказательства

Утверждение о корректности compiler transformation формулируется как точное математическое утверждение: предпосылки, модель программы, наблюдаемое поведение, relation входа/выхода, ограничения target и критерий результата. Тест не является доказательством математической теоремы; это конечное эмпирическое свидетельство.

Упрощённая relation:

[
Obs(P,I,E)=Obs(Compile(P),I,E).
]

Читается: «Наблюдаемое поведение программы P на входе I и окружении E совпадает с наблюдаемым поведением результата компиляции P на тех же входе и окружении». Формула применима только к объявленной области, где обе стороны определены, targets сопоставимы и наблюдаемые эффекты заданы.

Для formal compiler correctness нужны operational semantics, relation source/IR states, simulation theorem, правила divergence/termination, errors/effects и доказанные preconditions pass-ов. Без них допустима формулировка «покрыто тестами», но не «формально доказано».

Важная теорема проходит 20 этапов: постановка; сигнатура и язык; проверки областей/типов/кванторов; выбор аксиом; фиксация предпосылок; decomposition; перечень лемм; proof obligations; boundary cases; поиск counterexamples; выбор метода; вывод лемм; проверка переходов; полнота; независимая ревизия; машинная формализация при наличии proof system; проверка evidence; оценка применимости; ограничения; воспроизводимая публикация. Неприменимый этап обосновывается, а не имитируется.

## 21. Четыре слоя научного и инженерного каскада

### 21.1. Научно-эпистемический слой

Фиксирует, что известно, откуда и с какой надёжностью; задаёт контрпример, способный опровергнуть тезис. Для каждого архитектурного утверждения сохраняются evidence, assumptions, uncertainty, scope и falsification route. Различаются факт реализации, тестовый результат, проектное решение, гипотеза и желаемое состояние.

### 21.2. Математико-формальный и вычислительный слой

Охватывает grammar, типы, operational semantics, IR invariants, ресурсы, ABI layout, сохранение поведения, детерминированность и complexity. Для математических записей применяется «формула + чтение прописью»: сначала корректная формула, затем словесное чтение и пояснение обозначений, диапазонов, условий и кванторов.

### 21.3. Предметно-профессиональная профилизация

Работы разделяются на профили: language/compiler; runtime/VM; OS/platform ABI; numerical computing; security; developer tools; documentation; packaging/release. Профиль определяет экспертизу, gate-ы и evidence. Native ABI оценивается соответствующими layout/concurrency tests, а IDE — usability/protocol tests; общий contract связывает их.

### 21.4. Этико-коммуникативный слой

Заявления точны и воспроизводимы. Нельзя обещать неподтверждённую платформу, абсолютную безопасность, универсальную производительность, полную совместимость или доказательство без свидетельства. В отчёте разделяются «готово», «частично», «цель», «не проверено» и «отвергнуто».

### 21.5. Многомерная оценка

Для ревизии применима матрица независимых измерений: correctness, completeness, safety, determinism, compatibility, performance, extensibility, modularity, observability, maintainability, documentation, ergonomics, portability, resource discipline, supply chain, CI, provenance, recovery и testability. Каждая оценка ссылается на evidence. Суммарный рейтинг не заменяет обязательные gate-ы.

## 22. Ошибки, восстановление и отказоустойчивость

Для каждой ошибки определяются code, class, severity, detection point, span, state impact, recoverability, message и safe recommendation. После ошибки состояние runtime остаётся согласованным; partial output маркируется как partial.

Backend diagnostics не теряют source span. Если backend возвращает позицию IR, source mapping связывает её с исходником. ABI error отличается от общего runtime error; capability denial отличается от missing symbol; quota failure отличается от internal invariant violation.

Бесконечные retry запрещены. Retry policy ограничивается числом попыток и временем. Повтор разрешается только для идемпотентной операции либо при отдельном deduplication/request identity. Неидемпотентный effect нельзя повторять без безопасного контракта.

## 23. Производительность и измерения

Измерение начинается с baseline: hardware, OS, compiler build, target, power profile, workload, warm-up, repetition count, data size, correctness checksum и statistics. Одна скорость без описания входа и окружения не является универсальным обещанием.

Метрики: compile latency, peak memory, bytes allocated, IR size, execution throughput, tail latency, startup, package resolution, diagnostics latency и debugger overhead. Для каждой указываются единица, метод, повторы и variance. Сравнение выполняется на одинаковом workload.

SIMD включается только после проверки usable ISA с учётом состояния ОС; наличие CPU feature flag не доказывает безопасность вызова. Микрооптимизация без доказанной нагрузки не является целью. Усложнение принимается только при измеримом выигрыше без потери корректности.

## 24. Портативность и target profiles

Target profile задаёт architecture, OS, ABI, endian, pointer width, features, stack rules, atomics, alignment, page size, object format, loader policy и runtime restrictions. Платформа поддерживается после clean build, тестов и conformance именно на ней.

Portable source не зависит от случайного host runtime. Platform behavior изолируется адаптером. Backend может отвергнуть неподдерживаемую функцию с точной диагностикой. Cross compilation использует target description и не выполняет target-generated tool без разрешения.

## 25. Версионирование и совместимость

Версионируются язык/grammar, Semantic Core, Typed AST, IR/HIR/MIR/LIR, bytecode, package manifest/lockfile, stdlib API, ABI, diagnostics envelope, tooling protocol и target profile.

Patch исправляет bug без изменения заявленной семантики. Minor может добавлять совместимые возможности. Major меняет semantics/layout/compatibility и требует migration guide. Experimental feature имеет feature gate и не входит в stable profile до conformance.

Публичные имена проверяются по Ivan-VHS Naming Standard v1: предметная точность, ясность, отсутствие шаблонности, совместимость и возможность поиска. Переименование не ломает persisted identifiers и cross-repo contracts молча.

## 26. Документация и локализация

README является одновременно понятной точкой входа, проверяемым описанием, картой реализации, списком требований, командами запуска и границами поддержки. Specification отделяется от tutorial; tutorial проверяется тестами; API reference связывается с публичными symbols.

Поддерживаемые локализации используют единый glossary. Перевод не меняет keyword, grammar token, diagnostic code или ABI symbol. Термин не заменяется метафорой, которая изменяет технический смысл.

Документ содержит название/status/version, назначение, scope/non-goals, нормативные ссылки, архитектурную схему, команды, минимальную программу, grammar/semantics, maturity table, security/error model, test evidence, ограничения, migration и владельца файлов. Примеры имеют ID и проверяются в заявленном профиле. Псевдокод обозначается явно.

## 27. Процесс разработки и структура репозитория

Код группируется по слоям-владельцам: lexer/parser; semantic analysis; typed representation; IR; optimizer; VM/runtime; backend/ABI; modules/stdlib; tooling; fixtures; documentation. Общая логика не расползается между unrelated directories. Каждый public API имеет owner и migration path.

Изменение начинается с контракта и dependency map. Cross-repo update проверяет provider/consumer, schema, implementation, tests, docs, CI и compatibility. Независимые изменения выносятся в отдельные reviewable PR. Protected main не обходится прямой записью: branch → checks → PR → review → squash merge уполномоченным владельцем.

Conventional Commit выражает тип/предмет изменения. PR сообщает behavior, status, version, compatibility, resource budget, security impact и точные тестовые команды. Утверждение «всё завершено» без списка и фактических результатов недопустимо.

## 28. Матрица текущей зрелости

| Компонент | Статус | Подтверждённая граница | Что не следует заявлять |
|---|---|---|---|
| Semantic Core v1 | implemented specification | нормативный контракт текущего среза | полная спецификация будущих конструкций |
| Lexer/parser v1 | implemented for profile | grammar и lexer profile | полнота по token registry |
| Python tree-walk | compatibility implementation | reference behavior | финальный runtime |
| Python bytecode VM | partial/implemented path | VM над существующей stack IR | независимый от Python конечный runtime |
| Typed AST schema | specified/partial | schema и structural validator | sound full type checker |
| Reaper compiler pipeline | partial | bounded Reaper-authored pipeline | полноценный self-hosting compiler |
| Reaper basic-block IR | partial | record/schema/structural CFG verifier | единый Typed IR для backend-ов |
| Native C17 AOT | partial experimental | scalar subset | полная grammar parity |
| LSP/DAP | partial | сервисы/протоколы существуют | полная semantic parity |
| Package manager | missing/planned | целевые требования | offline locked package resolution |
| Pytyliki metric ABI | implemented for documented ops | opt-in native metrics bridge | общий compiler ABI |
| Reaper→Pytyliki native backend | specified target | ownership и migration gates | готовое native execution |
| LLVM/WASM/JIT | planned | направления | shipped backends |
| Formal correctness proof | missing | requirements for proofs | доказательство без formal evidence |

Статус обновляется после просмотра исходников, tests, workflows и успешной проверки. Дата документа не заменяет проверку нового commit.

## 29. Дорожная карта

### P0 — зафиксировать основу

1. Версионировать source identity, UTF-8 byte Span и SourceMap.
2. Расширить conformance на все действующие grammar productions.
3. Довести Typed AST producer и resolver до поддерживаемых scope.
4. Согласовать diagnostic envelope.
5. Установить integer overflow, float edge и text encoding rules.
6. Версионировать machine-readable contracts.
7. Проверять все producer/consumer shared verifier-ом.

### P1 — IR и native execution

1. Расширить IR до multi-function/multi-block CFG.
2. Добавить typed operands, binding identity, effects и provenance.
3. Формализовать use-def, dominance, memory и ownership invariants.
4. Согласовать отдельный Reaper→Pytyliki bridge proposal.
5. Выполнить ABI layout, ownership, bounds, error и failure tests.
6. Подключить native consumer только к verified IR.
7. Квалифицировать target profiles отдельно.

### P2 — язык и runtime

1. Реализовать resolver/type/effect system по полной grammar.
2. Расширить VM без зависимости от временного host execution path.
3. Добавить regions, borrow/lifetime и deterministic cleanup.
4. Создать package manager, lockfile, cache и offline resolver.
5. Завершить LSP/DAP/formatter semantic integration.
6. Довести self-hosting до повторяемого bootstrap.

### P3 — зрелая экосистема

1. Стандартизовать public library и release policy.
2. Добавлять backend-ы по реальной потребности.
3. Ввести reproducible build provenance.
4. Завершить cross-target conformance.
5. Публиковать performance baselines и ограничения.
6. Вводить macros/compile-time только с hygiene и resource budget.
7. Поддерживать совместимость и миграцию deprecated API.

## 30. Готовность новой функции

Для каждой конструкции проверяются: ASCII lexical spelling; минимальный пример; неверная форма; AST/span; name resolution; тип; effect/capability; evaluation order; control flow; ресурсы; IR round trip; verifier; semantic preservation; VM; native backend по заявленной матрице; ABI layout при FFI; debugger/source map; документация; CI на clean checkout.

Для каждого пункта указывается применимость. Неприменимый пункт обосновывается, а не пропускается.

## 31. Примеры действующего синтаксиса

### 31.1. Binding и reassignment

```reaper
make base := 12
vary total := base
change total := total + 8
emit total
```

Прочтение: «Создать immutable binding base со значением двенадцать. Создать mutable binding total, инициализировать значением base. Изменить total, прибавив восемь. Вывести total».

### 31.2. Функция

```reaper
craft square(value) {
    yield value * value
}
emit square(9)
```

Прочтение: «Объявить square с параметром value. Вернуть value, умноженное на себя. Вызвать square со значением девять и вывести результат». Поддержка backend-а определяется его feature matrix.

### 31.3. Условие

```reaper
make load := 72
when load > 80 {
    emit "high"
} otherwise {
    emit "normal"
}
```

Прочтение: «Создать load, равный семидесяти двум. Если load больше восьмидесяти, вывести high; иначе вывести normal».

### 31.4. Итерация

```reaper
each value in [2, 4, 6] {
    emit value
}
```

Прочтение: «Для каждого значения в списке два, четыре, шесть вывести текущее значение». Порядок обхода закрепляется контрактом коллекции.

### 31.5. Short-circuit

```reaper
emit 0 or 5
emit 1 and 7
emit false and (1 // 0 == 0)
```

Прочтение: «Вывести пять, потому что ноль falsey; вывести семь, потому что единица truthy; не вычислять правую часть третьего выражения, поскольку false уже определяет значение». Пример проверяет operand-valued boolean semantics.

## 32. Non-goals и запрещённые трактовки

Reaper не разрешает любую платформенную возможность автоматически; не скрывает незрелость реализации; не считает каждый token исполняемой конструкцией; не обещает native parity по одному fixture; не смешивает host C ABI и wire protocol; не считает fake backend физическим; не выполняет неизвестный source при inspection; не включает network/process эффекты по умолчанию; не импортирует syntax других языков ради сходства; не создаёт abstraction без инварианта; не измеряет зрелость только LOC или числом функций.

Синтаксис `->`, `|>`, generic declarations, struct/enum, async/await, unsafe blocks, raw pointers, macros, compile-time execution и package directives не являются действующим v1, пока не добавлены в versioned grammar/semantic contract и не проходят acceptance gate.

## 33. Глоссарий

**Source** — текст программы. **Token** — единица lexer. **AST** — синтаксическое дерево. **Resolver** — связывание имени с декларацией. **Binding identity** — идентичность конкретной привязки. **Typed AST** — AST с типами, binding, effect и span. **HIR/MIR/LIR** — уровни промежуточного представления. **CFG** — control-flow graph. **SSA** — форма единственного присваивания. **Span** — полуоткрытый диапазон source. **SourceMap** — отображение координат source и derived code. **Backend** — target implementation. **ABI** — двоичный контракт вызова/layout/ownership. **Wire format** — самостоятельный формат обмена. **Capability** — явное полномочие. **Effect** — наблюдаемое воздействие. **Conformance corpus** — набор проверок соответствия семантике. **Differential test** — сравнение нескольких реализаций. **Bootstrap compiler** — compiler для построения следующей версии себя. **Self-hosting** — реализация инструментов на самом языке. **Compatibility oracle** — временная реализация для сравнения. **Maturity status** — статус, подтверждённый свидетельствами.

## 34. Нормативные источники и карта реализации

Документ применяется вместе с:
- `docs/REAPER_SEMANTIC_CORE_V1.md` — текущая normative semantics;
- `language/semantic_core.v1.json` — machine-readable semantic contract;
- `docs/REAPER_LANGUAGE_GRAMMAR_V1.md` — implemented grammar profile;
- `conformance/README.md` и `conformance/manifest.v1.json` — seed conformance corpus;
- `docs/REAPER_SEMANTIC_CORE_MIGRATION_ROADMAP.md` — migration gates;
- `docs/COMPILER_PIPELINE_V1.md` — bounded Reaper-authored pipeline;
- `docs/REAPER_IR_V1.md` — existing IR и его ограничения;
- `docs/REAPER_PYTYLIKI_ONLY_TARGET.md` — target ownership;
- `docs/FEATURES.md` — краткая feature matrix;
- `docs/IVAN_VHS_NAMING_STANDARD_V1.md` — нормативный стандарт имён и совместимости.

Путь реализации проверяется в исходниках `reaper/lexer.py`, `reaper/parser.py`, `reaper/runtime.py`, `reaper/ir.py`, `reaper/vm.py`, `selfhost/`, `include/`, `src/`, `tests/`, `conformance/` и CI workflows. Указание пути не доказывает полноту функции: проверяются вызовы, tests и запуск.

## Приложение A. Полная проверочная карта lexer/parser/resolver

### A1. Lexer

1. UTF-8 decoder отвергает malformed sequence в согласованной форме.
2. Размер исходника ограничивается до дорогостоящей обработки.
3. Токены сохраняют исходное spelling и canonical kind.
4. Числа не принимают недопустимое частичное значение.
5. Строковые escapes имеют точную таблицу.
6. Незакрытая строка получает точный diagnostic.
7. Unicode positions согласованы между bytes и editor projection.
8. CRLF считается единым logical newline.
9. LF и standalone CR имеют отдельные fixtures.
10. Комментарии не меняют состояние lexer за пределами своего диапазона.
11. Чрезмерно длинный identifier ограничен или безопасно обрабатывается.
12. Повреждённый token не вызывает бесконечный scanner loop.
13. Каждый token span находится в source bounds.
14. Не-ASCII символы вне строк и комментариев отклоняются; UTF-8 payload сохраняется без изменения.
15. Неизвестный catalog token отвергается.
16. Повторная токенизация даёт идентичную последовательность.

### A2. Parser

1. Каждая grammar production имеет positive fixture.
2. Каждая неоднозначная production имеет boundary fixture.
3. Syntax error отличается от unsupported semantic feature.
4. Вложенные blocks дают детерминированное дерево.
5. Operators соблюдают precedence.
6. Associativity проверяется цепочкой из трёх operands.
7. Call callee и arguments сохраняют порядок.
8. Index expression сохраняет собственный span.
9. Список из одного значения отличается от grouping.
10. Empty list имеет определённое значение.
11. Newline после infix operator разрешён по явному правилу.
12. `=` не принимается как `:=`.
13. `otherwise` связывается только с корректным `when`.
14. Inline export принимает только задокументированные формы.
15. Yield вне функции отклоняется semantic validation.
16. Recovered AST маркируется invalid/incomplete.
17. AST round-trip сохраняет canonical meaning.

### A3. Resolver

1. Повторное объявление в одной scope диагностируется.
2. Shadowing внешнего имени тестируется.
3. Изменение ближайшей binding не меняет внешнюю binding.
4. Mutability проверяется по binding identity.
5. Неизвестное имя не становится host symbol.
6. Параметр функции локален.
7. Closure захватывает корректную lexical environment.
8. Каждая iteration binding имеет заданную lifetime.
9. Import не переписывает global namespace.
10. Cycle имеет stable diagnostic.
11. Export private symbol отвергается.
12. Resolver не зависит от случайного map order.
13. Binding IDs уникальны в compilation unit.
14. Диагностика сохраняет source provenance.
15. Incremental response не меняет более новую document revision.

## Приложение B. Полная проверочная карта типов, эффектов и памяти

### B1. Типы

1. Тип каждого поддерживаемого expression однозначен.
2. Boolean не проходит численную операцию.
3. Недопустимая arithmetic pair отвергается.
4. Нет implicit downcast.
5. Widening определён для каждой пары и версии.
6. Integer overflow унифицирован либо исключён из parity corpus.
7. NaN/infinity имеют закреплённое поведение.
8. Text comparison имеет установленную модель.
9. Несовместимое runtime type comparison отвергается или формально определён.
10. Index имеет допустимый type.
11. Length и capacity не смешиваются.
12. Call проверяет arity и parameter types.
13. Return совпадает с function result type.
14. `Any` остаётся видимой границей.
15. Generic constraint доказан либо feature отвергнут.
16. Composite layout закреплён schema и tests.
17. Typed AST несёт обязательные metadata.
18. Type checker сообщает uncertainty вместо выдуманного типа.

### B2. Эффекты

1. Pure function не получает внешние эффекты из caller context.
2. IO capability требуется явно.
3. Denial происходит до внешнего воздействия.
4. Unknown capability отвергается.
5. Effect сохраняется в IR.
6. DCE не удаляет effectful call.
7. CSE не объединяет различимые effects.
8. IO порядок совпадает с source semantics.
9. Native call декларирует effects.
10. FFI без opt-in запрещён.
11. Library не выбирается через недоверенный PATH.
12. Privileged capability имеет owner и scope.
13. Revoke имеет определённое поведение.
14. Authorization error не маскируется аргументной ошибкой.
15. При отсутствии grants внешние вызовы не выполняются.

### B3. Память

1. Allocation проверяет size и alignment.
2. Count × element size защищено от overflow.
3. Range validation не зависит от небезопасной суммы.
4. Index проверяется до доступа.
5. Borrow не переживает owner.
6. Mutable borrow исключает несовместимую запись.
7. Region не освобождается при активном borrow.
8. Arena rewind проверяет checkpoint generation.
9. Pool детектирует double-free.
10. Stale handle отвергается по generation.
11. Allocation failure возвращается явно.
12. no_alloc проверяется effect contract.
13. IRQ-safe код не вызывает blocking operation.
14. DMA descriptors проверяются до target backend.
15. Fake backend не объявляется physical backend.

## Приложение C. Полная проверочная карта IR, VM и optimizer

### C1. IR

1. Opcode имеет документированную signature.
2. Unknown opcode отвергается.
3. Terminator находится в конце block.
4. CFG targets существуют.
5. Value use проходит dominance validation.
6. Типы operands соответствуют opcode.
7. Effect metadata не теряется при lowering.
8. Source span принадлежит исходному модулю.
9. Serializer round-trip детерминирован.
10. Verifier запускается до codegen.
11. Verifier запускается после optimization.
12. Invalid IR не попадает на execution path.

### C2. Optimizer

1. Constant folding сохраняет floor division.
2. Trapping computation не сворачивается с потерей error semantics.
3. DCE удаляет только допустимые чистые операции.
4. Inlining сохраняет call order.
5. Loop transform сохраняет наблюдаемый iteration order.
6. Pass manager имеет бюджет.
7. Неудачная оптимизация сохраняет валидный pre-pass IR.
8. Все passes имеют preconditions и postconditions.
9. Debug/source mappings переживают lowering.
10. Оптимизированный и исходный результат сравниваются differential test-ом.

### C3. VM/runtime

1. Bytecode имеет version.
2. Bytecode verifier запускается до исполнения.
3. Stack underflow диагностируется.
4. Frame depth ограничена.
5. Unknown opcode отклоняется.
6. Function call проверяет arity.
7. Arguments вычисляются слева направо.
8. Short-circuit не исполняет правую ветвь по необходимости.
9. Output sink ограничивает bytes.
10. Heap quota ограничивает allocation.
11. Open-resource quota контролируется.
12. Cancellation имеет safe point.
13. Cleanup выполняется по контракту.
14. Runtime error не оставляет повреждённое состояние.
15. Replay детерминирован на фиксированных inputs.
16. VM/reference сравниваются общим corpus.
17. Backend difference явно перечислен в support matrix.

## Приложение D. Полная проверочная карта packages, tooling и ABI

### D1. Packages

1. Manifest schema versioned.
2. Package identity содержит name/version.
3. Lockfile фиксирует точные dependencies.
4. Offline mode не делает network requests.
5. Cache адресуется content identity.
6. Hash проверяется до использования.
7. Path traversal предотвращён.
8. Symlink policy явна.
9. Registry trust выбран явно.
10. Неподдерживаемый target выдаёт точный отказ.
11. Dependency cycle имеет диагностику.
12. Module не получает скрытый global state.
13. Export API документирован.
14. Удаление public symbol имеет migration.
15. Locked graph воспроизводим.

### D2. IDE/tools

1. CLI и LSP используют одинаковую grammar version.
2. Formatter сохраняет semantics.
3. Formatter идемпотентен.
4. LSP переводит UTF-16 в byte spans.
5. Incremental response проверяет revision.
6. Completion не рекламирует unsupported syntax.
7. Rename использует binding identity.
8. Hover отображает фактический type/effect.
9. DAP source mapping не выдумывает позиции.
10. Debugger помечает optimized-out значение.
11. CLI exit codes документированы.
12. Error catalog стабилен.
13. JSON output schema versioned.
14. Locale не меняет machine protocol.
15. Inspection не запускает source.

### D3. ABI/backend

1. Backend принимает только verified IR.
2. Target description проверяется.
3. ABI version проверяется до call.
4. Structure layout проверяется static asserts.
5. Ownership указано для каждого argument.
6. Borrowed pointer не удерживается за пределами call.
7. Buffer capacity проверяется.
8. Unknown flags rejected.
9. Return status отделён от diagnostic code.
10. Output on error имеет контракт.
11. Unknown target features не считаются available.
12. C ABI не используется как wire format без спецификации.
13. Pytyliki metric ABI не переименовывается в compiler ABI.
14. DABI64 Desktop Host отделён от native bridge.
15. Physical MMIO отсутствует без qualified backend.
16. Fake backend tests помечены.
17. Support matrix формируется по features.
18. CI запускает ABI layout checks.
19. FFI требует explicit opt-in.
20. ABI failure не запускает silent fallback.

## Приложение E. Измерения качества и зрелости

Каждое измерение оценивается независимо и имеет ссылку на evidence:

1. **Корректность.** Реализация соответствует письменному контракту.
2. **Полнота.** Все заявленные входы, исходы и ошибки покрыты.
3. **Безопасность.** Недоверенные входы и внешние границы проверены.
4. **Изоляция.** Сбой одного модуля не повреждает соседние.
5. **Детерминированность.** Порядок и output стабильны в заявленной области.
6. **Воспроизводимость.** Проверка повторяется на clean checkout.
7. **Наблюдаемость.** Ошибка несёт diagnosis и provenance.
8. **Совместимость.** Версии, ABI и schema проверяются.
9. **Расширяемость.** Новые возможности входят через явные extension points.
10. **Модульность.** У каждого модуля ясная ответственность.
11. **Портативность.** Платформы описаны testable profiles.
12. **Производительность.** Измерение учитывает workload и environment.
13. **Ресурсная дисциплина.** Память, время и concurrency ограничены.
14. **Документируемость.** API, examples и ограничения понятны.
15. **Тестируемость.** Есть positive, negative, boundary и failure fixtures.
16. **Обратимость.** Миграция имеет rollback либо transition period.
17. **Происхождение.** Источники пакета, кода и метрик известны.
18. **Эргономика.** Пользователь получает предсказуемый интерфейс и сообщения.
19. **Этичность.** Заявления соответствуют доказательствам.
20. **Поддерживаемость.** Код не опирается на needless abstractions и duplicated policy.
21. **Semantic coverage.** Покрытие рассчитывается по inventory, а не количеству тестов.
22. **IR safety.** Все producer и consumer соблюдают invariant set.
23. **Backend parity.** Сверяется только заявленное пересечение возможностей.
24. **Release hygiene.** Публичные артефакты соответствуют версиям и лицензиям.

## Приложение F. Профили владения подсистемами

| Профиль | Владелец | Вход | Выход | Основной отказ |
|---|---|---|---|---|
| Source/lexer | Reaper | UTF-8 bytes | tokens + SourceMap | malformed source/quota |
| Parser/AST | Reaper | token stream | canonical AST | syntax error |
| Resolver | Reaper | AST + module graph | bound symbols | unresolved/duplicate/cycle |
| Types/effects | Reaper | resolved AST | Typed AST | type/effect error |
| HIR/MIR | Reaper | Typed AST | verified IR | invalid lowering |
| Optimizer | Reaper | verified IR | verified optimized IR | pass/budget failure |
| VM | Reaper | verified bytecode | value/result + trace | runtime/quota error |
| Package manager | Reaper | manifest/lock | resolved graph | trust/compatibility error |
| Native primitives | Pytyliki | bounded typed request | caller-owned result | ABI/target/resource error |
| Platform adapter | Pytyliki | target capability | explicit operation | unsupported/denied |
| Diagnostics UI | Reaper | structured diagnostic | localized presentation | source-map failure |
| CI conformance | both | contracts + fixtures | evidence report | mismatch |
| Documentation | each owner | implementation facts | reviewed docs | stale/false claims |
| Release governance | each owner | tagged commits | versioned artifacts | incompatible contract |

## Приложение G. Поля feature record

Каждая функция языка или backend capability содержит: `id` — стабильный machine identifier; `name` — canonical public name; `owner`; `layer`; `introduced_in`; `status`; `syntax` либо явное `none`; `semantics`; `types`; `effects`; `resource_budget`; `diagnostics`; `compatibility`; `implementation`; `tests`; `ci`; `documentation`; `limitations`; `evidence_commit`.

Запись без implementation path не может быть `implemented`. Без тестового свидетельства статус остаётся `specified` или `partial`. Изменение статуса требует проверки source commit и test run, а не только редактирования JSON.

## Приложение H. Транзакция изменения семантики

1. Описать текущую семантику и мотивацию изменения.
2. Указать source examples до и после.
3. Определить breaking surface.
4. Обновить normative document.
5. Обновить machine-readable semantic contract.
6. Обновить grammar при изменении syntax.
7. Добавить positive/negative conformance fixtures.
8. Обновить reference path.
9. Обновить VM.
10. Обновить native backend или явно исключить его.
11. Обновить diagnostics и IDE.
12. Обновить stdlib/API.
13. Обновить migration notes.
14. Запустить весь corpus.
15. Проверить cross-repo contract.
16. Оформить PR с командами и результатами.

Нельзя менять только parser и объявлять новый синтаксис; менять semantics только в backend-е; считать старый corpus достаточным для новой функции.

## Приложение I. Release gate

Перед stable release проверяются Semantic Core, grammar profile, compiler pipeline, Typed IR verifier, VM/runtime, native support matrix, package/lock, diagnostics/SourceMap, LSP/DAP, stdlib API, security review, reproducible build, clean-checkout instructions, license/provenance, migration notes, performance evidence, localized docs, support matrix и unresolved issues.

Stable release не обязана содержать все target features этой спецификации. Она обязана точно перечислить поддерживаемое и исключённое.

---

## Заключительное правило

Reaper развивается от устойчивого действующего ядра к полной самостоятельной системе только проверяемыми шагами. Синтаксис принадлежит Reaper; нативные механизмы предоставляются Pytyliki через отдельный ABI; ни один компонент не присваивает чужую семантику или полномочия. Полнота — это согласованность контракта, исходников, тестов, CI и пользовательской документации, а не количество обещаний.


## Приложение J. Детализированные профили 14 подсистем

### R01. Lexer и SourceMap

**Владелец:** Reaper. **Область:** UTF-8 decoding, token spans, newline model, ASCII identifiers, UTF-8 string/comment payloads, numeric/string literal bounds. **Проверки:** token-by-token fixtures; malformed UTF-8; Unicode; CRLF/LF; maximum input; deterministic tokenization. **Gate:** функция остаётся `specified` или `partial`, пока все относящиеся к ней тесты не запущены на заявленных целях. Наличие документа, схемы или заголовка без работающего пути не является доказательством реализации.

### R02. Parser и AST

**Владелец:** Reaper. **Область:** implemented grammar, precedence, associativity, block structure, postfix calls/indexing, parser recovery. **Проверки:** grammar corpus; AST goldens; malformed nesting; unsupported-token rejection; round-trip serialization. **Gate:** функция остаётся `specified` или `partial`, пока все относящиеся к ней тесты не запущены на заявленных целях. Наличие документа, схемы или заголовка без работающего пути не является доказательством реализации.

### R03. Resolver

**Владелец:** Reaper. **Область:** lexical scopes, declaration order, shadowing, immutable/mutable bindings, closures, exports/imports. **Проверки:** duplicate definitions; unknown names; captured binding behavior; cycles; stable binding identifiers. **Gate:** функция остаётся `specified` или `partial`, пока все относящиеся к ней тесты не запущены на заявленных целях. Наличие документа, схемы или заголовка без работающего пути не является доказательством реализации.

### R04. Type/effect checker

**Владелец:** Reaper. **Область:** type inference, explicit Any boundaries, call arity, value compatibility, effect propagation and capability denial. **Проверки:** positive and negative type corpus; effects through call graph; unknown-type reporting; stable diagnostics. **Gate:** функция остаётся `specified` или `partial`, пока все относящиеся к ней тесты не запущены на заявленных целях. Наличие документа, схемы или заголовка без работающего пути не является доказательством реализации.

### R05. Typed IR

**Владелец:** Reaper. **Область:** typed operands, binding identity, effects, source identity, spans, multi-block CFG, verifier contract. **Проверки:** schema validation; dominance; use-def; effect preservation; malformed IR; deterministic round-trip. **Gate:** функция остаётся `specified` или `partial`, пока все относящиеся к ней тесты не запущены на заявленных целях. Наличие документа, схемы или заголовка без работающего пути не является доказательством реализации.

### R06. Optimizer

**Владелец:** Reaper. **Область:** constant folding, propagation, DCE, CSE, control-flow simplification, pass budgets. **Проверки:** pre/post verifier; semantic equivalence; evaluation-order fixtures; trapping arithmetic; optimizer timeout. **Gate:** функция остаётся `specified` или `partial`, пока все относящиеся к ней тесты не запущены на заявленных целях. Наличие документа, схемы или заголовка без работающего пути не является доказательством реализации.

### R07. VM/runtime

**Владелец:** Reaper. **Область:** bytecode format, frames, stack, values, host effects, quotas, cancellation and cleanup. **Проверки:** invalid bytecode; stack/frame limits; resource exhaustion; deterministic replay; compatibility differential. **Gate:** функция остаётся `specified` или `partial`, пока все относящиеся к ней тесты не запущены на заявленных целях. Наличие документа, схемы или заголовка без работающего пути не является доказательством реализации.

### R08. Modules/packages

**Владелец:** Reaper. **Область:** manifest, exports, dependency graph, lockfile, local cache, offline resolution and provenance. **Проверки:** cycle detection; lock reproducibility; corrupted hash; path traversal; offline build; version conflict. **Gate:** функция остаётся `specified` или `partial`, пока все относящиеся к ней тесты не запущены на заявленных целях. Наличие документа, схемы или заголовка без работающего пути не является доказательством реализации.

### R09. Standard library

**Владелец:** Reaper. **Область:** numeric/text/collection APIs, Result/Option, formatting, serialization, effect-gated host calls. **Проверки:** API contract tests; boundary values; resource budgets; localization invariance; compatibility checks. **Gate:** функция остаётся `specified` или `partial`, пока все относящиеся к ней тесты не запущены на заявленных целях. Наличие документа, схемы или заголовка без работающего пути не является доказательством реализации.

### R10. CLI/REPL

**Владелец:** Reaper. **Область:** check/run/repl/build/format commands, exit codes, machine output, config and cancellation. **Проверки:** command matrix; stable exit status; bounded output; broken pipe; clean checkout; no hidden effects. **Gate:** функция остаётся `specified` или `partial`, пока все относящиеся к ней тесты не запущены на заявленных целях. Наличие документа, схемы или заголовка без работающего пути не является доказательством реализации.

### R11. LSP/DAP

**Владелец:** Reaper. **Область:** incremental documents, UTF-16 projection, completion, rename, scopes, stepping and source maps. **Проверки:** protocol fixtures; stale revision rejection; cancellation; rename by binding ID; optimized-out variable. **Gate:** функция остаётся `specified` или `partial`, пока все относящиеся к ней тесты не запущены на заявленных целях. Наличие документа, схемы или заголовка без работающего пути не является доказательством реализации.

### R12. Native compiler

**Владелец:** Reaper + Pytyliki. **Область:** verified IR input, target selection, instruction lowering, frames, object output and diagnostics. **Проверки:** feature matrix; scalar parity; object validation; relocation checks; clean toolchain build. **Gate:** функция остаётся `specified` или `partial`, пока все относящиеся к ней тесты не запущены на заявленных целях. Наличие документа, схемы или заголовка без работающего пути не является доказательством реализации.

### R13. Native ABI

**Владелец:** Pytyliki. **Область:** fixed-width records, calling convention, alignment, ownership, caller buffers, status and diagnostics. **Проверки:** sizeof/alignof/offsetof; short buffers; version mismatch; invalid flags; output unchanged on failure. **Gate:** функция остаётся `specified` или `partial`, пока все относящиеся к ней тесты не запущены на заявленных целях. Наличие документа, схемы или заголовка без работающего пути не является доказательством реализации.

### R14. Security/supply chain

**Владелец:** оба. **Область:** sandbox boundaries, package trust, reproducible build, local-first behavior, telemetry and privileged effects. **Проверки:** threat review; archive fuzzing; offline installation; provenance checks; rollback; permission denial. **Gate:** функция остаётся `specified` или `partial`, пока все относящиеся к ней тесты не запущены на заявленных целях. Наличие документа, схемы или заголовка без работающего пути не является доказательством реализации.


## Приложение K. Матрица 38 независимых измерений зрелости

01. **Семантическая корректность.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
02. **Полнота грамматики.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
03. **Точность Span.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
04. **Точность SourceMap.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
05. **Soundness типизации.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
06. **Разрешение имён.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
07. **Явность эффектов.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
08. **Проверка capabilities.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
09. **Памятная безопасность.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
10. **Детерминированность.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
11. **Воспроизводимость.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
12. **Верификация IR.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
13. **Корректность оптимизаций.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
14. **Согласованность VM.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
15. **Native parity.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
16. **Устойчивость ABI.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
17. **Качество диагностики.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
18. **Интеграция IDE.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
19. **Качество formatter.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
20. **Безопасность package.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
21. **Offline-first режим.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
22. **Управление ресурсами.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
23. **Наблюдаемость.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
24. **Изоляция сбоев.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
25. **Портативность.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
26. **Измеримость производительности.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
27. **Эргономика.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
28. **Документированность.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
29. **Локализация.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
30. **Provenance.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
31. **Сопровождаемость.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
32. **Обратная совместимость.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
33. **Прозрачность ограничений.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
34. **Полнота негативных тестов.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
35. **Качество миграции.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
36. **Устойчивость CI.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
37. **Качество release.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.
38. **Управление deprecated API.** Оценка фиксирует проверенный commit, платформу, метод, границы и нерешённые дефекты. Значение «не проверено» не приравнивается к «не поддерживается» или «поддерживается частично». Каждый вывод связывается с исходником, тестом, workflow или зарегистрированным решением.

## Приложение L. Полный шаблон приёмки каждой функции

01. **Стабильный идентификатор и canonical name.** Поле заполняется конкретным артефактом или обоснованным `not_applicable`. Формулировка «готово» без ссылки на доказательство не засчитывается; отсутствие поля блокирует статус `implemented`.
02. **Определённый владелец и граница ответственности.** Поле заполняется конкретным артефактом или обоснованным `not_applicable`. Формулировка «готово» без ссылки на доказательство не засчитывается; отсутствие поля блокирует статус `implemented`.
03. **Версия source/semantic contract.** Поле заполняется конкретным артефактом или обоснованным `not_applicable`. Формулировка «готово» без ссылки на доказательство не засчитывается; отсутствие поля блокирует статус `implemented`.
04. **Синтаксис либо явное отсутствие синтаксиса.** Поле заполняется конкретным артефактом или обоснованным `not_applicable`. Формулировка «готово» без ссылки на доказательство не засчитывается; отсутствие поля блокирует статус `implemented`.
05. **Точные входные типы и ограничения.** Поле заполняется конкретным артефактом или обоснованным `not_applicable`. Формулировка «готово» без ссылки на доказательство не засчитывается; отсутствие поля блокирует статус `implemented`.
06. **Точные выходные типы и постусловия.** Поле заполняется конкретным артефактом или обоснованным `not_applicable`. Формулировка «готово» без ссылки на доказательство не засчитывается; отсутствие поля блокирует статус `implemented`.
07. **Правила вычисления и observable order.** Поле заполняется конкретным артефактом или обоснованным `not_applicable`. Формулировка «готово» без ссылки на доказательство не засчитывается; отсутствие поля блокирует статус `implemented`.
08. **Полный список effects и capabilities.** Поле заполняется конкретным артефактом или обоснованным `not_applicable`. Формулировка «готово» без ссылки на доказательство не засчитывается; отсутствие поля блокирует статус `implemented`.
09. **Ownership и lifetime каждого ресурса.** Поле заполняется конкретным артефактом или обоснованным `not_applicable`. Формулировка «готово» без ссылки на доказательство не засчитывается; отсутствие поля блокирует статус `implemented`.
10. **Ограничения времени, памяти и размера.** Поле заполняется конкретным артефактом или обоснованным `not_applicable`. Формулировка «готово» без ссылки на доказательство не засчитывается; отсутствие поля блокирует статус `implemented`.
11. **Стабильные diagnostic codes.** Поле заполняется конкретным артефактом или обоснованным `not_applicable`. Формулировка «готово» без ссылки на доказательство не засчитывается; отсутствие поля блокирует статус `implemented`.
12. **Точное отображение source coordinates.** Поле заполняется конкретным артефактом или обоснованным `not_applicable`. Формулировка «готово» без ссылки на доказательство не засчитывается; отсутствие поля блокирует статус `implemented`.
13. **IR representation и версия сериализации.** Поле заполняется конкретным артефактом или обоснованным `not_applicable`. Формулировка «готово» без ссылки на доказательство не засчитывается; отсутствие поля блокирует статус `implemented`.
14. **Verifier preconditions.** Поле заполняется конкретным артефактом или обоснованным `not_applicable`. Формулировка «готово» без ссылки на доказательство не засчитывается; отсутствие поля блокирует статус `implemented`.
15. **Verifier postconditions.** Поле заполняется конкретным артефактом или обоснованным `not_applicable`. Формулировка «готово» без ссылки на доказательство не засчитывается; отсутствие поля блокирует статус `implemented`.
16. **Позитивный conformance fixture.** Поле заполняется конкретным артефактом или обоснованным `not_applicable`. Формулировка «готово» без ссылки на доказательство не засчитывается; отсутствие поля блокирует статус `implemented`.
17. **Негативный conformance fixture.** Поле заполняется конкретным артефактом или обоснованным `not_applicable`. Формулировка «готово» без ссылки на доказательство не засчитывается; отсутствие поля блокирует статус `implemented`.
18. **Boundary fixture.** Поле заполняется конкретным артефактом или обоснованным `not_applicable`. Формулировка «готово» без ссылки на доказательство не засчитывается; отсутствие поля блокирует статус `implemented`.
19. **Failure/recovery fixture.** Поле заполняется конкретным артефактом или обоснованным `not_applicable`. Формулировка «готово» без ссылки на доказательство не засчитывается; отсутствие поля блокирует статус `implemented`.
20. **Backend support matrix.** Поле заполняется конкретным артефактом или обоснованным `not_applicable`. Формулировка «готово» без ссылки на доказательство не засчитывается; отсутствие поля блокирует статус `implemented`.
21. **Cross-repository contract.** Поле заполняется конкретным артефактом или обоснованным `not_applicable`. Формулировка «готово» без ссылки на доказательство не засчитывается; отсутствие поля блокирует статус `implemented`.
22. **CI command и фактический результат.** Поле заполняется конкретным артефактом или обоснованным `not_applicable`. Формулировка «готово» без ссылки на доказательство не засчитывается; отсутствие поля блокирует статус `implemented`.
23. **Documentation и migration guidance.** Поле заполняется конкретным артефактом или обоснованным `not_applicable`. Формулировка «готово» без ссылки на доказательство не засчитывается; отсутствие поля блокирует статус `implemented`.
24. **Evidence commit и residual risk.** Поле заполняется конкретным артефактом или обоснованным `not_applicable`. Формулировка «готово» без ссылки на доказательство не засчитывается; отсутствие поля блокирует статус `implemented`.

## 35. Профиль потоковой обработки и символьные триплеты

Расширение `reaper.stream-processing.proposal.v1` описано отдельно в [Reaper Stream Processing v1](REAPER_STREAM_PROCESSING_V1.md). Оно нормализует десять повторяющихся триплетов в десять типизированных стадий: `split_sync`, `window_reduce`, `merge_hash_normalize`, `invariant_guard_reset`, `snapshot_isolate`, `safe_read_fallback`, `bind_scoped_state`, `lyapunov_check`, `weighted_projection` и `output_gate_modular_map`.

Профиль предоставляет три формы записи — многострочный `|>` pipeline, декларативные `stage/let/ensure/yield` блоки и компактную цепочку `node -> node`. Все они должны сводиться к одному графу `reaper.stream-flow.v1`, а затем к проверенному типизированному IR. Это новый профиль, а не изменение текущей grammar Semantic Core v1; существующий pipeline-оператор `::` и текущие правила языка остаются без изменений до отдельного принятия новой версии.

Пустые резервные позиции являются metadata slots без runtime-семантики. Повторение десяти стадий означает повторение одного flow-cycle, управляемого явной политикой итераций, лимитов и отмены; само повторение текстового шаблона не добавляет новые операции.

Математический контур обязан различать численную оценку и доказательство устойчивости. Для проверки Ляпунова требуются модель перехода (x_{k+1}=F(x_k,u_k,w_k)), равновесие, область, кандидатная (V), её границы и условие на (Delta V). Для взвешенной проекции требуется положительно определённая метрика (W), согласованные размерности и проверка обусловленности. Модульный сдвиг — арифметическое отображение, а не шифрование. Boolean gate отделяется от числового результата по типам.

Нативный counterpart описан в Pytyliki: [Reaper Stream Native Primitives v1](https://github.com/Ivan-VHS/Pytyliki/blob/main/docs/REAPER_STREAM_NATIVE_PRIMITIVES_V1.md). Его статус — `specified`; существующий Pytyliki C11 ABI не меняется. Ни barrier/scheduler, ни общий stream runtime, ни формальная Lyapunov proof engine не объявляются реализованными этой документационной интеграцией.
