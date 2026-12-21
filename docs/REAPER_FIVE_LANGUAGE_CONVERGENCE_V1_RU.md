# Reaper — объединение возможностей C#, SQL, JavaScript, Rust и Swift

**Идентификатор:** `reaper.five-language-convergence.v1`  
**Версия:** 1.0.0  
**Дата:** 2026-12-09  
**Статус:** целевая спецификация и трассируемый каталог; новые конструкции не объявляются реализованными  
**Канонический язык:** Reaper (`.rpr`)  
**Совместимость:** grammar v1, Semantic Core v1 и существующий `::` остаются неизменными

## 1. Решение

В Reaper переносятся **возможности и инженерные модели**, а не чужие языки целиком. Reaper не превращается в пять синтаксисов под одним расширением и не запускает автоматически CLR, JavaScript engine, Rust compiler, Swift runtime или произвольную SQL-систему.

Цель — получить один цельный язык, в котором доступны:

- выразительная объектная и прикладная модель C#;
- реляционная модель данных и полный прикладной SQL-workflow;
- выразительные функции, замыкания, структуры данных и асинхронная композиция JavaScript;
- владение, заимствование, время жизни и нулевые по стоимости абстракции Rust;
- value semantics, протоколы, расширения и структурированная конкурентность Swift.

Едиными остаются lexer, parser, resolver, Semantic Core, типовая система, effects, Typed AST/HIR/MIR, диагностика и backend contracts. Новая возможность становится языковой только после сквозного пути:

`Reaper source → AST → type/effect/ownership checks → verified IR → lowering → artifact → execution/conformance tests`.

Наличие слова в каталоге токенов, документа, адаптера или внешнего компилятора не доказывает, что конструкция работает в Reaper.

## 2. Что уже есть и чего пока нет

Сверка выполнена с текущей веткой `main` репозитория на 2026-12-09.

| Область | Фактическая база | Что это не означает |
|---|---|---|
| Статическая типизация | Частичный консервативный AST type checker: базовые значения, списки, операторы, индексы, мутабельность, арность | Нет полной номинальной типовой системы, generic solver и типизированных границ всех модулей |
| Функции и модули | Действующие `craft`, лексические области, захват окружения, `import`/`export` | Не равны всей модели C#/JS/Swift и не доказывают полноту backend parity |
| Память и ресурсы | Heap/resource-handle/region foundations; opt-in FFI | Нет завершённого статического borrow/lifetime checker и общей модели move/drop |
| SQL/SQLite | Есть отдельная спецификация typed resource handles, SQLite и query contracts | Это архитектурная спецификация, не готовый SQL frontend/runtime |
| Rust | Используется как reference для ownership и системных абстракций; есть toolchain inventory | Само обнаружение `rustc`/`cargo` не означает Rust frontend или Rust-совместимый borrow checker |
| Swift | Есть собираемый Swift 6 package/тестовый мост через C ABI | Это отдельный interoperability fixture, не Swift ABI, не Swift frontend и не перенос Swift runtime в Reaper |
| C# и JavaScript | Их идеи уже пересекаются с общим polyglot capability layer | Отдельные C# и JS компиляторы/движки в Reaper не подтверждены |

В частности, документация `POLYGLOT_CAPABILITY_LAYER.md` честно помечает generics, ADT, traits, language-level async, ownership checker и macro system как незавершённые. Новый каталог сохраняет ту же строгость статусов.

## 3. Единое ядро возможностей

### 3.1. Типы и данные

В одном Reaper type system должны сосуществовать:

- fixed-width signed/unsigned integers, floats, bool, char, bytes, strings;
- tuples, arrays, slices, vectors, maps, sets, queues и typed buffers;
- `struct` с value semantics;
- `enum`/sum types с payload и проверкой исчерпывающего `match`;
- `record`-подобные неизменяемые data values с structural equality;
- `class`-подобные reference values только с явным reference/ownership contract;
- function types, closures, generic types, opaque types и aliases;
- `Option<T>`, `Result<T, E>`, typed errors и nullable boundary values;
- номинальные и структурные constraints там, где они не создают неоднозначность.

Числовые ширины, overflow mode, layout, alignment, endian, ABI и преобразования определяются Reaper, а не поведением Python, CLR, JavaScript engine или текущего host CPU.

### 3.2. Generics, traits, interfaces и protocols

Единый механизм должен включать:

- параметрические функции, типы и модули;
- generic constraints и проверку ограничений;
- traits/protocols/interfaces с associated types и constants;
- extension implementations и контролируемое разрешение методов;
- compile-time monomorphization как default для системного профиля;
- явно включаемый dynamic dispatch/vtable для hosted-профиля;
- coherence rules, orphan restrictions, специализацию только с детерминированным разрешением;
- const generics для размеров массивов, страниц, пакетов, очередей и буферов.

