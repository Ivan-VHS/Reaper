# REAPER — универсальное расширение языка и системная спецификация v1

**Идентификатор:** `reaper.universal-language-expansion.v1`  
**Статус:** архитектурное расширение / `specified`, не реализация  
**Область:** язык `.rpr`, Semantic Core, grammar, compiler, native backends, runtime profiles, standard library и target contracts  
**Совместимость:** сохраняет действующий `reaper.syntax/implemented-v1` и требует отдельного grammar/Semantic Core version для новых конструкций

## 0. Решение

Reaper развивается в полноценный универсальный компилируемый язык общего и системного назначения. На `.rpr` должно быть возможно реализовать:

- загрузчики, ядра ОС, подсистемы памяти, планировщики, системные вызовы и драйверы;
- firmware, embedded/MCU, realtime-контроллеры и аппаратные библиотеки;
- компиляторы, VM, линкеры, отладчики, IDE, CLI и developer tools;
- desktop, server, network services, databases и distributed systems;
- web/WASM, mobile, UI, graphics, game engines и multimedia;
- scientific computing, numerical software, data processing, AI/ML и GPU compute;
- библиотеки общего назначения и прикладные продукты.

Это не означает один универсальный runtime или одинаковые права для всех программ. Один Semantic Core предоставляет несколько строго разделённых execution profiles, target backends и библиотечных слоёв. Программа получает только те эффекты и capabilities, которые объявлены её профилем и разрешены платформой.

**Ключевое требование:** исходники языка и системных библиотек пишутся на `.rpr`; compiler должен уметь переводить канонический IR напрямую в target machine code/object. Временный C17 bridge допустим как миграционный backend, но не может быть обязательной семантической зависимостью Reaper и не считается завершённым native backend.

## 1. Источники истины и совместимость

Нормативный порядок:

1. Semantic Core и conformance corpus определяют смысл уже поддерживаемого `.rpr`.
2. `REAPER_LANGUAGE_GRAMMAR_V1.md` определяет точную грамматику `reaper.syntax/implemented-v1`.
3. Этот документ задаёт целевое расширение. Его примеры и конструкции не являются исполняемыми в v1, пока не добавлены в новую версию грамматики, семантики, IR, backend и conformance.
4. Нативный backend объявляет точный поддерживаемый срез. Успех reference runtime или VM не доказывает, что код может быть собран в native object.

Канонический синтаксис v1 сохраняется: `craft`, `make`, `vary`, `change`, `yield`, `emit`, `when`, `otherwise`, `each`, `loop while`, `::`, `++`, `import`, `export`, `as`. Оператор `::` остаётся pipeline-оператором; он не переиспользуется для пространства имён. `:=` остаётся оператором присваивания/инициализации.

Не вводить параллельную грамматику, в которой `fn`, `let`, `mut`, `return` или `|>` становятся альтернативной канонической поверхностью. Новые возможности добавляются в Reaper-стиле. Зарезервированное слово не становится рабочей конструкцией только из-за наличия в token catalog.

Любое несовместимое изменение получает новую версию grammar profile, Semantic Core, IR schema и при необходимости ABI. Автоматическое изменение смысла существующих программ запрещено.

## 2. Единая модель языка

### 2.1. Компиляционный pipeline

Нормативная целевая последовательность:

~~~text
.rpr source
  -> UTF-8 lexer + byte-accurate Span
  -> parser / canonical AST
  -> module and symbol resolution
  -> type, ownership, lifetime and effect checking
  -> Typed HIR
  -> canonical MIR / CFG / SSA
  -> verified optimization pipeline
  -> target-aware LIR
  -> Machine IR
  -> ELF / COFF-PE / Mach-O / WASM object emission
  -> linker and image validation
  -> executable artifact
~~~

Каждый этап версионируется, имеет входной и выходной schema, диагностику и golden tests. Backend не имеет права удалять эффекты, менять overflow semantics, обходить ownership constraints или терять source provenance.

### 2.2. Полнота как свойство связки

Полноценная возможность существует только при наличии полного пути:

`source syntax -> AST -> typed representation -> verified IR -> lowering -> artifact -> execution tests`.

Наличие token, документа, host validator, mock adapter или плана сборки само по себе не подтверждает рабочую языковую возможность.

### 2.3. Принципы

