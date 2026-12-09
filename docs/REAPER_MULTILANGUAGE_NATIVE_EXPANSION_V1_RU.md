# Reaper — нативное расширение возможностей по моделям 14 языков

**Контракт:** reaper.multilanguage-native-expansion/v1  
**Статус:** инженерная карта; в этом increment добавляется native Typed IR v2 verifier. Остальные возможности включаются только после полного conformance-пути.  
**Язык:** Reaper, исходные файлы .rpr  
**Совместимость:** Semantic Core v1, grammar v1 и Typed IR v1 сохраняются без изменений.

## 1. Решение

Reaper развивается как самостоятельный компилируемый язык общего и системного назначения. Из C#, TypeScript, Go, Rust, Kotlin, Swift, PHP, SQL, Bash, Lua, Zig, Haskell, Erlang и Malbolge переносятся полезные модели типов, памяти, concurrency, query/process IR и host interop. Их грамматики и runtime не копируются: в Reaper остаются единые семантика, resolver, Type Core, IR и набор проверяемых backend-профилей.

Возможность считается внедрённой только при наличии непрерывной цепочки:

~~~text
.rpr syntax
  -> AST / source map
  -> name and type resolution
  -> effects / ownership / capability analysis
  -> typed IR
  -> verified lowering
  -> target backend / runtime
  -> positive + negative + differential tests
~~~

Запись в каталоге, schema, token table, документация или пример не доказывают runtime-поддержку.

## 2. Компиляторная архитектура

Целевая последовательность:

~~~text
UTF-8 source + stable SourceId
  -> lexer / canonical spans
  -> parser / versioned AST
  -> module and symbol graph
  -> constraints, type inference and specialization
  -> ownership / region / effect / capability checking
  -> Typed AST
  -> Canonical Typed IR
  -> CFG / SSA MIR
  -> verified optimization passes
  -> target LIR / ABI lowering
  -> object / bytecode / WASM emission
  -> link, load and qualified execution
~~~

Инварианты:

1. Semantic Core определяет смысл программы, а не конкретный backend.
2. Каждый backend получает уже проверенные типы, эффекты, порядок вычисления и ownership-факты.
3. Неизвестные операции, несовпадающие ABI и невыданные capabilities отклоняются до emission.
4. Источники и source spans сохраняются до диагностик и машинных диапазонов.
5. Оптимизатор не удаляет IO, volatile/MMIO, atomic, panic, synchronization и другие наблюдаемые эффекты.
6. Стоимость allocation, copies, task scheduling, bounds checks и FFI видна в typed/lowered IR.
7. Старые схемы не изменяются на месте: новые поля и правила получают следующую версию контракта.

### 2.1. Typed IR v2 overlay

Ветка расширяет уже существующий Canonical Typed IR v1 дополнительным контрактным слоем. V2 проверяет базовый v1, затем требует ровно одну function contract на каждую IR-функцию и ровно один value contract на каждый SSA value.

V2 фиксирует:

- отдельные множества наблюдаемых effects и выданных capabilities;
- эффекты на уровне функции и конкретного IR value;
- ownership tags: trivial, owned, shared borrow, mutable borrow и static;
- region identity для owned/borrowed non-scalar значений;
- флаги pure, async, actor, unsafe, FFI, no-panic и realtime;
- проверку соответствия effect → minimum capability → function grant → module grant;
- запрет эффектов, не включённых в module execution profile.

Это совместимый metadata overlay, а не замена v1 и не новый executable opcode set. Нынешняя реализация проверяет консистентность контрактов и валидность базового Typed IR. Она пока не доказывает move/borrow data flow, отсутствие aliasing, drop insertion, actor isolation или async scheduling. Для этого нужны producer, новые IR operations и path-sensitive analyses.

## 3. Что перенести из каждого языка