C# interfaces, Rust traits и Swift protocols становятся тремя источниками требований к одной модели conformance, а не тремя несовместимыми подсистемами.

### 3.3. Функции, объекты и выразительность

Reaper должен получить:

- first-class functions, вложенные функции и escaping/non-escaping closures;
- явную capture policy для значений и ссылок;
- lambdas и частичное применение;
- record/object literals, destructuring и безопасный spread;
- computed properties, getters/setters и indexers с явной стоимостью;
- delegates/callbacks и типизированные events;
- pattern matching по значениям, типам, вариантам enum, tuples и структурам;
- итераторы, ленивые pipelines и генераторы с контролируемым состоянием;
- extension methods, операторные overloads по правилам coherence;
- compile-time metadata, attributes/annotations и генерацию bindings.

Mutable prototype chain JavaScript не копируется как неограниченный механизм изменения layout во время исполнения. Динамические объекты допустимы только в hosted/dynamic profile и остаются отделены от номинально типизированного core.

### 3.4. Ошибки и отсутствие значения

Нормативная модель — явные `Option<T>` и `Result<T,E>`, проверяемые переходы и typed error contracts. В hosted-профиле могут быть адаптеры к исключениям .NET/Swift/host APIs. Исключение не должно неявно пересекать FFI, kernel, interrupt, freestanding или realtime boundary.

Nullable reference annotations C# и Optional Swift отображаются в одну модель явного отсутствия. Не допускается смешивать null, false, 0, пустую строку и пустую коллекцию.

## 4. Заимствование из C#

Целевые возможности:

1. **Номинальная модель типов:** class/reference, struct/value, sealed/abstract contracts, records и immutable records.
2. **Object-oriented contracts:** interfaces, explicit/implicit conformance, composition, visibility, constructors и deterministic initialization.
3. **Generics:** constraints, variance там, где она формально безопасна, generic methods и generic collections.
4. **Properties и indexers:** вычисляемые свойства, read-only/write-only ограничения, observers и checked index access.
5. **Delegates и events:** типизированные callbacks, subscribe/unsubscribe, lifecycle ownership и отсутствие скрытых retain cycles.
6. **LINQ-подобная композиция:** `where`, `select`, `select_many`, `group_by`, `join`, `order_by`, агрегаты и lazy query plans. Основа — общие Reaper iterators/query IR, не копия LINQ runtime.
7. **Pattern matching:** type/shape/enum/tuple matching, guards и compile-time exhaustiveness.
8. **Async и Task model:** typed futures/tasks, cancellation, deadlines, task groups и explicit executor.
9. **Attributes и reflection:** прежде всего static metadata и compile-time inspection; runtime reflection только в разрешённом hosted profile.
10. **Span/Memory-подобные views:** stack/region-backed slices, bounded spans, pinning и проверка aliasing.
11. **Expression trees и source generation:** только как проверяемые IR/AST transforms с deterministic build inputs.
12. **Совместимость ошибок и .NET:** узкий host adapter через versioned C ABI/IPC, а не CLR внутри системного ядра.

C#-комфорт не должен означать автоматический GC во всех профилях, скрытое boxing, reflection или неявную загрузку assemblies.

## 5. Заимствование из SQL

SQL становится полноценной типизированной data/query подсистемой Reaper, а не строками, передаваемыми в `exec`.

### 5.1. Реляционная модель и запросы

Нужны все базовые семейства операций:

- schema definition/change: tables, columns, keys, constraints, indexes, views;
- data manipulation: insert, update, delete, merge/upsert;
- projection, filtering, ordering, offset/limit;
- inner/left/right/full/cross joins и correlated joins;
- group-by, having, aggregate functions и grouping sets;
- CTE и recursive CTE;
- window functions, partitions, frames и ranking;
- union/intersect/except и set semantics;
- subqueries, exists/in, scalar и lateral queries;
- prepared statements, typed parameters и typed row results;
- explain/query-plan inspection и оптимизация порядка операций.

### 5.2. Транзакции и целостность

Требуются:

- ACID transaction contract;
- begin/commit/rollback/savepoint;
- уровни isolation и явное описание конфликтов;
- foreign keys, uniqueness, checks, not-null и exclusion constraints;
- optimistic/pessimistic concurrency contracts;
- indexes, partial/covering indexes и migration planning;
- deterministic schema migration, versioning и rollback metadata;
- triggers/stored routines как adapter-bound features с явными effects.

### 5.3. Расширенные данные