- Один смысл `.rpr` для reference implementation, VM, native CPU, WASM и будущих targets.
- Никаких неявных heap allocations, GC, runtime startup, exceptions или thread creation в `freestanding`/`kernel` профилях.
- Владение, время жизни, layout, ABI, эффекты и стоимость операций явно описаны.
- Неподдерживаемые конструкции отклоняются до codegen; fallback на hosted runtime запрещён.
- Низкоуровневые операции доступны через проверяемые типы и минимальные `unsafe`-границы.
- Высокоуровневые возможности строятся поверх той же семантики, а не образуют отдельный язык.

## 3. Типовая система — обязательное расширение

### 3.1. Примитивные типы

Требуется единый target-independent набор:

| Класс | Типы |
|---|---|
| Логический | `bool` |
| Знаковые целые | `i8`, `i16`, `i32`, `i64`, `i128`, `isize` |
| Беззнаковые целые | `u8`, `u16`, `u32`, `u64`, `u128`, `usize` |
| Вещественные | `f16`, `f32`, `f64`, `f128` где target поддерживает или библиотека эмулирует формат |
| Символы/текст | `char`, `str`, `String`, `Bytes` |
| Управление потоком | `()`, `Never` |
| Ошибки/опциональность | `Option<T>`, `Result<T, E>` |

Ширина `usize/isize` определяется target data layout. Целочисленные операции имеют зафиксированную политику: checked, wrapping или saturating. Никакое переполнение не зависит от оптимизации или host language. Преобразования между числовыми типами явные, если только безопасность и точность преобразования не доказаны компилятором.

### 3.2. Композитные типы

В следующей грамматике активируются полноценные декларации:

- `struct` — именованный record с фиксированным набором полей;
- `enum` — tagged sum type с вариантами и полезной нагрузкой;
- `union` — overlay layout только для явно unsafe/FFI случаев;
- type aliases и opaque types;
- tuples, fixed arrays `[T; N]`, slices, strings и byte buffers;
- function types, closures и function pointers;
- bitfield declarations с явно заданным порядком битов.

Target syntax proposal:

~~~reaper
struct MemoryRegion {
    start: PhysAddr,
    length: usize,
    kind: MemoryKind,
}

enum MemoryKind {
    Usable,
    Reserved,
    Firmware,
    Mmio,
}

make region_count: usize := 0
~~~

Typed bindings расширяют текущие объявления, не заменяя их:

~~~reaper
make page_size: usize := 4096
vary cursor: usize := 0
change cursor := cursor + page_size
~~~

В grammar v2 типизированная форма `make name: Type := expression` и `vary name: Type := expression` должна быть определена нормативно.

### 3.3. Layout и compile-time проверки

Нужны явные layout contracts:

- `repr(Reaper)` — стабильный layout текущего ABI;
- `repr(C)` — совместимый C layout;
- `repr(packed(N))` и `repr(align(N))` — только с проверкой alignment и безопасного доступа;
- field offsets, size, alignment, endian и bitfield order;
- `static_assert`, `size_of`, `align_of`, `offset_of`;
- linker-visible `section`, `symbol`, `export` и alignment declarations.

Драйверные дескрипторы, page tables, packet headers, firmware tables и FFI records не могут опираться на незафиксированный layout.

### 3.4. Generics, traits и специализация

Требуются:

- parametric generics для функций, типов и модулей;
- trait/interface contracts с проверкой на этапе компиляции;
- associated types и constants;
- const generics для размеров массивов, страниц, очередей и буферов;
- monomorphization как основной путь статической диспетчеризации;
- явный opt-in для dynamic dispatch/vtables;
- контролируемая специализация с проверкой coherence и отсутствия неоднозначности.

Пример целевой формы:

~~~reaper
craft copy<T: Copy>(source: Ref<T>, target: MutRef<T>) -> Result<(), CopyError> {
    ...
}
~~~

Generics в критическом коде должны позволять доказать размер, alignment и ABI каждого инстанцирования. Необязательная runtime reflection не входит в `no_runtime`.

## 4. Память, владение и безопасность

### 4.1. Модель владения

Компилятор должен реализовать статическую проверку владения и заимствования:

- у каждого owned value один владелец;
- move invalidates прежнее использование;
- shared borrows допускаются совместно;
- mutable borrow исключает aliasing, нарушающий модель памяти;
- lifetimes/regions проверяются до lowering;
- освобождение ресурсов детерминировано;
- escaping references, use-after-free, double-release и data races отклоняются, если не заключены в корректный unsafe contract.

Базовые типы: `Owned<T>`, `Ref<T>`, `MutRef<T>`, `RawPtr<T>`, `Slice<T>`, `MutSlice<T>`, `MaybeUninit<T>`, `Pin<T>`, `Arena<T>`. Конкретная surface syntax и lifetime notation фиксируются в grammar v2.

### 4.2. Пространства памяти

Адрес и память не являются универсальным целым числом. Обязательные номинальные области:

- stack;
- static/readonly;
- heap;
- caller-owned arena/region;
- physical memory;
- kernel virtual memory;
- user virtual memory;
- firmware;
- MMIO/device memory;
- DMA-visible memory;
- shared/inter-process memory.

Для системного кода нужны отдельные типы `PhysAddr`, `VirtAddr<Space>`, `PortAddr`, `FrameId`, `DmaAddr<Device>` и typed pointers, привязанные к address space. Физический адрес не может автоматически разыменовываться как виртуальный.

### 4.3. Unsafe

`unsafe` — локальная граница, а не глобальный режим файла. Каждая unsafe operation должна иметь:

1. точное safety contract;
2. список предусловий и постусловий;
3. область действия минимального блока;
4. source provenance;
5. проверку target/capability;
6. соответствующие positive/negative tests.

Compiler не доказывает истинность аппаратных предположений, которые зависят от конкретной платы или firmware; такие предположения передаются через versioned target contracts и квалификационные тесты.

### 4.4. Ресурсный lifecycle

File handles, mappings, locks, interrupt registrations, DMA buffers, device sessions, sockets, GPU resources и transactions должны иметь явные состояния жизненного цикла и правила release. Для них применяются affine/linear ownership и детерминированный cleanup. Скрытый finalizer или GC не является механизмом освобождения ресурсов в kernel/realtime профилях.

## 5. Эффекты, capabilities и системные границы

В языке вводится полноценная effect system. Минимальные группы:

- `memory.read`, `memory.write`, `memory.map`, `memory.unmap`;
- `io.read`, `io.write`, `fs.read`, `fs.write`;
- `mmio.read`, `mmio.write`, `port.read`, `port.write`;
- `irq.register`, `irq.mask`, `irq.route`;
- `dma.allocate`, `dma.map`, `dma.sync`, `dma.submit`;
- `clock.read`, `timer.program`, `cpu.control`, `arch.privileged`;
- `process.spawn`, `process.signal`, `thread.create`;
- `network.connect`, `network.listen`, `network.read`, `network.write`, `network.send`;
- `crypto.random`, `crypto.key_access`;
- `gpu.submit`, `gpu.memory`, `display.present`;
- `unsafe`, `panic`, `unbounded_loop`.

Функция объявляет эффекты в signature. Компилятор строит effect graph по всему call graph и отклоняет capability escalation, если профиль или manifest не разрешают эффект. Pure functions остаются чистыми по определению.

Capability — разрешение на выполнение, а не синоним существования API. Язык может проверить запрос и совместимость, но фактический grant, privilege level и platform enforcement остаются ответственностью ядра/драйвера/host. Никакой эффект не включается автоматически из-за импорта библиотеки.

## 6. Системное программирование и bare-metal

### 6.1. Профили исполнения

| Профиль | Runtime и ограничения |
|---|---|
| `core` | Только базовые типы, операции и compile-time support; без ОС и heap |
| `alloc` | Явно подключаемые allocator traits и caller-selected allocator |
| `hosted` | ОС, процессы, файлы, сеть, environment через host ABI |
| `freestanding` | Без libc/host startup/host runtime; явные entry, memory, panic и linker contracts |
| `boot` | Стадия загрузки, firmware handoff и ограниченные временные сервисы |
| `kernel` | Privileged ABI, interrupt contexts, MMIO/DMA, запрет unwinding и скрытых allocations |
| `driver` | Изолированный device contract, capability-gated operations и resource lifecycle |
| `embedded` | MCU/SoC startup, linker memory map, peripherals, watchdog и interrupts |
| `realtime` | Bounded execution, bounded allocation, deadlines и запрет неограниченных блокировок |
| `wasm` | WASI/browser host contracts и sandboxed capabilities |
| `gpu` | Device kernels, address spaces, launch geometry и explicit host/device synchronization |

