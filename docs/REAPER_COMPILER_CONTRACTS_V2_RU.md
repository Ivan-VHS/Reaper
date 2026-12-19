# Reaper — единые контракты компилятора v2

**Contract family:** `reaper.compiler-contracts/v2`  
**Status:** machine-readable successor contracts added; compiler-wide producer/consumer integration remains staged  
**Совместимость:** не изменяет замороженные `.rpr` Semantic Core v1, Typed AST v1 и basic-block IR v1.

## 1. Назначение

Документ объединяет типы, ошибки, диагностику, source map, Typed AST и IR в одну согласованную модель. Он закрывает разрыв между существующими разрозненными контрактами: Typed AST v1 с code-point spans, IR v1 со структурными блоками, Python stack IR, частичным type checker и native AOT-подмножеством.

Новые схемы находятся в `spec/language/`:

| Контракт | Идентификатор | Назначение |
|---|---|---|
| SourceMap | `reaper.source-map.v1` | UTF-8 byte offsets и source identity |
| Type Model | `urn:reaper:types:v2` | единое описание типов для AST, IR и backend |
| Diagnostic | `reaper.diagnostic.v2` | стабильная диагностика CLI/IDE/LSP/CI |
| Typed AST | `reaper.typed-ast.v2` | типизированное дерево с binding identity и effects |
| Canonical IR | `reaper.canonical-ir.v2` | межbackend SSA-представление |
| Stream Graph | `reaper.stream-graph.v1` | типизированный граф ограниченного потока |
| Macro Expansion | `reaper.macro-expansion.v1` | происхождение и hygiene-метки раскрытия |
| Incremental Build | `reaper.incremental-build.v1` | content-addressed граф компиляции |

Schema определяет форму данных. Она не доказывает dominance, корректность CFG, type soundness, effect inclusion, ownership или детерминизм. Эти свойства проверяет соответствующий Reaper verifier.

## 2. Единая модель типов

Type Model v2 использует рекурсивные типовые выражения, а не отдельные несовместимые таблицы типов для AST и backend.

Базовые категории:

- значения: `unit`, `never`, `bool`, целые фиксированной ширины, `f32/f64`, `char`, `text`, `bytes`;
- составные типы: именованные типы, кортежи, массивы, срезы, отображения и tagged unions;
- функции: типы параметров, результата и набор эффектов;
- параметризация: generic parameters с ограничениями;
- контролируемые обёртки: `Option<T>`, `Result<T,E>`, `Hollow<T>`;
- модели исполнения: `Stream<T>`, `Task<T>`, ссылки с mutability и region.

Правила типов:

1. Boolean не является числом.
2. Никаких неявных преобразований, меняющих точность, signedness или ownership.
3. Типы, размеры, alignment и layout target-independent IR не содержат платформенных догадок.
4. Target layout вычисляется отдельным target/ABI проходом.
5. `Any` разрешён только как явно обозначенная динамическая граница, а не как обход проверки.
6. Неизвестный тип не превращается в более конкретный по имени функции или содержимому строки.
7. Переполнение и арифметика должны иметь одну нормативную политику для каждого объявленного integer-типа до допуска backend.

### 2.1. Option, Result и Hollow — разные контракты

- `Option<T>` отвечает только на вопрос: есть значение или его нет.
- `Result<T,E>` отвечает: операция завершилась успешно со значением либо предсказуемо отказала с ошибкой.
- `Hollow<T>` — расширенная модель отсутствия с причиной и provenance. Это не ещё один способ представить ноль или пустую коллекцию.
- `Fault` — необработанная ошибка исполнения, которая не была возвращена как `Result` и не была безопасно обработана.
- `Diagnostic` — сообщение инструмента или компилятора. Диагностика не является runtime-значением и не подменяет `Result`.

Преобразование `Hollow<T> -> Option<T>` допустимо только как явная потеря причины отсутствия. `0`, `""`, `[]` и `nothing` не должны автоматически становиться одним состоянием.

## 3. Ошибки и диагностика

Ошибки разделяются по назначению:

| Сущность | Где используется | Поведение |
|---|---|---|
| `Result<T,E>` | ожидаемый отказ операции | вызывающий код обязан разобрать вариант |
| `Option<T>` | допустимое отсутствие | отсутствие не содержит причины |
| `Hollow<T>` | отсутствие с объяснением | хранит причину и происхождение |
| `Fault` | необработанный runtime failure | завершение текущего вычислительного пути |
| `Diagnostic` | lexer/parser/type checker/IDE/build | стабильный код, источник и span |

Diagnostic v2 задаёт поля:

- stable `code`, `stage`, `severity`, человекочитаемое `message`;
- `source_id` и полуоткрытый `primary_span`;
- `related` spans для связанного объявления/вызова;
- `notes` и машинно-применимые `fixes`;
- `syntax_profile` и `cause_code`, если они известны.

Код — контракт. Формулировка сообщения может улучшаться, но смысл уже выпущенного кода не меняется. Инструменты не должны разбирать текст ошибки регулярными выражениями, если доступен diagnostic ID.