Отдельно специфицируются JSON/JSON path, full-text search, temporal data, spatial types, binary/blob values, generated columns, views/materialized views и database-specific extensions. Диалект PostgreSQL, SQLite, MySQL и других провайдеров не может незаметно менять Reaper type semantics.

### 5.4. Безопасность

Все запросы параметризуются. Интерполяция строк в SQL запрещена в безопасном API. Schema, database, transaction и row handles имеют ownership/lifetime contracts. Сетевое соединение и файл БД требуют соответствующих host capabilities. SQLite static-link profile — первый кандидат на vertical slice, но его реализация и conformance gate остаются отдельными.

## 6. Заимствование из JavaScript

Целевые возможности:

- closures, lexical scopes, first-class functions и higher-order functions;
- удобные object/record literals, destructuring, rest/spread и computed keys;
- maps, sets, iterables, iterators, generators и lazy pipelines;
- structural type inference и ограниченный dynamic `Value` для межсистемных данных;
- явные optional access/null-coalescing semantics без JS truthiness/coercion surprises;
- Promise/Future model, `async`/`await`, cancellation и structured task scopes;
- event-loop-compatible scheduler как один из hosted executors;
- ES-module-подобные import/export semantics без копирования модульной загрузки JS;
- JSON parsing/serialization, regular expressions, typed arrays и byte views;
- WASM/browser/server host bindings через capability-checked adapter;
- deterministic test scheduler и fake clock для async/event-driven тестов.

Не переносить в core: нестрогие coercions, неявное преобразование типов, `eval`, Function constructor, prototype pollution, доступ к глобальному объекту или ambient browser/Node APIs. Динамическая модель должна быть опциональным профилем с проверяемыми границами.

## 7. Заимствование из Rust

Это основной источник требований к безопасности системного кода:

- ownership и move semantics;
- shared/exclusive borrowing и aliasing guarantees;
- lifetimes/regions и escape analysis;
- deterministic destruction и cleanup CFG;
- `Option<T>`/`Result<T,E>` и exhaustive enum matching;
- traits, associated types/constants, generic constraints и const generics;
- monomorphization и zero-cost iterators/adapters;
- `no_std`-подобный `freestanding` профиль и разделение `core/alloc/hosted`;
- explicit `unsafe` blocks с локальным Safety Contract;
- raw pointers, FFI, `MaybeUninit`, pinning и layout contracts;
- atomics, memory orderings, Send/Sync-подобные concurrency contracts;
- async state machines, futures, cancellation-safe resource cleanup;
- hygienic macros/token-tree transforms и bounded const evaluation;
- target cfg/features и воспроизводимая компиляция.

Borrow checker обязан анализировать Typed HIR до lowering. Runtime generation handles не заменяют static lifetime checking. Unsafe не выключает все проверки файла: каждый unsafe operation обязан перечислять предусловия, инварианты и доказательство локального safety boundary.

## 8. Заимствование из Swift

Целевые возможности:

- value-first design: structs, enums, tuples и copy-on-write collections;
- protocols, protocol extensions, associated types и constrained extensions;
- generic constraints и type inference;
- Optional/Result и exhaustive pattern matching;
- closures с явной capture semantics;
- computed properties, property observers, key paths и indexers;
- property wrappers как compile-time transformation с проверяемыми правилами;
- async/await, task groups, cancellation и actors;
- Sendable-подобная проверка безопасной передачи значений между задачами;
- Codable-подобные schema-driven serialization contracts;
- result-builder-подобные DSL builders поверх typed AST;
- C interop через стабильный C ABI и versioned bridge.

ARC не копируется механически. Reaper использует единый ownership/resource model; reference counting может быть реализацией hosted backend, но не заменяет value semantics, borrow rules или deterministic cleanup. Swift ABI и его бинарная стабильность не являются ABI Reaper.

## 9. Предлагаемая поверхность Reaper

Синтаксис ниже — **предложение для grammar v2**, не исполняемый пример текущей grammar v1. Канонические слова Reaper сохраняются: `craft`, `make`, `vary`, `change`, `yield`, `emit`, `when`, `otherwise`, `each`, `loop while`; `::` остаётся pipeline-оператором.

```reaper
struct User {
    id: U64,
    email: String,
    active: Bool,
}

enum Lookup<T> {
    Missing,
    Found(T),
}

trait UserStore {
    craft find(id: U64) -> Result<Lookup<User>, StoreError>
}

query ActiveUsers from db.users {
    where active == true
    select { id, email }
    order_by email ascending
    take 100
}

async craft load_user(id: U64) -> Result<User, StoreError> {
    yield await UserStore.find(id)
}

transaction database main isolation serializable {
    db.users.insert(user)
    yield commit
}
```