Профиль меняет доступные операции и обязательные проверки, но не базовую семантику языка.

### 6.2. ABI и внешние границы

Требуется версионируемый ABI layer:

- DABI64 как собственный контракт Reaper;
- отдельные `sysv64`, `win64`, `aapcs64`, RISC-V ABI и поддержанные firmware/interrupt ABI;
- аргументы/результаты, registers, stack alignment, red-zone, callee/caller saved sets;
- aggregate layout, symbol naming, unwind/panic policy и variadic restrictions;
- `extern` declarations, exported symbols, function pointers и FFI safety;
- ABI tests на реальном object code.

Один ABI нельзя считать универсальным для разных архитектур и режимов исполнения. FFI нужен для interoperability, но kernel и стандартная библиотека Reaper не должны требовать C runtime.

### 6.3. Inline assembly и target intrinsics

Нужны constrained `asm` blocks с:

- target architecture и instruction mode;
- typed input/output/inout operands;
- register constraints и clobber sets;
- flags и memory effects;
- stack behavior, labels и control-flow constraints;
- volatile/side-effect semantics;
- проверка недопустимых инструкций и feature requirements.

Для входных точек и interrupt stubs допускаются `naked`/`interrupt` declarations, но в naked functions запрещены неявные prologue/epilogue, скрытые stack slots и обычные вызовы за пределами явно разрешённого subset.

Архитектурные intrinsics имеют typed API и feature gate. Должны быть portable fallbacks там, где это возможно. `volatile` MMIO не заменяет atomics, fences или cache maintenance.

### 6.4. Interrupts, atomics и SMP

Обязательны:

- interrupt/exception entry ABI и typed interrupt frame;
- раздельные execution contexts: normal, interrupt, NMI/fault, boot и scheduler;
- атомарные операции с явно заданными memory orders;
- acquire/release, sequential consistency и target fences;
- per-core/thread-local storage;
- lock/spinlock primitives с IRQ policy;
- safe context-switch boundary и stack ownership;
- запрет обычной блокирующей операции из запрещённого context;
- проверка reentrancy, lock ordering и atomic availability.

Interrupt handler не является обычной функцией с дополнительным именем: его calling convention, доступная память, допустимые эффекты и путь возврата строго типизированы.

### 6.5. Linker и загрузочный image

Native toolchain обязан поддержать:

- прямую генерацию relocatable object files;
- sections, symbols, relocations, alignment и weak/strong resolution;
- linker scripts и memory regions;
- entry symbols, boot headers и firmware image metadata;
- undefined-symbol audit и запрещённые runtime dependency checks;
- map files, debug symbols и reproducible artifacts;
- post-link verifier, проверяющий section bounds, relocations и target ABI.

Для первого production-grade system target фиксируется одна архитектура, boot protocol и linker toolchain. Дополнительные форматы добавляются после conformance, а не одновременно.

## 7. Concurrency, async и realtime

Высокоуровневая concurrency не должна навязываться kernel-коду.

Целевая модель включает:

- explicit threads/tasks;
- futures/state-machine lowering для `async`/`await`;
- channels, bounded queues и structured concurrency;
- cancellation, deadlines и deterministic shutdown;
- lock-free/atomic primitives с доказуемыми memory orders;
- executor selection как параметр приложения;
- bounded task allocation и caller-provided storage для `no_alloc`;
- запрет скрытого worker thread или глобального executor.

В `kernel`, `boot`, `embedded` и `realtime` профилях async допустим только при явно заданном executor и доказанных ресурсных границах. Interrupt context не может выполнять произвольный async task.

## 8. Compile-time, macros и метапрограммирование

Для промышленного языка нужны:

- compile-time evaluation с детерминированными лимитами;
- hygienic macros над AST/token trees, а не неограниченная подстановка строк;
- generated bindings и derived implementations;
- static reflection для типов/layout/ABI;
- compile-time assertions и target feature selection;
- code generation из schema с проверяемым происхождением.

Compile-time код по умолчанию не имеет filesystem/network/process capabilities. Генерация должна быть воспроизводимой, ограниченной по памяти/времени и включённой в build fingerprint. Runtime reflection — отдельная опция и не доступна автоматически в `no_runtime`/`kernel`.

