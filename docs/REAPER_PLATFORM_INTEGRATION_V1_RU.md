# Reaper — системная платформа и контракты интеграции v1

**Идентификатор:** \`reaper.platform-integration.v1\`  
**Версия:** 1.0.0  
**Статус:** \`specified\`; реестр возможностей и его валидатор входят в этот change set  
**Владелец языка и семантики:** Reaper  
**Границы реализации:** Reaper compiler/runtime → versioned host ABI → host OS / driver / GPU provider  
**Совместимость:** additive; действующий Semantic Core v1 и grammar v1 не меняются

## 0. Назначение и правило зрелости

Документ объединяет расширение языка Reaper и контракты доступа к функциям платформы: от исходного текста до CPU/GPU, системных служб, устройств, GUI, мультимедиа и выпуска приложений. Это не попытка перенести ядро ОС, GPU-драйверы и системные службы внутрь интерпретатора языка.

В репозиторий добавляется машинно-читаемый реестр \`platform/capabilities.v1.json\`. Он фиксирует владельца каждой возможности, её зрелость, зависимости, доказательства и путь интеграции. Реестр — планировочный/проверочный контракт, а не runtime-разрешение и не свидетельство доступности оборудования.

Используются статусы:

- \`implemented\` — полный путь существует, имеет source, API, положительные/отрицательные тесты и target evidence;
- \`partial\` — реализована ограниченная часть, явно указанная в evidence;
- \`specified\` — есть нормативный контракт, но нет полного исполняемого пути;
- \`planned\` — направление зафиксировано, но контракт/реализация ещё неполны;
- \`external\` — реализация принадлежит ОС, драйверу, GPU vendor runtime или иному provider; Reaper владеет только безопасным интерфейсом;
- \`blocked\` — реализация ожидает конкретный фундаментальный компонент.

Запрещено повышать статус по наличию ключевого слова, примера, заголовка, JSON-записи, mock provider или документа. Для \`implemented\` обязательны тесты и подтверждение на заявленной цели. Неподдерживаемая функция должна завершаться диагностикой до codegen или отказом host provider, а не тихим fallback.

## 1. Архитектурное разделение

### 1.1 Reaper owns

Reaper является единственным владельцем:

- лексики, grammar profile, parser, canonical AST и source map;
- семантики выражений, управления потоком, типов, владения, эффектов и диагностики;
- HIR/MIR/LIR, проверок IR, оптимизатора и target-independent semantics;
- профилей исполнения, runtime value model и стандартной библиотеки;
- module/package graph, dependency lock format и build manifest;
- ABI descriptors, FFI declarations и language-side binding generation;
- компилятора, object-writer interfaces, linker interfaces и debug metadata contracts;
- CLI, REPL, formatter, LSP/DAP, profiler APIs и conformance corpus.

### 1.2 Host OS owns

ОС и её привилегированные компоненты владеют тем, что нельзя безопасно имитировать в библиотеке языка:

- syscall entry/dispatch, privilege transitions, process table и реальный scheduler;
- page tables, physical allocator, IOMMU, DMA mapping и interrupt routing;
- файловыми системами, сетевым стеком, device registry и kernel object handles;
- драйверами, firmware transactions, аппаратными регистрами и портами;
- compositor, window manager, display scanout, input focus и session security;
- системным журналом, службами, энергополитикой, аппаратными датчиками и обновлением ОС.

Reaper не вызывает произвольные syscalls напрямую из обычного кода. Он вызывает versioned host operations через ABI, а provider проверяет identity, ownership handle, capabilities, quotas, object state и policy.

### 1.3 External providers own

GPU vendors, graphics APIs, crypto providers, codecs, hypervisors, firmware and platform SDKs остаются внешними реализациями. Reaper обеспечивает единый typed interface и переносимый lowering layer, но не объявляет API доступным без provider, драйвера, лицензии/SDK и проверки target.

## 2. Профили выполнения

Один Semantic Core имеет несколько execution profiles. Профиль задаёт разрешённые эффекты, runtime services, память, исключения, thread model и обязательные проверки.

| Профиль | Назначение | Разрешённая среда |
|---|---|---|
| \`hosted\` | CLI, desktop, server и приложения | host runtime с явными capabilities |
| \`freestanding\` | boot-stage, firmware и bare-metal | без неявного OS/runtime |
| \`kernel\` | ядро и kernel services | privileged provider; только verified unsafe boundaries |
| \`driver\` | устройство и аппаратные очереди | driver ABI, DMA/IOMMU и IRQ contracts |
| \`realtime\` | bounded latency/control | фиксированные бюджеты, запрещённые блокирующие/неограниченные операции |
| \`gpu\` | shader и parallel compute | GPU IR/backend и host resource broker |
| \`wasm\` | sandboxed portable module | WASM/WASI capability profile |

Профиль выбирается в target/build manifest, а не определяется эвристикой по исходному коду. \`kernel\`, \`driver\` и \`freestanding\` не получают heap, threads, filesystem, exception unwinding или syscall access по умолчанию.

## 3. Язык: лексика, грамматика и прагматика

### 3.1. Совместимость синтаксиса

Действующие \`.rpr\` и \`.ka\` сохраняют текущую семантику. Оператор \`::\` остаётся композицией flow; он не становится namespace separator. Существующие \`make\`, \`vary\`, \`change\`, \`yield\`, \`emit\`, \`when\`, \`otherwise\`, \`each\`, \`loop while\`, \`import\`, \`export\` не меняют смысла.

Расширенный systems profile обозначается отдельной версией grammar/Semantic Core. Сначала вводятся grammar production, AST node, type/effect rules, IR lowering и conformance fixtures; только затем токен становится исполняемой конструкцией.

### 3.2. Предлагаемая поверхность grammar v2

Ниже — проектный синтаксис, не обещание, что текущий parser его принимает:

~~~reaper
module app.process

use std.process::{Process, SpawnSpec}
use std.result::{Result, Error}

requires [process.spawn, process.wait, fs.read]
effects [process, filesystem]

craft main(args: Args) -> Result<i32, AppError> {
    make child := Process::spawn(SpawnSpec::new(args))
    make result := child::wait()
    yield result::map_exit_code()
}
~~~

Нормативная grammar v2 должна определить:

1. module path, package imports, alias, re-export и visibility;
2. typed declarations, function signatures, generics, constraints и ABI attributes;
3. lexical scope, shadowing, name resolution и macro expansion origins;
4. expressions, patterns, match exhaustiveness, closures и control-flow;
5. declarations of effects/capabilities и правила их транзитивного вывода;
6. task/await/spawn, atomics, channels, locks и cancellation points;
7. FFI blocks, layout/packing, symbols, sections и target attributes;
8. shader/kernel declarations как типизированный backend profile, а не произвольный текст, вставленный в программу.

### 3.3. Лексика и Unicode

Исходный текст — UTF-8. Внутренние source spans — полуоткрытые UTF-8 byte ranges; line/column и LSP UTF-16 — только проекции на границе. Идентификаторы нормализуются единообразно и проверяются на confusables для exported API. Unicode допускается в строках, комментариях и локализованных ресурсах; системные ABI-символы имеют ограниченный ASCII-профиль.

Лексер хранит spelling, normalized value, token kind, trivia и точный span. Ошибка лексера не должна превращаться в исполняемый AST node.

### 3.4. Прагматика и стоимость

Прагматика языка должна делать наблюдаемыми allocation, copy/move, blocking, I/O, locks, task scheduling, FFI, syscall dispatch, GPU upload/download, synchronization, panic и unsafe boundaries. Синтаксический сахар не может скрывать privilege transition или дорогостоящую синхронизацию.

## 4. Типовая система, память и семантика ошибок

### 4.1. Типы

Базовый systems profile требует фиксированные \`i8…i128\`, \`u8…u128\`, \`isize/usize\`, \`f16/f32/f64\`, \`bool\`, \`char\`, \`str\`, \`Bytes\`, \`Option<T>\`, \`Result<T,E>\`, массивы фиксированной длины, slices, tuples, structs, enums, unions только в unsafe/FFI-контекстах, function pointers и opaque handles.

Целевая типовая система включает generics, traits/interfaces, associated types/constants, const generics, explicit conversions, checked/wrapping/saturating arithmetic, nominal address-space types, ownership, borrows, regions/lifetimes и layout constraints. Размер \`usize\` и ABI layout зависят от target data layout; сетевые и disk formats используют фиксированные ширины.

### 4.2. Владение и память

Каждый ресурс имеет owner, lifetime, state machine и deterministic release. Move инвалидирует старое использование; mutable borrow исключает недопустимый aliasing; shared borrow не позволяет мутацию в обход модели. Системные типы различают virtual/physical address, user/kernel address space, MMIO и DMA address. Raw pointer нельзя автоматически считать безопасным address или dereferenceable memory.

\`unsafe\` локален, документирует предусловия/постусловия и требует target capability. Для page table, MMIO, DMA, IRQ и device handles обязательны alignment, range, mapping lifetime, cache-coherency и IOMMU contracts.

### 4.3. Конкурентность

Целевая модель конкурентности:

- task — единица кооперативного выполнения; thread — host/kernel resource;
- \`spawn\` создаёт task только в профиле, разрешающем этот эффект;
- \`await\` ожидает completion и распространяет typed result/error;
- channels передают owned values; shared mutable state требует синхронизации;
- atomics задают memory order: relaxed, acquire, release, acq_rel, seq_cst;
- locks имеют ownership и cancellation/deadlock policy;
- cancellation кооперативна и проверяется на safe points;
- IRQ context не выделяет память, не блокируется и не вызывает обычные runtime services;
- realtime profile использует budgeted scheduling, bounded queues и ограниченные операции.

Конкретные scheduling priorities принадлежат host scheduler. Язык может описать deadline/priority intent, но provider вправе отклонить неподдерживаемый режим.

### 4.4. Ошибки и исключения

Базовый меж-backend контракт — \`Result<T,E>\` и \`Option<T>\` с исчерпывающим разбором. Операции, способные завершиться ошибкой, не маскируются sentinel values. Стабильная диагностика включает code, phase, severity, SourceId, span, arguments и related locations.

Panic — ошибка нарушения инварианта, а не обычный control flow. Политика профиля: \`abort\` для kernel/driver/freestanding, опциональное unwind для hosted только после квалификации unwind tables и ABI. Необработанная ошибка не должна незаметно продолжать работу. Исключения других языков переводятся на FFI boundary в явный error/status contract; unwinding через границу FFI запрещён.

## 5. Макросы, метапрограммирование и модули

Макросистема должна быть AST/token-tree based, hygienic и deterministic. Macro expansion выполняется до type checking; generated nodes сохраняют expansion provenance. Compile-time evaluation не имеет сетевого/файлового доступа по умолчанию, имеет лимиты времени/памяти/глубины и запрещает недетерминированные источники. Макрос не может скрыто выдавать capability или менять import graph после завершения resolution.

Модули образуют DAG по package graph. Visibility: private по умолчанию, явный public export, ограниченный package/internal scope и re-export. Циклические зависимости запрещаются для compile-time initialization; lazy runtime cycles требуют отдельного контракта. Module initializer не выполняет побочные эффекты до явного запуска приложения.

## 6. ABI, FFI и совместимость языков

Каждый артефакт фиксирует target triple, object format, data layout, ABI version, calling convention, endianness, pointer width, symbol mangling и runtime profile. Calling convention выбирается явно: C ABI, системный ABI target (например, SysV AMD64, Windows x64, AAPCS64) или versioned Reaper ABI. ABI не выводится только из имени ОС.

FFI v1 должен поддерживать C-compatible scalar/aggregate layouts, opaque handles, caller-owned buffers, size/version fields, explicit ownership transfer, callback lifetime, thread-safety contract и error translation. Через границу ABI не передаются языковые String/Vec/trait object без явного stable representation. Rust, C++, Zig, Swift, Go, Java/Kotlin и другие языки подключаются через адаптеры/генерируемые binding-и, а не получают обещание бинарной совместимости без отдельного ABI proof.

Native library loading — только по явному доверенному пути, с проверкой ABI, signature/publisher policy и symbol allowlist. Никаких произвольных search-path lookups или autoload plugins.

## 7. Компилятор, объектные форматы, линкер и загрузка

Целевой pipeline:

~~~text
.rpr/.ka
  -> lexer/parser -> canonical AST -> name/type/effect/ownership checks
  -> Typed HIR -> verified MIR/CFG -> optimizer -> target LIR/Machine IR
  -> object writer -> relocations/symbol tables -> linker
  -> validated executable image -> OS loader -> runtime entry
~~~

Object backends — отдельные qualified targets:

- ELF: sections, symbols, relocations, program headers, TLS, unwind/debug sections;
- PE/COFF: sections, imports/exports, relocations, base relocations, resources, exception metadata;
- Mach-O: load commands, segments/sections, symbol and relocation records, code-signing slots;
- WASM: module sections, imports/exports, memory/table limits and validation.

Линкер проверяет duplicate/unresolved symbols, visibility, ABI compatibility, relocation ranges, section alignment, permissions, TLS, entry point and stack requirements. Загрузчик — ОС-компонент: он валидирует образ, mapping, relocations, permissions, signatures and process policy. Успешная генерация object не означает successful linking; successful linking не означает, что kernel/OS способен загрузить образ.

Отладочная информация и symbols — sidecar/sections с точной source mapping. PDB/DWARF/CodeView/compact unwind — target-specific outputs. Memory dump и stack trace должны учитывать bounds, redaction, unwind metadata и пользовательское разрешение на сбор.

## 8. OS API, syscalls и системные ресурсы

Reaper предоставляет typed host APIs и backend adapters. Raw syscalls и privileged instructions недоступны обычному приложению.

Основные API domains:

| Домен | Контракт |
|---|---|
| Process/thread | spawn, wait, exit, signal, join, detach, priority intent, thread-local state |
| Scheduler | deadline, priority class, cooperative yield, budget and cancellation |
| Virtual memory | reserve, commit, protect, map, unmap; address-space identity and page alignment |
| Filesystem | capability-scoped file/directory handles, atomic write, mount/stat/sync, quotas |
| Network | socket, connect, send/receive, resolver, TLS provider, bounded buffers |
| IPC | message ports, channels, shared memory, event objects, descriptor/handle passing |
| Registry/config | typed key/value schema, version, atomic update and provenance; no ambient global write |
| Services/daemons | signed manifests, dependency DAG, health/lifecycle hooks, restart policy and least privilege |
| Logs/jobs | structured event records, bounded background queue, scheduler provider and backpressure |
| Backup/snapshots | transactional snapshot/restore plans, consistency point, integrity digest and rollback |

Syscall number, register convention and privilege transition are OS-owned. Reaper system calls are never hard-coded for one host in the language semantics. For DAK, DABI64 wire framing and the kernel syscall trap ABI remain separate contracts.

## 9. Hardware, drivers and CPU

Device access passes through a trusted driver/provider. Enumeration may use PCI/PCIe, ACPI, SMBIOS or Device Tree as applicable to the target. Resource claims cover BAR/MMIO ranges, interrupts, IOMMU domains, DMA buffers and device identity. Driver install, firmware update and device reset require privileged OS services and separate authorization.

CPU-facing contracts include feature discovery, vector width, SIMD dispatch, memory alignment, cache coherency, barriers, timers and monotonic clocks. SIMD lowering must retain a scalar fallback and prove lane width, overflow and alignment. Hardware registers and I/O ports exist only in target-specific privileged code; they are never represented as ordinary process pointers.

IRQ handlers are registered by the kernel and have bounded entry/exit contracts. DMA uses driver-owned pinned buffers, IOMMU mappings, direction and completion fences. Merely exposing MMIO/DMA declarations in Reaper does not grant physical access.

## 10. Graphics, GUI and GPU compute

The graphics stack is layered:

1. Reaper GUI API — retained/immediate UI model, events, accessibility tree and resources;
2. host compositor/window manager — surfaces, focus, display topology and presentation;
3. graphics backend — Vulkan, DirectX, OpenGL or Metal adapter;
4. shader compiler — typed shader subset lowering to SPIR-V, DXIL/DXBC, MSL or other qualified target;
5. compute backend — Vulkan compute, OpenCL, CUDA or target-native compute shaders;
6. GPU broker/driver — device queues, VRAM/buffer allocation, synchronization fences and DMA.

GPU buffers are opaque, device-bound handles. Host pointers are not VRAM pointers. Transfers carry bounds, ownership, synchronization and lifetime. Compute kernels declare shape, workgroup size, shared-memory budget, barriers and supported subgroup features. Backend-specific APIs are adapters; code must declare the required target/provider and a portable fallback where possible.

Window manager and compositor are OS-owned. Reaper code can request windows, surfaces, clipboard, drag-and-drop, tray, notifications, display configuration and input through scoped capabilities. It cannot bypass focus routing or capture global input by default.

## 11. Security and trust

Security boundaries include:

- cryptographic primitives supplied by reviewed providers with constant-time requirements where relevant;
- certificate and trust-store validation, hostname/usage checks, revocation policy and explicit trust roots;
- code signing, artifact hashes, reproducible builds and trusted boot verification by OS/firmware;
- sandbox profiles, process isolation, namespaces, ACL and platform authorization (e.g. UAC);
- capability-based API admission, object ownership and least privilege;
- secure secret storage, zeroization and no secret values in ordinary telemetry/logging.

Cryptographic algorithm availability is not a statement that a certificate is trusted. Signature verification is not equivalent to safe execution. Secure Boot and trusted boot are boot-chain responsibilities, not a language-level Boolean flag.

## 12. Text, input, multimedia and desktop services

The host API must model Unicode normalization, UTF-8/UTF-16 conversion, locale, collation and resource catalogs. Input events preserve device identity class, timestamp, focus target, repeat/composition state and accessibility metadata. Keyboard, mouse, touch, pen and sensors have separate capabilities.

Audio uses a bounded real-time callback, explicit sample format/channel layout, clock domain, latency budget and device ownership. Multimedia includes decode/encode providers, GPU video decode, color spaces, frame fences and bounded queues. Video hardware acceleration is available only when host decoder and driver report a supported profile.

Desktop contracts include clipboard data formats, drag-and-drop transfer tokens, system-tray lifecycle, notification permission, accessibility API roles/actions, font shaping/rasterization, display enumeration and DPI scaling. Biometric and smart-card operations are authentication-provider calls; raw biometric templates are not exposed to ordinary Reaper modules.

RTC and wall clock are distinguished from monotonic time. Power management, sleep/resume, battery/thermal sensors and peripheral discovery are host services. Applications cannot directly modify firmware or global power policy without elevated provider authorization.

## 13. Virtualization, containers, packaging and updates

Virtualization and hypervisor access require a host provider, CPU feature checks, guest memory ownership, device emulation and lifecycle contracts. Containerization uses process isolation, namespaces, mounts, network policy, resource controls and capability filters. A package or manifest cannot create isolation merely by declaring it.

The build/package manager requires:

- declarative project manifest and exact compiler/toolchain version;
- dependency graph, semantic version ranges and content-addressed lock file;
- offline cache, signature verification, provenance and reproducible build metadata;
- target/profile-specific dependency resolution and feature gates;
- deterministic packaging, installer/uninstaller transaction and rollback;
- signed update metadata, staged rollout, atomic patch and recovery image.

Auto-update is never implicit code execution. The updater verifies publisher, signature, digest, compatibility, rollback state and user/OS policy before applying changes.

## 14. Телеметрия, профилирование и отладка

Telemetry is opt-in, local-first and effect-declared. The core profiler records duration, allocation, task scheduling, lock contention, I/O, GPU queue and source span without creating a network sink. Events use bounded ring buffers and explicit backpressure. Secrets, raw biometric/input payloads, private file contents and unredacted memory are excluded by default.

Profiler outputs include CPU and task timeline, allocation sites, lock waits, syscall/provider latency, GPU occupancy/queue timing, memory high-water marks, cache counters when available and video/audio underruns. Hardware counters require provider permission and target availability. Sampling overhead and clock source are included in the report.

## 15. Сборка, пакетная система и документация

A build graph is deterministic and content-addressed. Every action has input digests, tool identity, target, profile, options, environment allowlist and output digest. Environment variables are not implicit dependencies. Package lock records exact package version, source digest, signature identity and transitive dependency graph.

The language specification is split into normative grammar, Semantic Core, type/effect/ownership rules, IR schema, ABI/FFI, runtime profile, standard library and platform-provider contracts. Every feature references the conformance fixture and current maturity entry. Documentation examples are tagged \`runnable\`, \`specification-only\` or \`pseudocode\`.

## 16. Минимальный контракт host adapter

Любой provider реализует versioned descriptor:

- ABI identifier, version, structure size and supported target profile;
- operation table with stable operation IDs and argument/result schema;
- granted capability mask, no default grants;
- caller-owned or provider-owned memory rules and handle lifetime;
- maximum input/output sizes, quotas, timeout and cancellation behavior;
- error mapping, retryability, partial result and backpressure semantics;
- concurrency/thread-safety and reentrancy rules;
- diagnostics, telemetry policy and source correlation;
- explicit shutdown/unregister semantics.

Host must reject unknown versions, unknown operations, oversized buffers, stale handles, unsupported targets, missing capabilities and invalid object ownership. Failure leaves output state deterministic and does not partially mutate externally visible state unless the operation explicitly defines transactional partial completion.

## 17. План включения и критерии принятия

| Этап | Содержание | Gate |
|---|---|---|
| P0 — contract freeze | capability matrix, grammar proposal, maturity labels, target profiles | matrix/schema validator; no false implemented claims |
| P1 — language core | grammar v2, typed AST, generics, Result/Option, effects, ownership, concurrency and macro expansion | positive/negative conformance, differential runtime tests |
| P2 — module/toolchain | module DAG, build graph, lock file, package manager, dependency signatures | reproducible offline builds and package tamper tests |
| P3 — ABI/object | target data layout, C ABI, FFI, ELF/COFF-PE/Mach-O writers, relocations and linker | layout tests, object inspection, relocation/link/run tests per target |
| P4 — hosted runtime | process/thread, file/network/IPC, services and telemetry providers | permission denial tests, resource quotas, integration tests |
| P5 — privileged platform | syscall dispatcher, VM, drivers, MMIO, DMA, IRQ and kernel runtime | QEMU/hardware evidence, fault injection, privilege-boundary tests |
| P6 — graphics/media | compositor, GUI, GPU/shader/compute, audio/video, input and accessibility | real provider/device tests and fallback tests |
| P7 — product lifecycle | virtualization, containers, installer, update, rollback and backup | signed artifact, recovery and reproducibility tests |

Этап не считается завершённым целиком из-за готовности одного адаптера. Каждый feature record поднимается отдельно. Между P0–P7 сохраняется текущая рабочая поверхность языка.

## 18. Проверка и изменения в этом наборе

Новый реестр: \`platform/capabilities.v1.json\`.  
Схема: \`schemas/platform-capabilities.v1.schema.json\`.  
Проверка: \`python scripts/validate_platform_matrix.py\`.  
Тесты валидатора: \`python -m unittest tests/test_platform_matrix.py\`.

Реестр проверяет уникальность ID, корректность зрелости, ссылки зависимостей, циклы и обязательное evidence для \`implemented\`. Он не запускает syscalls, не проверяет наличие GPU и не квалифицирует драйверы. Для этого нужны отдельные target-specific integration tests.

### Нормативные соседние контракты

- [Semantic Core v1](REAPER_SEMANTIC_CORE_V1.md) и [grammar v1](REAPER_LANGUAGE_GRAMMAR_V1.md) — текущая исполняемая поверхность языка.
- [Universal Language Expansion v1](REAPER_UNIVERSAL_LANGUAGE_EXPANSION_V1_RU.md) — расширение системного языка, типы, память, эффекты и backend-переход.
- [System Runtime ABI v1](SYSTEM_RUNTIME_ABI_V1.md) — текущий host-dispatch contract и границы provider.
- [DABI64 Desktop Host v1](DABI64_DESKTOP_HOST_V1.md) — pointer-free desktop wire ABI, не syscall trap frame.
- [Self-hosted compiler/backend](SELF_HOSTED_COMPILER_AND_BACKEND_V1.md) — typed compiler pipeline, object/linker and runtime architecture.
- [Reaper System Features v1](REAPER_SYSTEM_FEATURES_V1.md) — десять bounded native system contracts.
- [Processor backends v1](PROCESSOR_BACKENDS_V1.md) — bounded RV32I assembler/linker/emulator; не ELF/PE/Mach-O production toolchain.