Текущий `reaper.diagnostics.Diagnostic` уже унифицирует часть runtime/compiler сообщений, а diagnostic catalog содержит человекочитаемые пояснения. Diagnostic v2 стандартизует byte-span и fix-it interchange; это миграция, а не заявление о готовой полной parity.

## 4. SourceMap и позиции

Каноническая позиция — UTF-8 byte offset. Span — полуоткрытый интервал `[start_byte, end_byte)`.

- UTF-16 позиции LSP вычисляются из SourceMap при обмене с редактором.
- Code-point индексы текущего Python/bootstrap пути остаются legacy-координатой.
- Line/column — проекция для показа, не идентичность исходного участка.
- SourceMap привязывается к source_id и digest конкретного содержимого.
- CRLF, LF, много-байтовые символы и пустой последний ряд обязаны иметь golden fixtures.
- Запрещено вычислять byte offset из отображаемой колонки без исходного текста и SourceMap.

## 5. Typed AST v2

Каждый узел имеет:

- стабильный в пределах compilation snapshot `node_id`;
- `kind`, исходный `span` и список `children`;
- `inferred_type` или явное отсутствие результата анализа;
- `binding_id` для разрешённого имени;
- точный набор `effects`;
- `value/symbol/attributes` только для данных соответствующего узла;
- `origin` для source provenance и будущего macro expansion.

Resolver обязан назначать binding identity, а не оставлять backend искать имя повторно. Типизатор не изменяет входной AST: он создаёт новый immutable snapshot или возвращает диагностированный отказ. Узел, который не прошёл анализ, не должен выглядеть как полностью typed node.

## 6. Canonical IR v2

Идентификатор: `reaper.canonical-ir.v2`. Это successor interchange, а не переименование текущего `reaper.ir.v1`.

Форма:

```text
Module
  source_manifest[]
  type_table[]
  constants[]
  Function[]
    typed parameters[]
    return type + effects
    entry block
    BasicBlock[]
      block parameters[]
      Instruction[]
      one Terminator
```

IR использует стабильные ValueId/BlockId/FunctionId. Каждый операнд ссылается на параметр блока или на определённое SSA-значение. Слияние control-flow представляется аргументами блока; backend может преобразовать их во внутренние phi nodes.

Verifier обязан проверять:

1. уникальность ID и отсутствие dangling references;
2. один entry block и существование каждого successor;
3. ровно один terminator в конце каждого блока;
4. арность и типы аргументов на рёбрах;
5. definition-before-use и dominance;
6. opcode signature, operand/result types и function call signature;
7. соответствие effects декларации функции и вызывающего контекста;
8. balanced ownership/borrow/drop и корректность region;
9. корректные source origins;
10. resource budgets и допустимые target-independent операции.

Optimizer получает только проверенный IR и повторно отдаёт результат verifier. Любая оптимизация должна сохранять наблюдаемые эффекты, порядок, ошибки и ресурсные обязательства в пределах контракта.

## 7. Миграция без поломки v1

- Grammar/Semantic Core v1 остаются стабильными.
- Typed AST v1 остаётся legacy bootstrap interchange с code-point offsets.
- Basic-block IR v1 остаётся прежним структурным контрактом.
- Python stack IR не переименовывается в canonical IR.
- Адаптер v1 → v2 должен быть явным и обязан отмечать потерянные spans, binding IDs, types или effects.
- Нельзя объявлять v2 shipped, пока producer, verifier, serializer, CLI/LSP adapters и conformance corpus не объединены на одном пути.

## 8. Текущий структурный валидатор

В этой ветке добавлен Reaper-native модуль `selfhost/compiler_contracts_v2.rpr`. Он проверяет базовую форму Type Model v2, SourceMap v1, Diagnostic v2, Typed AST v2 и Canonical IR v2, включая обязательные поля, допустимые варианты, recursive type shape, byte-span bounds, unique effect names, entry block и форму terminator.

Для этого модуля добавлен `tests/test_compiler_contracts_v2.py` с положительными и отрицательными векторами. Это первый executable structural slice, а не подключение v2 к основному compiler pipeline. Он пока не проверяет SSA dominance, все use-def связи, полное сопоставление operand/result типов, effect inference, ownership/lifetime и source-origin parity. GitHub Actions для нового набора ещё должны подтвердить прохождение.

## 9. P0 acceptance gates

| Gate | Что должно быть проверено |
|---|---|
| Types | корректные и некорректные recursive type expressions; generic bounds; numeric width/overflow |
| Diagnostics | stable code, byte spans, related locations, fixes; одинаковый JSON в CLI и LSP |
| SourceMap | UTF-8 bytes, UTF-16 projection, CRLF, multibyte text |
| Typed AST | binding identity, inferred type, effects, source origin, immutable pass contract |
| Canonical IR | CFG, dominance, block args, opcode typing, effect/ownership verification |
| Differential | tree-walk, VM и каждый заявленный native feature set на одинаковом corpus |
| Compatibility | v1 fixtures остаются неизменными; adapter losses явно диагностируются |

Команды текущей базы остаются полезными для проверки имеющегося кода:

```sh
python -m reaper --check examples/flow.rpr
python -m unittest discover -s tests -v
make verify-all
```

Эти команды не означают, что новые v2 schemas уже встроены в production compiler. Они задают проверяемые следующие шаги.