## 9. Стандартная библиотека

Единая библиотека разделяется на слои, чтобы высокоуровневый комфорт не создавал скрытых зависимостей в ядре.

| Пакет | Ответственность |
|---|---|
| `core` | primitives, Option/Result, iterators, slices, traits, atomics contracts, formatting primitives |
| `memory` | allocators, arenas, ownership helpers, address spaces, page/region abstractions |
| `collections` | vectors, maps, sets, queues, heaps, trees, strings, bitsets |
| `math` | integers, floating point, exact/rational/complex, SIMD and numerical algorithms |
| `io` | streams, buffered IO, serialization, files under hosted capabilities |
| `net` | sockets, TCP/UDP, DNS, TLS integration, protocol codecs |
| `sync` | mutexes, rwlocks, channels, tasks, atomics and executors |
| `crypto` | hashes, signatures, authenticated encryption, random-provider contracts |
| `sys` | processes, time, environment and operating-system APIs behind host contracts |
| `arch` | CPU features, registers, instruction intrinsics and architecture contracts |
| `device` | MMIO, PCI/SoC buses, DMA, timers, watchdogs and interrupt interfaces |
| `ui` / `graphics` | windowing, rendering, input, accessibility, GPU and display adapters |
| `data` / `db` | schemas, parsers, transactions, query APIs and storage adapters |
| `ml` / `compute` | tensor layouts, numerical kernels, accelerator interfaces and training/inference primitives |
| `test` / `reflect` | tests, property/fuzz harnesses, static metadata and developer tooling |

`core` не зависит от allocator или OS. `alloc`-based packages требуют явного allocator. `std` — удобная composition layer для hosted targets. Для kernel и firmware импорт `std` по умолчанию запрещён.

## 10. Целевые платформы и backend matrix

Один compiler front-end и canonical IR должны обслуживать независимые target backends.

| Приоритет | Target family | Формат / среда |
|---|---|---|
| T1 | x86_64 | ELF freestanding + hosted, DABI64 и SysV64 |
| T1 | AArch64 | ELF freestanding + hosted, AAPCS64 |
| T1 | RISC-V 64 | ELF freestanding + hosted, RISC-V ABI |
| T2 | WebAssembly 32/64 | WASI и browser host bindings |
| T2 | ARM Cortex-M / RV32 | Embedded ELF/firmware image |
| T2 | Windows x86_64/ARM64 | PE/COFF |
| T2 | Apple platforms | Mach-O |
| T3 | GPU targets | target-specific device object and launch ABI |

Target считается supported только с зафиксированными triple, data layout, ABI, CPU features, object format, linker version, runtime profile, positive/negative tests и execution evidence. Cross-compilation success на host не доказывает корректную загрузку на устройстве.

## 11. Доменная полнота

Универсальность достигается не добавлением отдельных keyword под каждый продукт, а сочетанием общих механизмов и библиотек:

| Домен | Обязательные механизмы |
|---|---|
| OS/kernel/driver | pointers, ownership, ABI, interrupts, atomics, MMIO, DMA, linker, boot profile |
| Firmware/embedded | fixed layout, sections, peripheral contracts, startup, bounded memory, realtime |
| Desktop/server/CLI | hosted stdlib, threads/tasks, files, processes, network, packaging |
| Web/mobile | WASM/native targets, UI/input, async, sandbox capabilities, platform bindings |
| Games/multimedia | SIMD, GPU, audio/video, asset pipelines, realtime scheduling, graphics APIs |
| Databases/distributed | storage, transactions, network, serialization, concurrency, durability contracts |
| Scientific/AI/ML | numerics, tensors, SIMD/GPU, parallel execution, memory planning and reproducibility |
| Compiler/tooling | macros, AST/IR APIs, object/linker, debug information, LSP/DAP and build APIs |

Domain frameworks остаются библиотеками/пакетами. Они не должны менять базовые операторы и создавать несовместимые мини-языки без отдельного RFC и versioned semantics.

## 12. Пример целевого kernel source

Следующий фрагмент показывает предполагаемую выразительность будущего `.rpr` profile. Он **не компилируется текущей грамматикой v1** и не является утверждением о существующих API.

~~~reaper
import "core.arch.x86_64" as x86
import "core.memory" as memory
import "core.interrupt" as interrupt
import "dak.kernel.boot" as boot

