# REAPER / MOST — 813 feature proposal IDs

The registry contains proposals and acceptance areas; it does not claim 813 implemented capabilities.

| IDs | Domain | Owner |
|---|---|---|
| 1–147 | original feature specifications | language/spec |
| 148–220 | REAPER extensions and exact MOST aliases | lexer/parser |
| 221–310 | types, contracts, mathematics | type system |
| 311–410 | streams, concurrency, memory | runtime |
| 411–510 | data, schemas, text, rules | standard library |
| 511–610 | safety, effects, capability policy | checker/runtime |
| 611–710 | tooling, tests, debugging, profiling | toolchain |
| 711–813 | host and system integration | adapters |

Stable IDs are never reused. Status: proposed → specified → implemented → tested, or deprecated. An implemented status requires source plus positive/negative acceptance tests.

### M1 — Frontend и source mapping
- Разобрать текущий lexer API и закрепить token/source-span контракт.
- Ввести AST для модулей, блоков, объявлений, функций и выражений.
- Добавить Pratt parser для приоритетов арифметики, сравнений и логики.
- Ввести понятные диагностики с исходной строкой/столбцом и тестами отрицательных случаев.
- Сохранить существующий синтаксис REAPER и оператор потока `::`; новые русские формы добавлять без ломки старых программ.

**Приёмка M1:** C17 build; unit tests на precedence, скобки, source spans, UTF-8 identifiers, malformed input; parser не исполняет код.

### M2 — Семантический мост MOST
- Канонические символы и локальные доменные словари.
- Именованные аргументы и ограниченный набор русских конструкций.
- Явные правила нормализации словоформ; неоднозначность — ошибка.
- Lowering MOST AST в общий REAPER AST/IR.
- Дифференциальные тесты эквивалентных русских и канонических фрагментов.

**Приёмка M2:** одна программа на двух языковых слоях даёт одинаковый IR digest и одинаковые результаты тестового evaluator.

### M3 — Типы и контракты
- Nominal/refinement types, Option/Result, ADT и exhaustive match.
- Размерностные типы времени, длины, частоты, массы и валют.
- Явные overflow/rounding policies; Decimal для денежных контрактов.
- Предусловия/постусловия и проверяемые инварианты.
- Только затем — интервальная арифметика, матрицы, тензоры и символьные выражения.

### M4 — Память, эффекты и конкурентность
- Ownership/borrow/regions и гарантированное освобождение ресурсов.
- Effect rows и capability-gated системные операции.
- Структурированные задачи, отмена, каналы, backpressure, дедлайны.
- Модель памяти и атомарные операции с заданным memory ordering.
- Никаких обещаний lock-free/zero-copy/real-time без платформенных тестов.

### M5 — Данные и безопасность
- Типизированные схемы, миграции, сериализация и bounded parsing.
- Безопасные SQL/HTML/shell контексты через параметризованные API.
- Untrusted input, секреты, audit, rate limits, SSRF/egress policies.
- Транзакционные изменения и явные политики частичного отказа.

### M6 — Инструментарий и интеграции
- Тестовый раннер, property-based и differential tests.
- Debug metadata, трассировка правил, профилирование latency/allocations.
- Типизированная конфигурация, события, клиенты сервисов и host adapters.
- CLI, документация и отчёт о готовности компонента.

## 5. Правила приоритизации 666 новых предложений

Каждое предложение получает:
- **ID** — неизменяемый номер;
- **kind** — syntax / type / compiler / stdlib / runtime / tooling / host;
- **layer** — конкретный владелец;
- **dependencies** — обязательные предшествующие контракты;
- **status** — proposed / specified / implemented / tested / deprecated;
- **target** — portable / native / WASM / browser / OS-specific;
- **effects** — memory, io, network, clock, crypto, process, unsafe;
- **acceptance** — исполняемые positive/negative tests и критерий производительности, если он заявлен.

Похожие пункты объединяются в одну реализацию с несколькими фасадными API, но сохраняют отдельные ID. Например, rate limiting в языке, API-клиенте и event runtime может использовать общий примитив, но каждый сценарий получает собственный контракт и тесты.

## 6. Жёсткие архитектурные решения

1. **Не делать 666 ключевых слов.** Ключевые слова нужны только для устойчивых грамматических конструкций. Большинство возможностей — типы, функции стандартной библиотеки, атрибуты, декларации или инструменты.
2. **Не делать MOST вторым runtime.** MOST — frontend/notation layer, а не отдельная машина исполнения.
3. **Не угадывать русский смысл.** Синонимы и падежи ограничиваются областью словаря; конфликтующие соответствия завершаются диагностикой.
4. **Не обещать статическое доказательство там, где его нет.** Динамические проверки маркируются как runtime checks; эвристики — как warnings.
5. **Не смешивать переносимое ядро с платформенными API.** OS, browser, WASM, SIMD, DMA, audio realtime и crypto получают target/capability gates.
6. **Не добавлять скрытые эффекты.** Часы, случайность, сеть, файлы, секреты, окружение и процессы объявляются явно.
7. **Не удалять Python compatibility oracle до parity.** C17 миграция считается завершённой только после differential conformance и CI на полном наборе поведения.
8. **Не считать каталог реализацией.** Статус implemented разрешён только при наличии кода, тестов и подтверждённого CI.

## 7. Текущая точка проекта

На ветке `feat/most-semantic-ir` имеется C17 lexer foundation и небольшой backend-neutral semantic IR с отдельным структурным verifier. Это фундамент для дальнейшего frontend, но пока не parser, не полноценный type checker и не исполняемый native compiler.

Следующий инженерный шаг — **M1: Parser + AST + Pratt expressions + source spans**. После него можно строить MOST resolver, не запирая проект в преждевременной морфологической эвристике.

## 8. Связанные документы

- `docs/MOST_LANGUAGE_SPEC.md` — базовая спецификация MOST.
- `docs/MOST_147_FEATURE_REGISTRY.md` — первые 147 предложений.
- `docs/MOST_IMPLEMENTATION_STATUS.md` — статус кода и acceptance gates.