| Источник | Переносимые модели | Слой Reaper |
|---|---|---|
| C# | generics, records/value types, pattern matching, nullable analysis, async tasks, attributes | Type Core, constraints, metadata и structured task profile |
| TypeScript | structural typing, union/intersection types, control-flow narrowing, contextual inference, declaration contracts | статический Type Core и compile-time interface layer |
| Go | небольшие interfaces, goroutine/channel model, explicit errors, defer cleanup, deterministic packages | trait/interface checking, scheduler, message IR, cleanup scopes и package graph |
| Rust | ownership/move, shared/mutable borrows, lifetimes/regions, traits, ADTs, exhaustive match, hygienic macros, zero-cost generics | ownership checker, Region IR, trait solver, compile-time expansion |
| Kotlin | null safety, sealed hierarchies, extension functions, named/default arguments, structured coroutines | type checking, call lowering и task model |
| Swift | value semantics, protocol witnesses, associated types, exclusivity, actors, structured concurrency | Type Core, ownership analysis, witness tables и actor profile |
| PHP | named arguments, attributes, generators/iterables, web adapters | call AST, metadata, iterator protocol и отдельный hosted profile |
| SQL | typed query AST, schema-bound columns, parameterized values, transactions, query-plan IR | встроенный Query IR, schema resolver и db effect/capability |
| Bash | process graph, argv/env arrays, stdio descriptors, exit status, signals, pipeline resources | Process IR; только в hosted profile с process/io permissions |
| Lua | embedding ABI, host callbacks, coroutines, tagged dynamic values, sandboxed scripting | versioned embedding boundary и checked host-value adapter |
| Zig | comptime, explicit allocators, error unions, target-aware layout, C ABI | bounded const evaluator, allocator/region model и ABI lowering |
| Haskell | algebraic data types, type classes, parametricity, pure/IO separation, higher-order functions, explicit laziness | Type Core, trait solver, effect system и closure IR |
| Erlang | actors, immutable message passing, mailboxes, supervision trees, fault isolation | task/message runtime profile и supervision library |
| Malbolge | isolated esoteric instruction profile, deterministic interpreter, instruction fuel, memory sandbox | отдельный compatibility package; не часть ядра языка и не обычный native ABI |

## 4. Type Core

Целевая система должна включать фиксированные числовые типы и target-sized типы, bool/char/text/bytes, unit/never, Option/Result, tuples, records, tagged enums, arrays/slices, pointers, function types, closures, opaque handles и generic parameters.

Проверки типов включают:

- nominal identity для layout-sensitive native types;
- structural compatibility только для interface views, без неявного изменения ABI;
- union/intersection constraints и control-flow narrowing;
- sealed/enum exhaustiveness;
- traits/protocols/interfaces с associated types и compile-time witnesses;
- const generics и контролируемую monomorphization;
- явные числовые преобразования и target-independent overflow rules;
- nullability как часть статического типа.

Dynamic values из TypeScript/PHP/Lua не протекают в native ABI без tagged representation и проверенного adapter.

## 5. Ownership, регионы и память

Целевая модель сочетает move/borrow-подход Rust с value semantics и exclusivity Swift и явным выбором allocator из Zig:

- один owner для каждого owned resource;
- move делает прежнее использование недействительным;
- совместимые shared borrows или один exclusive mutable borrow;
- region/lifetime проверка до lowering;
- детерминированное освобождение на всех выходах из scope;
- явный allocator для heap/arena;
- layout, alignment, pointer provenance и atomic ordering входят в проверяемые контракты;
- raw pointers, union overlays, MMIO и DMA требуют узких unsafe scopes и соответствующих capabilities;
- freestanding, kernel и realtime профили не получают скрытых allocations или runtime startup.

Текущий v2 verifier проверяет ownership labels и region metadata, но не является полноценным borrow checker. Нельзя использовать флаг shared/mutable borrow как доказательство отсутствия конфликтующих ссылок: это будет подтверждено только после path-sensitive loan analysis и negative tests.

## 6. Effects и capabilities

Effects описывают поведение операции, capabilities — полномочия, разрешённые модулю/функции платформой. Это независимые множества.

Начальный vocabulary: alloc, panic, io, fs.read, fs.write, network, process, env.read, clock, random, db.read, db.write, unsafe, ffi, mmio, dma, spawn, message, blocking, gpu, task.

Правила:

- effect функции должен входить в module profile;
- требуемые capabilities функции должны быть выданы модулю;
- эффектный IR value не может расширять effect budget функции;
- каждый эффект требует минимальную capability;
- pure не совмещается с effect, capability, async, actor, unsafe или FFI;
- async требует task effect и scheduler capability;
- actor требует message effect/capability;
- unsafe и FFI требуют соответствующие effect/capability;
- no-panic отклоняет panic effect;
- realtime отклоняет allocation, blocking, process, network, DB и task/spawn.

## 7. Concurrency и отказоустойчивость

Одна проверяемая модель задач может обслуживать структурные coroutines и actor abstractions:

- structured task scopes и cancellation;
- bounded mailbox и типизированные immutable messages;
- await только в async-контексте;
- spawn/scheduling и message passing — явные effects;
- actor state изолирован, данные переходят по value/immutable-share контракту;
- supervision policy задаёт restart intensity, time window и shutdown budget;
- ресурсы thread/stack/mailbox ограничены target profile.

Go-style channels и Erlang-style supervision остаются библиотечными абстракциями поверх согласованной task/message семантики, а не двумя конкурирующими execution models.

## 8. SQL и Process IR

**SQL:** запрос строится как typed AST и Query IR. Идентификаторы таблиц/столбцов разрешаются по версии schema; значения становятся параметрами, а не конкатенацией SQL-строки. Query plan включает projection, filter, join, aggregate, order и transaction boundaries. Выполнение требует db.read/db.write и host-issued connection capability.

**Process:** shell orchestration выражается графом процессов с argv, environment, stdin/stdout/stderr descriptors, exit status, timeout, signal policy и ресурсными рёбрами. Shell command string не строится автоматически. Запуск процесса требует process capability; наследование environment opt-in.

## 9. Backend и execution profiles

Поддержка объявляется по комбинации target, ABI, IR opcode и runtime profile. Целевой порядок:

1. существующий host C17 bootstrap;
2. x86-64 direct object path с отдельными SysV, Win64 и DABI64 ABI contracts;
3. AArch64 и RISC-V target profiles;
4. verified WASM;
5. freestanding/firmware profile после allocator, panic, startup, linker и device-effect contracts.

C17 bridge или LLVM adapter может использоваться как временный codegen route, но не становится источником семантики. Несовместимый opcode/ABI/profile отклоняется до создания артефакта.

## 10. Матрица зрелости

| Возможность | Статус этого increment |
|---|---|
| Typed IR v1 | implemented в границах существующего verifier и ограниченного C17 backend |
| Native Typed IR v2 effect/capability verifier | partial: добавлены контракты и positive/negative C tests; source producer ещё не подключён |
| Ownership/region labels | partial: проверка metadata; не доказывает move/borrow exclusivity |
| Полный borrow/move checker и drop insertion | specified |
| Generics, trait/protocol solver, monomorphization | specified |
| Async task/actor runtime | specified; verifier проверяет только metadata flags |
| SQL Query IR и backend | specified |
| Process graph runtime | specified |
| Lua/PHP/TypeScript embedding adapters | partial foundation only; меж-runtime lifetime parity не доказана |
| Malbolge sandbox profile | specified |
| Direct ELF/COFF/Mach-O/WASM object writers | planned |

## 11. Очерёдность реализации

1. Подключить Typed AST producer ко всей существующей grammar и canonical SourceMap.
2. Генерировать v2 contracts из реального resolver/type/effect/ownership analysis.
3. Реализовать path-sensitive ownership, move, borrow, region и drop passes.
4. Добавить generic constraints, trait/protocol solving и monomorphization.
5. Расширить CFG/SSA MIR для calls, closures, aggregates, enums, match, async и actor messages.
6. Свести VM и native backend к одному verified IR consumer contract.
7. Добавить typed SQL Query IR и explicit Process IR как отдельные библиотеки/профили.
8. Ввести target-qualified object writers, relocations, ABI lowering, linker/loader tests.
9. Сохранять differential conformance для результата, ошибок, порядка вычисления, resource behavior и side effects на каждом backend.

Ни один статус specified/planned не повышается до implemented без clean-checkout positive, negative, boundary и runtime tests.