struct BootInfo {
    magic: u32,
    memory_map: Slice<MemoryRegion>,
}

@entry
@abi("DABI64-v1")
@section(".text.boot")
craft kernel_entry(info: Ref<BootInfo>) -> Never
effects { arch.privileged, memory.map, irq.configure, mmio.read } {
    x86.disable_interrupts()
    make checked := boot.validate(info)
    make address_space := memory.initialize(checked.memory_map)
    interrupt.initialize(address_space)
    boot.initialize_devices(address_space)
    boot.start_scheduler(address_space)
    x86.halt_forever()
}
~~~

Для реального kernel image кроме этого кода необходимы target ABI, entry assembly contract, linker script, boot protocol, panic path, memory allocator policy, interrupt controller, timer, device adapters и reproducible emulator/hardware tests. Сам язык не заменяет эти компоненты.

## 13. Пример высокоуровневого hosted source

Цель — тот же язык и та же семантика, но другой профиль и библиотеки:

~~~reaper
import "std.net" as net
import "std.http" as http
import "std.json" as json

craft handle_request(request: http.Request) -> Result<http.Response, HttpError>
effects { network.read, network.write } {
    make body := json.encode(request.path)
    yield http.Response.ok(body)
}
~~~

Этот пример также является целевым profile v2. API и syntax должны пройти grammar, typing, library и backend conformance до объявления runnable.

## 14. Compiler и self-hosting

### 14.1. Обязательные compiler subsystems

- byte-correct lexer/parser и recoverable diagnostics;
- resolver, package/module graph и incremental compilation;
- full type checker, trait solver, const evaluator;
- ownership/borrow/lifetime checker;
- effect/capability checker;
- canonical Typed AST/HIR/MIR/CFG/SSA verifier;
- optimization passes с proof-preserving invariants;
- target lowering, register allocation, stack frames, spills и instruction selection;
- object writers, relocations, linker integration и artifact verifier;
- debug information, source maps, symbolication и disassembler integration;
- build graph, lockfile, deterministic cache и signed package metadata.

### 14.2. Прямая генерация

Native backend должен генерировать объектный код напрямую из verified LIR/Machine IR. C17 emission остаётся compatibility/bootstrap backend до достижения native parity. Он не может быть единственным путём для kernel, firmware или production native applications.

Временные external assembler/linker инструменты допустимы, если версии и аргументы закреплены, inputs/outputs проверяются, а generated artifact проходит verifier. Они являются toolchain dependencies, а не скрытым source runtime.

### 14.3. Self-hosting

Целевое состояние: lexer, parser, resolver, type checker, IR verifier, optimizer, code generator и build logic реализованы на `.rpr`. Bootstrap compiler может временно использовать host implementation, но compiler считается self-hosted только после reproducible stage-1/stage-2 bootstrap, сравнения артефактов и conformance tests.

## 15. Build, package и developer tooling

Нужны:

- declarative package manifest с language/core/ABI/target versions;
- content-addressed dependency lockfile;
- feature selection и target-specific modules;
- reproducible build graph и offline mode;
- cross compilation, linker scripts и firmware packaging;
- unit, integration, property, fuzz, differential и conformance tests;
- debugger, source mapping, panic traces, register/memory inspection;
- LSP, DAP, formatter, linter, documentation generator и package manager;
- artifact signing/provenance и SBOM.

Build script на `.rpr` выполняется в отдельном ограниченном build profile. Сеть, process execution, filesystem mutation и секреты недоступны без явного grant.

## 16. План реализации

Фазы упорядочены по техническим зависимостям; нельзя объявлять весь язык готовым после одной фазы.

### Phase 0 — Canon freeze

- сверить `Semantic Core v1`, grammar v1, full-spec v1, 2.0 draft и текущую реализацию;
- удалить противоречивые примеры и закрепить канонический Reaper syntax;
- определить grammar v2, type model, effects, memory model и ABI versioning;
- создать requirement registry и матрицу feature/backend/status.

**Gate:** каждая новая возможность имеет стабильный ID, syntax, semantics, IR contract, diagnostic и conformance plan.

### Phase 1 — Typed language core

- typed declarations and signatures;
- fixed-width scalar types;
- structs, enums, arrays, slices, Option/Result;
- module paths, imports/exports and function types;
- generics/traits baseline and compile-time constants;
- canonical Typed AST and HIR.