Запись должна пройти parser, resolver, type checker, effect checker, ownership checker, typed IR verifier и runtime/backend conformance до появления статуса `implemented`.

## 10. Execution profiles и границы runtime

| Profile | Допустимая модель |
|---|---|
| `core` | Pure values, deterministic arithmetic, types, collections и functions |
| `freestanding` / `kernel` | No implicit allocator/GC/threads/exception runtime; explicit ABI and memory |
| `no_alloc` | Caller-owned fixed buffers/arenas; hidden heap allocation rejected |
| `hosted` | OS services only through declared host capabilities |
| `hosted_dynamic` | Explicit dynamic values and interop boundaries; isolated from core |
| `database` | Typed schema/query/transaction contracts; database capabilities required |
| `realtime` | Bounded execution, allocation and scheduling; no unbounded async or hidden locks |

Один и тот же Typed IR несёт типы, effects, ownership, lifetime, resource and target metadata. Backend обязан отклонить недоступную операцию; молчаливый fallback на CLR/Node/Python/GC/hosted runtime запрещён.

## 11. Межъязыковая интеграция

- C#/.NET: optional host adapter; versioned C ABI or IPC; no CLR in `core`.
- SQL engines: explicit database provider contracts; prepared statements and schema validation; no dynamic SQL string interpolation.
- JavaScript: browser/Node/WASM bindings behind explicit host capabilities; no ambient global APIs.
- Rust: native artifact and C ABI boundary; do not require Cargo or Rust runtime for Reaper-produced core artifacts.
- Swift: preserve the existing C ABI fixture as a host/client bridge; no dependency on Swift ABI from Reaper artifacts.

External toolchains are discoverable but are never installed or executed automatically. Adapter manifests must pin versions, targets, ABI, dependency closure, capabilities, limits, source maps, diagnostics and failure behavior.

## 12. Implementation sequence and acceptance gates

1. **Registry and semantic freeze:** stable IDs, source-language provenance, status, dependencies, diagnostics and positive/negative test requirements.
2. **Typed core:** nominal types, struct/enum/record, Option/Result, signatures, generics, traits/protocols and exhaustive matching.
3. **Ownership core:** move, borrow, lifetime, drop/cleanup CFG, regions, pinning, unsafe contracts and FFI soundness.
4. **Object and functional layer:** reference/value semantics, properties, closures/captures, delegates/events, iterators/generators and LINQ-style typed query composition.
5. **Concurrency:** Future/Task, async/await, cancellation, task groups, actors, bounded channels, executors and deterministic scheduler.
6. **Database vertical slice:** schema -> typed query -> parameters -> rows -> transaction -> SQLite provider -> native/runtime tests; dialect adapters afterward.
7. **Dynamic/web and host adapters:** bounded dynamic Value, JSON/regex/typed arrays, WASM/browser bindings, .NET and Swift host bridge contracts.
8. **Metaprogramming and maturity:** hygienic macros, static reflection, expression/IR transforms, deterministic builds and full backend parity.

For each feature the acceptance set includes parser-positive, parser-negative, type-positive, type-negative, effect allow/deny, ownership/lifetime negative cases where relevant, IR verifier, runtime tests, target build, reference/native differential fixtures, source maps and regression tests. A feature may be promoted independently; completion of one stage never implies completion of the whole language.

## 13. Explicit non-goals

- concatenating five foreign grammars into `.rpr`;
- embedding complete CLR, V8/Node, Rust, Swift or database runtimes into every Reaper program;
- implementing every platform framework/API as part of the language core;
- giving code ambient filesystem, network, process, reflection, database or hardware permissions;
- treating toolchain presence, documentation examples or parser acceptance as proof of execution support;
- silently changing grammar v1, Semantic Core v1, the meaning of `::` or existing program behavior.

## 14. Source of truth

- [Polyglot capability layer](POLYGLOT_CAPABILITY_LAYER.md) — existing maturity baseline.
- [Universal language expansion](REAPER_UNIVERSAL_LANGUAGE_EXPANSION_V1_RU.md) — full compiler, memory, runtime and target architecture.
- [Resource handles and SQLite](RESOURCE_HANDLE_IO_SQLITE_IR_RUNTIME_V1.md) — database/resource vertical-slice proposal.
- [Grammar v1](REAPER_LANGUAGE_GRAMMAR_V1.md) and [Semantic Core v1](REAPER_SEMANTIC_CORE_V1.md) — current executable language behavior.
- [Machine-readable crosswalk](../language/five-language-convergence.v1.json) and [schema](../schemas/reaper.five-language-convergence.v1.schema.json) — traceability of the five source profiles.