**Gate:** positive/negative type tests, layout tests and reference/native differential fixtures pass.

### Phase 2 — Memory-safe systems core

- ownership, borrow checker, lifetimes and regions;
- raw pointers and explicit unsafe blocks;
- `MaybeUninit`, `Pin`, atomics, memory ordering and fences;
- explicit effects and capability graph;
- `no_alloc`, `no_runtime`, `freestanding` profiles.

**Gate:** invalid aliasing, use-after-move, invalid lifetime and forbidden-effect programs are rejected before codegen.

### Phase 3 — First complete native target

- full MIR/CFG/SSA and verifier;
- x86_64 target lowering and ABI;
- register allocation, stack frames and direct ELF object emission;
- relocations, symbols, sections and linker integration;
- debug information and deterministic artifacts.

**Gate:** a nontrivial suite of `.rpr` programs compiles to native objects/executables without C runtime or hidden hosted support.

### Phase 4 — Kernel/boot qualification

- boot entry, linker layout and handoff structs;
- constrained assembly and privileged register APIs;
- page/frame allocator, address spaces and mappings;
- interrupt/exception ABI, APIC/timer and SMP atomics;
- MMIO, DMA and bus/device driver lifecycle;
- panic, diagnostics and bounded kernel runtime.

**Gate:** a real Reaper-authored kernel image boots in the selected emulator, passes memory/interrupt/device smoke tests and records reproducible build evidence. DAK integration receives its own target qualification.

### Phase 5 — Hosted runtime and standard library

- allocators and core/alloc/std split;
- files, processes, sockets, TLS provider contracts, serialization and databases;
- structured concurrency, async executors and cancellation;
- platform UI, graphics, audio and multimedia interfaces.

**Gate:** supported hosted applications build and run on the published OS matrix with API and ABI conformance.

### Phase 6 — Additional platforms and compute

- AArch64 and RISC-V 64;
- ARM/RV32 embedded and WASI/browser targets;
- Windows PE/COFF and Apple Mach-O;
- SIMD, GPU and accelerator backends;
- scientific/data/ML library qualification.

**Gate:** each target has an independent support matrix, reproducible artifacts and execution evidence.

### Phase 7 — Self-hosting and production maturity

- Reaper compiler bootstrap and stage comparison;
- package manager, IDE, debugger and profiling;
- security review, fuzzing, release signing and compatibility policy;
- stable release channels and migration tooling.

**Gate:** documented self-hosting, supported target coverage, security advisories, reproducible builds and complete release evidence.

## 17. Definition of Done

Любая новая языковая возможность считается `implemented` только после:

1. normative grammar and Semantic Core rule;
2. AST and typed representation;
3. canonical IR node/schema and verifier;
4. ownership/effect/ABI behavior where applicable;
5. reference implementation plus at least one qualified production backend;
6. positive, negative, boundary and regression fixtures;
7. differential tests across implementations;
8. target ABI/layout/object tests where applicable;
9. runtime or emulator/hardware evidence where applicable;
10. documentation, migration note, feature registry and CI gate.

Статусы `specified`, `planned`, `partial`, `experimental` и `implemented` не смешиваются. Нельзя рекламировать kernel compilation, direct object emission, FFI, async, GPU или self-hosting как готовые функции, если их соответствующие gates не пройдены.

## 18. Итоговое архитектурное требование

Reaper должен стать языком, на котором можно написать весь программный стек — от загрузочного кода, ядра, драйвера и firmware до пользовательского приложения, облачного сервиса, браузерного модуля, игры, базы данных, научного вычислителя и самого компилятора.

Для этого расширяется не только словарь языка. Обязательны полноценная типовая и memory model, ownership, effects/capabilities, concurrency, ABI, inline assembly, linker/object pipeline, runtime profiles, стандартная библиотека, native backends, package/build system и проверяемая межплатформенная совместимость.

**Критерий успеха:** типичный проект любого из перечисленных классов может быть полностью написан на `.rpr`, собран заявленным Reaper toolchain и выполнен на целевом backend без обязательной реализации доменной логики на C/C++/Rust/Python. Внешние ABI и платформенные сервисы остаются явными и versioned. Это целевое состояние, а не описание текущей готовности.