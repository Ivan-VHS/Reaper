# Ivan-VHS — Единый мастер-роадмап и реестр реализации 2027

**Документ:** IVHS-MASTER-ROADMAP/2.0.0  
**Задача:** 2027-01-01-portfolio-roadmap-auto-realization  
**Координатор:** Reaper  
**Снимок инвентаризации:** 2027-01-01  
**Область:** 13 текущих репозиториев + связанные продуктовые инициативы, архитектурные планы, backlog, интеграционные каталоги и исторические материалы.  
**Статус документа:** единый канонический план требований и зависимостей; не означает, что перечисленные функции уже реализованы.

Этот документ заменяет разрозненные master-roadmap/portfolio-roadmap и повторяющиеся списки как **единственный нормативный источник порядка работ**. Специализированные спецификации, схемы и исходники сохраняются как доказательства и подробные реализации требований. Их не следует удалять или превращать в конкурирующие master-roadmap.

## 0. Правило единственного источника истины

При конфликте документов действует следующий порядок:

1. **Фактические исходники, тесты, CI и точный commit SHA** определяют, что реализовано и проверено.
2. **Этот мастер-роадмап** определяет общий приоритет, зависимости, владельцев и согласованный backlog.
3. **Машиночитаемые контракты** (portfolio-roadmap.v1.json, task records, API/ABI/JSON schemas) задают точные поля и интерфейсы для автоматизации.
4. **Проектные спецификации и специализированные roadmap-файлы** раскрывают детали своих разделов, но не задают независимый общий порядок работ.
5. **Исторические документы, spreadsheet и концепты** являются источниками идей/следов решений; их статусы, проценты и слова «готово» не повышают maturity без действительных проверок.

### Что объединяется

- Портфельный P0–P7 и 13 индивидуальных repository roadmaps.
- 20 направлений Automation Roadmap и rolling NEXT-10 procedure.
- Reaper IDE release roadmap, language editions 0.2–1.0 и адаптированный R7–R14.
- 48 пунктов REAPER/MOST engineering architecture.
- 101 ENG-000…ENG-100 запись game-engine roadmap с dependency, owner и evidence maturity.
- P7–P14 Pytyliki, V7–V14 VentuSample, O7–O14 OPlague как согласованные рабочие волны, а не восстановленные дословно старые stage descriptions.
- DAK RCC-0…RCC-4, Mora M0–M4, DIND M0–M9, исследовательские, media, security, utility и integration lists.
- 55 исторических межрепозиторных связей как candidate graph, требующий повторной проверки.
- 13 repo-specific evidence contracts, единый task ID и Reaper step-controller model.

### Чего мастер не делает

- Не выдаёт план, дизайн, каталог или schema за работающую функцию.
- Не считает 101 пункт движка процентом готовности.
- Не включает исторические SAMBU, ToolNG, ReaperCripple, Kloz, CO, SaintSI, Klipot, NUN, NUNLauncher, Fragile-Baby, Luci, Hellduck, BlopScore, 9circ, Jungelist-Massive, Ynifed или MEMENTO в текущие 13 репозиториев без подтверждения их актуального статуса.
- Не считает CineForge, DuckStory, UTKA, Modniy, BAV или Weelzebul отдельными GitHub-репозиториями без актуального inventory.
- Не разрешает прямые записи в main, merge/deploy/publication/firmware/driver/secret/destructive actions без их отдельных проверок и полномочий.

## 1. Портфель: 13 текущих репозиториев и владельцы

| Репозиторий | Каноническая ответственность | Граница владения |
|---|---|---|
| Reaper | Язык, семантика, компилятор/IR/VM, IDE, LSP/DAP, политика и оркестрация | Единственный управляющий и языковой слой; владелец canonical master roadmap, Plan IR и контроллера этапов. |
| DAK | Операционная система, ядро, boot, память, процессы, syscall, IPC, capability enforcement, Mora | Единственный владелец привилегированных OS-механизмов, драйверного lifecycle и desktop/session broker. |
| Pytyliki | C11 hardware/CPU diagnostics, ABI/layout, bounded native mechanisms, KREMNIY | Нативные низкоуровневые и аппаратные механизмы; read-only диагностика по умолчанию. |
| OPlague | Read-only device/driver/package inventory, provenance, compatibility evidence | Инспекция и evidence; установка драйверов/изменение устройств только через отдельный разрешённый DAK/host flow. |
| VentuSample | Audio generation, DSP, sample/loop/chop/stem/pack workflows, offline render | Единственный владелец аудио-производства, DSP, микширования и аудиовыхода. |
| Kaskad | K3 mathematics, KASKAD-UCT, exact computation, definitions, proofs, provenance | Исследовательский и математический источник истины; вычисление не тождественно доказательству. |
| SAM | GitHub delivery, PR eligibility, review evidence, merge queue decisions, reconciliation | Контрольный пункт GitHub-доставки; не становится вторым policy engine Reaper. |
| Builder-UPT | Toolchain discovery, bounded build/test execution, artifact qualification and packaging | Исполнитель сборочных и тестовых заданий с approval, timeout, output limits and receipts. |
| HopeYouRise | Reusable game-agnostic C17 engine runtime, deterministic world/simulation, rendering/replay foundations | Самостоятельный повторно используемый движок; не игра и не владелец game-specific content. |
| Potreby | Independent fighting-game application, combat rules, roster, arenas, balance, modes | Потребитель движка; собственные игровые правила, бойцы, уровни, данные и баланс. |
| DIND | Video/animation/studio planning, project/timeline/shot graphs, provider orchestration | Владелец медиапроизводства и render-job planning; не аудиодвижок. |
| Noi | Offline media playback, frame analysis, LUT/look development, review | Владелец воспроизведения/проверки медиа и визуального review; не заменяет DIND/VentuSample. |
| Kungen | Karate curriculum, handbook, terminology, learning outcomes, safety/governance | Владелец учебного содержания, методологии и safeguarding. |

**Главные границы:** Reaper — язык/семантика/политика/планирование; DAK — единственная ОС и привилегированная сторона; Pytyliki — низкоуровневые native primitives и hardware/ABI evidence; OPlague — read-only inventory/evidence; VentuSample — весь audio/DSP; HopeYouRise — reusable engine; Potreby — отдельная consumer game; DIND — video/animation jobs; Noi — playback/review. SAM и Builder-UPT — разные исполнители: GitHub delivery vs local build/test/package.

## 2. Глобальная последовательность P0–P7

| Этап | Результат | Содержание | Критерий выхода |
|---|---|---|---|
| P0 | Инвентаризация и сверка истины | Проверить 13 репозиториев, source tree, действующие CI, источники библиотеки, существующие планы, владельцев и maturity. | Один source-backed inventory, дедупликация документов, известные/предполагаемые/неизвестные факты. |
| P1 | Общие контракты и модель зависимостей | Утвердить shared task ids, versioned API/ABI/data contracts, evidence envelopes, интеграционные рёбра и migration policy. | Единый graph зависимостей и индивидуальные contracts; несовместимые/неподтверждённые связи не активируются. |
| P2 | Язык, компилятор и системные механизмы | Согласовать Reaper semantic core/Typed IR/Plan IR, Pytyliki ABI/KREMNIY, DAK DABI64/syscall/capability boundaries и OPlague evidence. | Сборка, conformance, negative/boundary tests, ABI fixtures и реальные target receipts. |
| P3 | Движок и игровые приложения | Развивать HopeYouRise как generic C17 engine, Potreby как отдельную игру; интегрировать host input/render/session boundaries через DAK. | Детерминированный simulation/replay, engine/game adapter, end-to-end host evidence. |
| P4 | Аудио и медиапроизводство | VentuSample отвечает за audio/DSP, DIND за video/animation jobs, Noi за playback/frame review. | Seeded audio fixtures, media manifests, render/QC receipts, provenance. |
| P5 | Исследования, знания и доставка | Kaskad mathematical evidence; Kungen curriculum; Builder-UPT build receipts; SAM GitHub delivery. | Версионированные claims, citations, bounded build receipts, PR/review receipts. |
| P6 | Общее качество, безопасность и производительность | Fuzz, sanitizers, stress/soak, resource quotas, performance profiling, accessibility, security, dependency/license audits. | Релевантные tests pass на exact revisions; no unsupported product maturity claims. |
| P7 | Квалификация, релиз и сопровождение | Target qualification, packaging, signed/provenance manifests, recovery/rollback, upgrade/uninstall and release gates. | Human/repository release approval plus reproducible artifact and target receipts. |

Эти восемь стадий — общий порядок портфеля. Внутренние проекты могут параллелить независимые работы, но не должны перескакивать через обязательные dependency/ABI/safety gates.

## 3. Обязательные проектные дорожные карты

### 3.1 Reaper

1. Grammar/semantic freeze: canonical Reaper grammar, source coordinates and operator ::; no unreviewed second syntax/pipeline.
2. Reference/runtime/VM parity: source maps, deterministic modules, limits, errors, resource lifecycle.
3. Type/semantic/IR: typed AST/Canonical IR, CFG/SSA verifiers, effect/ownership/resource analysis.
4. Compiler/native backends: C17, object/ELF and platform handoff; parity only for tested subset.
5. IDE: create/open/save/recovery, edit/navigation, diagnostics/completion/formatting, terminal/run, supported debugger/profiling.
6. R7–R14 workbench: stable diagnostics, source positions, live editor diagnostics, navigation, bounded quick fixes/runtime repair, DAP, native compiler handoff, release conformance.
7. Language editions 0.3–1.0: types/ADTs → packages/modules → iteration → effects/concurrency → native/IR → dev tooling → compatibility → stable grammar/API.
8. Portfolio controller: Plan IR and step controller are policy-only; Builder-UPT/SAM are external bounded actuators.
9. Reproducible package/upgrade/release and rollback gates.

### 3.2 DAK

1. Boot/handoff and DABI64 contracts; reconcile existing legacy syscall entry against Process ABI rather than silently changing the ABI.
2. Physical/virtual memory, allocator and page-table invariants, kernel heap, canonical address checks and rollback.
3. Process lifecycle, scheduling, interrupts/context switching and syscall dispatch.
4. Capability ledger/broker, IPC, service lifecycle, supervisor, quotas and recovery.
5. VFS/storage/package/resource providers, driver broker, device and I/O boundaries.
6. Mora Qt host shell as reference implementation; then freestanding/native UI core, software compositor, window manager, system bar, workspaces, launch broker and accessibility.
7. Illidia/DAKBridge game/app launch via explicitly approved user-space broker; Wine/Proton/Lutris remain external compatibility providers.
8. Target qualification: host tests ≠ QEMU boot ≠ physical hardware boot; every stage names the target actually tested.

### 3.3 Pytyliki

1. Source/target inventory, C11 strict warnings and portable build matrix.
2. Stable diagnostic registry, CLI and shell completion.
3. CPU/ISA/CPUID and bounded read-only processor/memory/device evidence.
4. C ABI/layout/align/endian contracts and DAK integration.
5. Allocators, containers, ELF/binary inspection and safe native primitives under their own tests.
6. Bounded benchmarks, environment metadata and deterministic fixture reports.
7. Fuzzing, sanitizers, malformed input, allocation/resource failure coverage.
8. Windows host session, DPI, keyboard, accessibility and reproducible Windows release.

### 3.4 OPlague

1. Read-only inventory and package metadata.
2. Bounded archive/INF/UDRV parsing (path traversal, nesting, expanded-size, resource and parser limits).
3. Provenance evidence: source, hash, signature, publisher and OS/architecture constraints remain separate fields.
4. Device/package compatibility graph with unknown/conflicting data failing closed.
5. BAV/Beelzebul policy registry, app-guard and audit integrations.
6. Explicit preview → approval → authorized transaction path, with DAK broker/host authority and receipts.
7. Recovery, release integrity and target qualification; read-only evidence does not imply driver installation.

### 3.5 VentuSample

1. Canonical project/session/profile/source/variation/stem/pack model.
2. Deterministic generation: stable seeds, source order, slicing, parameters and IDs.
3. Offline DSP/runtime: buffer ownership, rate/channel conversion, clipping/denormal handling and callback-safe design.
4. Cohesive packs: one-shots, loops, chops, stems, presets, manifests, hashes and license/source provenance.
5. Audio quality: silence/clipping/transient/peak/loudness/true-peak checks and golden fixtures.
6. Import/export and supported PCM/WAV formats; plugin/host support only at real SDK/host qualification level.
7. Reaper intent and DIND/Noi/game event adapters; never move audio engine or audio output ownership into another repo.
8. Local-first and no unrelated day-budget or monetary-budget calculations.

### 3.6 Kaskad

1. Canonical theory/source registry and immutable source references.
2. Notation, domain, assumptions, definitions, claims, proof obligations and counterexample conditions.
3. Exact arithmetic and reproducible finite computation with vectors/seeds/precision bounds.
4. Typed theory bridges to Reaper semantics, Pytyliki numeric models, DAK transition systems and OPlague evidence.
5. Contradiction/counterexample tracking and dependency invalidation.
6. Publication artifacts and provenance. Finite computation, unit tests and numerical examples are not promoted into formal proof automatically.

### 3.7 SAM

1. Pull-request intake, task identity and repository matrix.
2. Exact-head SHA, changed paths, checks, reviews and unresolved threads collection.
3. Idempotent decision receipts, no duplicate delivery, bounded retry/rate-limit policy.
4. Dependency/conflict-aware queue; branch-protection policy stays authoritative.
5. Request auto-merge only after eligibility; re-read remote PR and head SHA before reporting final outcome.
6. Merge is a separate operation requiring GitHub policy/review/checks; no force-push or direct main mutation.

### 3.8 Builder-UPT

1. Project/toolchain discovery and pinned tool versions.
2. Validate declarative DAG, dependencies, cycles, expected artifacts and target.
3. Execute argument arrays only (no arbitrary shell strings), approved actions only, clean workspace, path allowlist, timeout/output bounds.
4. Capture commands, exit codes, logs, environment, source/base/head SHA and artifact digests.
5. Build/test matrices, sanitizer/fuzz/test stages, incremental cache verification.
6. Package integrity, license/provenance checks and hand-off to SAM.
7. No deployment/publication/firmware/destructive actions by default.

### 3.9 HopeYouRise

1. Deterministic world/entity lifecycle, allocator bounds, fixed tick and state hash.
2. Physics/collision/spatial queries and fixed-point math.
3. CPU reference rendering, bounded texture/assets and golden pixel fixtures; hardware GPU backend remains separate.
4. Animation/scenes/input mapping and serialization/edit history.
5. Replay envelope, checkpoints, revision compatibility, divergence detection and rollback prerequisites.
6. Reaper policy/conformance adapters and consumer integration.
7. Platform qualification by actual build/QEMU/host/device evidence.
8. Keep engine game-agnostic; audio output stays in VentuSample.

### 3.10 Potreby

1. Reconcile current tactical-game repo with old Library Ivan/Mora prototypes; current live repo is the product source of truth.
2. Canonical game manifest, fighter IDs/roster, arena IDs, mode and asset registry.
3. Deterministic gameplay state and combat acceptance (input, timing, round resolution, guard/hit, balance).
4. HopeYouRise consumer adapter without duplicating generic engine/runtime or moving game rules into the engine.
5. Host/input/controller flow, renderer, sprite/animation/arena pipeline, accessibility and localization.
6. Save/migration, arcade/training/versus modes, replay parity.
7. Packaging/release only after Linux/host integration and target acceptance. Old source workbook statuses are historical hints, not proof of implementation.

### 3.11 DIND

| Milestone | Direction | Maturity / gate |
|---|---|---|
| M0 | Repository/studio identity | Product, rights, source and version policy | Contract-present |
| M1 | Studio experience | Screens, workspaces, shortcuts, accessibility, UX QA | Contract-present |
| M2 | Project and frame-accurate timeline | Project model, rational timebase, tracks, clips | Contract-present |
| M3 | 2D animation and shot direction | Drawings, exposure, interpolation, shot planning | Contract-present |
| M4 | AI generation orchestration | Brief, prompt, model routing, provider job envelopes | Contract-present |
| M5 | Media ingest and playback | Qualified decoders, proxies, real-time viewer | Backend-required |
| M6 | Compositing and final rendering | GPU graph runtime, frame evaluator, encoders | Backend-required |
| M7 | AI provider execution | Credential-safe dispatch, polling, download, retry | Backend-required |
| M8 | Audio post-production | Audio devices, voice/music/effects, real-time mix | Backend-required; audio engine owner remains VentuSample |
| M9 | Release and production hardening | Recovery, performance, packaging, compatibility | Planned |

### 3.12 Noi

1. Codec/container/provider inventory and honest unsupported-format errors.
2. Reliable local playback, seek/pause/timeline, AV sync and resource cleanup.
3. Raw frame extraction and color metadata, LUT application and reference compare.
4. LUT/lens/source provenance, review notes and versioned profiles.
5. DIND/VentuSample handoff using manifests and checksum verification.
6. Offline-first privacy, bounded parsing and package smoke tests.

### 3.13 Kungen

1. Preserve canonical handbook sources, version/citation provenance and terminology.
2. Curriculum graph: Kihon/Kata/Kumite, prerequisites, learning outcomes and safe progression.
3. Lesson formats, time budgets, age/ability adaptation and home-practice notes.
4. Safeguarding, supervision, partner consent, injury response and conduct policy.
5. Offline reader/search/navigation and accessible handbook packaging.

## 4. Reaper automation roadmap — all 20 workstreams

| ID | Priority | Snapshot status | Consolidated workstream |
|---|---|---|---|
| 01-plan-governance | P0 | extend | `project-contract.json`, `docs/DOCUMENTATION_CONTROL.md` |
| 02-organize-triggers | P0 | active | `.github/workflows/verified-auto-merge.yml`, `.github/workflows/update-behind-pr-branches.yml` |
| 03-systematize-sync | P0 | active | `project-contract.json`, `federation/octa-pyramid.v1.json` |
| 04-prioritize-change-flow | P1 | extend | `.github/workflows/improvement-conflict.yml`, `.github/workflows/quality-remediation.yml` |
| 05-refresh-project-config | P0 | active | `project-contract.json`, `.architecture/resilience-policy.json` |
| 06-optimize-toolchain | P1 | extend | `.architecture/resilience-policy.json`, `.architecture/resilience-policy.schema.json` |
| 07-synchronize-branches | P0 | active | `.github/workflows/update-behind-pr-branches.yml` |
| 08-integrate-projects | P0 | active | `project-contract.json`, `federation/octa-pyramid.v1.json` |
| 09-modernize-quality-flow | P0 | active | `.github/workflows/quality-remediation.yml`, `quality-remediation.v1.json` |
| 10-automate-diagnostics | P0 | active | `.github/workflows/quality-remediation.yml`, `.github/workflows/update-behind-pr-branches.yml` |
| 11-structure-test-updates | P0 | active | `.github/workflows/quality-repeatability-native.yml`, `tests/test_parser.c` |
| 12-scale-validation | P1 | extend | `.github/workflows/quality-repeatability-native.yml`, `quality-repeatability-native.v1.json` |
| 13-implement-verification | P0 | active | `.github/workflows/quality-commercial.yml`, `.github/workflows/quality-remediation.yml` |
| 14-coordinate-deployment | P2 | planned | `.github/workflows/verified-auto-merge.yml`, `project-contract.json` |
| 15-consolidate-test-matrix | P1 | active | `.github/workflows/quality-repeatability-native.yml`, `tests/test_parser.c` |
| 16-improve-recovery | P1 | planned | `.architecture/resilience-policy.json`, `.architecture/resilience-policy.schema.json` |
| 17-test-controls | P0 | active | `.github/workflows/quality-remediation.yml`, `tests/test_parser.c` |
| 18-verify-observability | P1 | extend | `.github/workflows/verified-auto-merge.yml`, `.github/workflows/update-behind-pr-branches.yml` |
| 19-document-automation | P1 | extend | `docs/README.md`, `docs/DOCUMENTATION_CONTROL.md` |
| 20-release-publication | P2 | planned | `.github/workflows/verified-auto-merge.yml`, `project-contract.json` |

Статус таблицы — source snapshot, а не автоматическое подтверждение текущего состояния. Any workstream marked active/extend still requires exact source/test evidence before it can be considered verified.

## 5. Reaper language and IDE roadmap

### 5.1 Language editions

| Edition | Milestone | Outcome |
|---|---|---|
| 0.2 | Core modern syntax | Reference + VM behavior; CI/target evidence tracked separately |
| 0.3 | Types and algebraic data | Primitive types, structs/enums, Option/Result, exhaustive pattern match |
| 0.4 | Modules/packages | Namespaces, manifests, semver, lockfile, deterministic offline resolution |
| 0.5 | Collection/iteration | Iterators, lazy pipelines, generators, comprehensions, deterministic iteration |
| 0.6 | Effects/concurrency | Explicit effects, capability-scoped I/O, async, cancellation, channels, bounded concurrency |
| 0.7 | Compiler/native execution | Typed IR, CFG verification, bytecode and C17 parity, reproducible native build |
| 0.8 | Developer toolchain | LSP semantic index, formatter, linter, test runner, package inspection, debugger/profiling |
| 0.9 | Compatibility hardening | Conformance, fuzz, differential engines, ABI/API review, migration, reproducible releases |
| 1.0 | Stable language edition | Frozen grammar/core semantics, stable stdlib/runtime contracts, semver and compatibility policy |

### 5.2 Adapted R7–R14 developer-workbench wave

| Wave | Direction | Current source-reconciled maturity |
|---|---|---|
| R7 | Stable diagnostics | Diagnostic catalogue, stable identifiers, localized descriptions, remediation links. | Implemented |
| R8 | Source-coordinate contract | UTF-8/code-point source coordinates and UTF-16 LSP projection; Unicode/multiline tests. | Implemented |
| R9 | Live editor diagnostics | Open/change/close, versioned diagnostics, background analysis, completion and hover. | Implemented |
| R10 | Navigation/workspace editing | Definition, references, rename, symbols, formatting; workspace indexing limited to open buffers. | Implemented for open-buffer scope |
| R11 | Bounded quick fixes/runtime repair | Conservative local edits; exact-buffer snapshot; isolated replay; no guess for ambiguity or unsafe candidates. | Initial bounded subset implemented |
| R12 | Interactive debugging | Launch, breakpoints, continue/step, stack/locals/terminate; pause/conditional/reverse stepping remain unsupported. | Partial |
| R13 | Native compiler hand-off | Typed IR, C17 lowering and native conformance corpus. | Partial |
| R14 | Release conformance | Exact-head CI, target matrix, install/upgrade/uninstall, artifact provenance and docs. | Partial/continuous gate |

Исторические labels R7–R14 не сохранили полного дословного eight-stage описания. Поэтому последовательность выше адаптирована по актуальным исходникам Reaper, а не выдаётся за точное восстановление старого списка.

## 6. REAPER/MOST — 48 инженерных требований

Это единый crosswalk для grammar, semantic core, typed IR, runtime, native/WASM backends and tooling. Это не 48 самостоятельных проектов.

| # | Требование | Source snapshot |
|---:|---|---|
| 1 | One unambiguous canonical grammar | Partial |
| 2 | Expressions return values | Planned |
| 3 | Explicit immutable and mutable state | Partial |
| 4 | Exhaustive pattern matching | Specified |
| 5 | Left-to-right data pipelines | Implemented |
| 6 | Concise closures and local functions | Partial |
| 7 | Interpolation and robust string literals | Partial |
| 8 | Canonical formatter | Planned |
| 9 | Explicit optional values | Partial |
| 10 | Algebraic data types | Specified |
| 11 | Constrained generics | Specified |
| 12 | Local inference, explicit public contracts | Planned |
| 13 | Refinements and contracts | Specified |
| 14 | Checked, wrapping and saturating arithmetic | Partial |
| 15 | Nominal/newtype domain values | Specified |
| 16 | Explicit effects and pure computation | Partial |
| 17 | Deterministic resource cleanup | Partial |
| 18 | Expected errors versus fatal faults | Partial |
| 19 | Error propagation operator | Planned |
| 20 | Structured error context | Partial |
| 21 | Exhaustive error handling | Planned |
| 22 | Cancellation, deadlines and retries | Specified |
| 23 | Transparent memory and value costs | Partial |
| 24 | Multiple explicit memory strategies | Partial |
| 25 | Structured concurrency | Planned |
| 26 | SIMD and data parallelism | Specified |
| 27 | Explicit data layout and alignment | Specified |
| 28 | Safe, predictable FFI | Partial |
| 29 | Profiling, benchmarks and allocation metrics | Partial |
| 30 | Bounded compile-time computation | Specified |
| 31 | Modules, namespaces and dependency graphs | Partial |
| 32 | Package management and reproducible dependencies | Partial |
| 33 | Compatibility and migration tooling | Planned |
| 34 | Documentation and executable examples | Partial |
| 35 | Test runner and generative testing | Partial |
| 36 | Focused standard library | Partial |
| 37 | Configuration and data formats | Partial |
| 38 | Actionable diagnostics | Partial |
| 39 | Fast incremental feedback | Partial |
| 40 | LSP, debugger and observability hooks | Partial |
| 41 | Static linting and analysis | Partial |
| 42 | Reproducible builds | Specified |
| 43 | Logs, metrics and tracing | Partial |
| 44 | Readability and onboarding | Partial |
| 45 | Safe-by-default unsafe boundaries | Specified |
| 46 | Cross-platform and multi-architecture portability | Partial |
| 47 | GPU and accelerator readiness | Specified |
| 48 | Small, reversible evolution | Partial |

### Практический 10-пунктовый uplift

1. Explicit effects and capability-scoped I/O; transitive effect checks and host enforcement.
2. Type-transparent pipelines and bounded lazy iteration, preserving the existing :: operator.
3. Type narrowing and ADTs; exhaustive enums and Result/Option semantics.
4. Structured actionable diagnostics with stable IDs, source spans, causes and fix-its.
5. Deterministic ownership/resource control: regions, cleanup, allocation and lifetime rules.
6. Gradual typing with explicit strict profile and controlled Any boundaries.
7. Structured errors preserving cause and context; no swallowed failures.
8. Typed/versioned data contracts and bounded deterministic serialization.
9. Coherent formatter/linter/test/LSP/DAP/CLI workflows sharing one semantic source.
10. Versioned ABI/FFI with layout, calling convention, ownership, effects, errors and compatibility tests.



## 7. Game-engine ENG-000…ENG-100 — все 101 записи

Источник: backend/game_engine_roadmap_100.rpr, contract reaper.game-engine-roadmap/100-v1. The workbook’s original Russian status column is retained only as source metadata; it is not used to set maturity.

**Текущий maturity snapshot:** 31 specified, 41 delegated, 3 reference_policy, 24 planned, 2 partial. Это статусы контракта/владельца, не процент завершения движка. ENG-040 partial: fixed-point 2D OBB solver есть, broader 2D/3D scope remains. ENG-042 partial: OBB SAT narrow phase exists, other shapes and CCD remain. Реальные GPU/audio/network/window/process operations delegated to Pytyliki/platform host or owner services.

| ID | Маркер source | Название | Категория | Домен | Владелец | Maturity | Depends |
|---|---:|---|---|---|---|---|---|
| ENG-000 | 0% | Инициализация репозитория и структуры модулей | Core & Build | game.runtime.foundation | reaper | planned | — |
| ENG-001 | 1% | Сборочный контракт Reaper и воспроизводимый pipeline | Core & Build | game.runtime.build | reaper | planned | ENG-000 |
| ENG-002 | 2% | Логгер и уровни трассировки (Trace–Fatal) | Core & Build | game.runtime.diagnostics | reaper | planned | ENG-001 |
| ENG-003 | 3% | Ассерты, краш-дампы и обработчик сигналов | Core & Build | game.runtime.failure_policy | reaper | planned | ENG-002 |
| ENG-004 | 4% | Линейный (Arena) и стековый аллокаторы | Core & Build | game.memory.lifetime | pytyliki | planned | ENG-003 |
| ENG-005 | 5% | Пул-аллокатор фиксированных блоков | Core & Build | game.memory.lifetime | pytyliki | planned | ENG-004 |
| ENG-006 | 6% | Менеджер виртуальной памяти и трекинг утечек | Core & Build | game.memory.lifetime | pytyliki | planned | ENG-005 |
| ENG-007 | 7% | Базовые контейнеры без STL-оверхеда | Core & Build | game.runtime.containers | reaper | planned | ENG-006 |
| ENG-008 | 8% | Система строк, String View и Interning | Core & Build | game.runtime.text | reaper | planned | ENG-007 |
| ENG-009 | 9% | Файловая система VFS и асинхронный I/O | Core & Build | game.resource.lifecycle | platform-host | specified | ENG-008 |
| ENG-010 | 10% | Оконный слой (Win32 API) и High-DPI | Platform & Input | game.input.device_adapter | platform-host | planned | ENG-009 |
| ENG-011 | 11% | Главный цикл приложения (Fixed + Variable Timestep) | Platform & Input | game.simulation.fixed_tick | reaper | specified | ENG-010 |
| ENG-012 | 12% | Абстракция таймера высокого разрешения | Platform & Input | game.input.device_adapter | platform-host | planned | ENG-011 |
| ENG-013 | 13% | Опрос клавиатуры и мыши (Raw Input) | Platform & Input | game.input.device_adapter | platform-host | planned | ENG-012 |
| ENG-014 | 14% | Поддержка геймпадов (XInput / DirectInput) | Platform & Input | game.input.device_adapter | platform-host | planned | ENG-013 |
| ENG-015 | 15% | Буферизация ввода (Input Buffer) для файтинга | Platform & Input | game.input.timeline | reaper | specified | ENG-014 |
| ENG-016 | 16% | Распознавание моушенов (QCF, DP, Charge) | Platform & Input | game.input.timeline | reaper | specified | ENG-015 |
| ENG-017 | 17% | Система маппинга клавиш и профилей игроков | Platform & Input | game.input.timeline | reaper | specified | ENG-016 |
| ENG-018 | 18% | Работа с буфером обмена и системными диалогами | Platform & Input | game.input.device_adapter | platform-host | planned | ENG-017 |
| ENG-019 | 19% | Менеджер потоков и Job System (Work-Stealing) | Platform & Input | game.ai.scheduler | pytyliki | specified | ENG-018 |
| ENG-020 | 20% | Математическая библиотека (Vec2/3/4, Mat4, Quat) | Math & ECS | game.math.fixed | reaper | planned | ENG-019 |
| ENG-021 | 21% | SIMD-ускорение (SSE4.2 / AVX2) для математики | Math & ECS | game.math.fixed | reaper | planned | ENG-020 |
| ENG-022 | 22% | Генератор детерминированного PRNG (xoshiro/PCG) | Math & ECS | game.world.identity | reaper | specified | ENG-021 |
| ENG-023 | 23% | Архитектура ECS: Entity ID и поколения | Math & ECS | game.entity.lifecycle | reaper | specified | ENG-022 |
| ENG-024 | 24% | ECS: Хранилище компонентов (Sparse Set / Archetype) | Math & ECS | game.component.storage | pytyliki | specified | ENG-023 |
| ENG-025 | 25% | ECS: Планировщик систем и граф зависимостей | Math & ECS | game.ai.scheduler | reaper | specified | ENG-024 |
| ENG-026 | 26% | Иерархия трансформаций (Scene Graph) | Math & ECS | game.entity.lifecycle | reaper | specified | ENG-025 |
| ENG-027 | 27% | Система событий и шина сообщений (Event Bus) | Math & ECS | game.simulation.event_bus | reaper | planned | ENG-026 |
| ENG-028 | 28% | Простая машина состояний (FSM) для сущностей | Math & ECS | game.entity.lifecycle | reaper | specified | ENG-027 |
| ENG-029 | 29% | Интеграция модульных юнит-тестов движка | Math & ECS | game.quality.conformance | reaper | planned | ENG-028 |
| ENG-030 | 30% | Инициализация графического API и Swapchain | Rendering | game.render.commands | pytyliki | delegated | ENG-029 |
| ENG-031 | 31% | Управление барьерами памяти и синхронизацией | Rendering | game.render.commands | pytyliki | delegated | ENG-030 |
| ENG-032 | 32% | Абстракция буферов (Vertex, Index, Uniform, SSBO) | Rendering | game.render.commands | pytyliki | delegated | ENG-031 |
| ENG-033 | 33% | Загрузчик текстур и мип-маппинг (RGBA/BCn) | Rendering | game.render.commands | pytyliki | delegated | ENG-032 |
| ENG-034 | 34% | Компиляция шейдеров и Hot-Reload | Rendering | game.render.commands | pytyliki | delegated | ENG-033 |
| ENG-035 | 35% | 2D-рендерер спрайтов и батчинг (Instanced Draw) | Rendering | game.render.commands | pytyliki | delegated | ENG-034 |
| ENG-036 | 36% | 3D-рендерер мешей, PBR-материалы и текстуры | Rendering | game.render.commands | pytyliki | delegated | ENG-035 |
| ENG-037 | 37% | Система камер (2D/3D, орто и перспектива) | Rendering | game.render.commands | pytyliki | delegated | ENG-036 |
| ENG-038 | 38% | Освещение, направленные тени и rim-light | Rendering | game.render.commands | pytyliki | delegated | ENG-037 |
| ENG-039 | 39% | Пост-обработка: Bloom, Tone Mapping, Vignette | Rendering | game.render.commands | pytyliki | delegated | ENG-038 |
| ENG-040 | 40% | Детерминированная 2D/3D физика и гравитация | Physics & Combat | game.physics.world | pytyliki | partial | ENG-039 |
| ENG-041 | 41% | Широкая фаза коллизий (Sweep & Prune / Grid) | Physics & Combat | game.physics.world | pytyliki | delegated | ENG-040 |
| ENG-042 | 42% | Узкая фаза: AABB, OBB, Circle, Capsule | Physics & Combat | game.physics.world | pytyliki | partial | ENG-041 |
| ENG-043 | 43% | Разделение Pushbox, Hurtbox и Hitbox | Physics & Combat | game.physics.world | pytyliki | delegated | ENG-042 |
| ENG-044 | 44% | Система приоритетов ударов и Clash/Trade | Physics & Combat | game.physics.world | pytyliki | delegated | ENG-043 |
| ENG-045 | 45% | Детекция границ арены и Corner Pushback | Physics & Combat | game.physics.world | pytyliki | delegated | ENG-044 |
| ENG-046 | 46% | Рэйкастинг и свип-тесты для снарядов | Physics & Combat | game.physics.world | pytyliki | delegated | ENG-045 |
| ENG-047 | 47% | Физика отскоков: Wall Bounce и Ground Bounce | Physics & Combat | game.physics.world | pytyliki | delegated | ENG-046 |
| ENG-048 | 48% | Отладочная отрисовка хитбоксов (Debug Draw) | Physics & Combat | game.physics.world | pytyliki | delegated | ENG-047 |
| ENG-049 | 49% | Система хитстопа (Freeze Frames) на уровне ядра | Physics & Combat | game.physics.world | pytyliki | delegated | ENG-048 |
| ENG-050 | 50% | Скелетная иерархия, кости и Bind Pose | Animation | game.animation.graph | pytyliki | specified | ENG-049 |
| ENG-051 | 51% | Скиннинг на GPU (Compute / Vertex Shader) | Animation | game.animation.graph | pytyliki | specified | ENG-050 |
| ENG-052 | 52% | Смешивание анимаций (Blend Trees / Crossfade) | Animation | game.animation.graph | reaper | specified | ENG-051 |
| ENG-053 | 53% | Покадровая спрайтовая анимация с фреймдатой | Animation | game.animation.graph | reaper | specified | ENG-052 |
| ENG-054 | 54% | Текстурные атласы и упаковщик спрайтов | Animation | game.animation.graph | reaper | specified | ENG-053 |
| ENG-055 | 55% | Инверсная кинематика (IK) для ног и рук | Animation | game.animation.graph | pytyliki | specified | ENG-054 |
| ENG-056 | 56% | События в анимации (Anim Notifies) | Animation | game.animation.graph | reaper | specified | ENG-055 |
| ENG-057 | 57% | Система частиц (Particle System) и эмиттеры | Animation | game.animation.graph | pytyliki | specified | ENG-056 |
| ENG-058 | 58% | Ленточные шлейфы (Weapon/Limb Trails) | Animation | game.animation.graph | pytyliki | specified | ENG-057 |
| ENG-059 | 59% | Процедурный тряска камеры (Screen Shake) | Animation | game.animation.graph | reaper | specified | ENG-058 |
| ENG-060 | 60% | Инициализация аудио-бэкенда (WASAPI / XAudio2) | Audio | game.audio.graph | pytyliki | delegated | ENG-059 |
| ENG-061 | 61% | Декодирование WAV/PCM16 и потокового OGG/FLAC | Audio | game.audio.graph | pytyliki | delegated | ENG-060 |
| ENG-062 | 62% | Программный микшер с шинами (Master/SFX/BGM/VO) | Audio | game.audio.graph | pytyliki | delegated | ENG-061 |
| ENG-063 | 63% | 3D-позиционирование звука и панорамирование | Audio | game.audio.graph | pytyliki | delegated | ENG-062 |
| ENG-064 | 64% | Пул голосов и защита от клиппинга | Audio | game.audio.graph | pytyliki | delegated | ENG-063 |
| ENG-065 | 65% | Рандомизация питча и громкости SFX | Audio | game.audio.graph | pytyliki | delegated | ENG-064 |
| ENG-066 | 66% | Адаптивный музыкальный контроллер (Слои/Stems) | Audio | game.audio.graph | pytyliki | delegated | ENG-065 |
| ENG-067 | 67% | Система реверберации и DSP-фильтров | Audio | game.audio.graph | pytyliki | delegated | ENG-066 |
| ENG-068 | 68% | Синхронизация звуковых событий с хитстопом | Audio | game.audio.graph | pytyliki | delegated | ENG-067 |
| ENG-069 | 69% | Защита от аудио-просадок при сворачивании окна | Audio | game.audio.graph | pytyliki | delegated | ENG-068 |
| ENG-070 | 70% | Единый формат ассет-паков (.pak / .dat) | Assets & UI | game.resource.lifecycle | platform-host | specified | ENG-069 |
| ENG-071 | 71% | Асинхронная подгрузка ресурсов (Asset Streaming) | Assets & UI | game.resource.lifecycle | platform-host | specified | ENG-070 |
| ENG-072 | 72% | Hot-Reload ассетов (текстуры, конфиги, фреймдата) | Assets & UI | game.resource.lifecycle | platform-host | specified | ENG-071 |
| ENG-073 | 73% | Сериализация сцен и настроек (JSON / Binary) | Assets & UI | game.persistence.snapshot | platform-host | delegated | ENG-072 |
| ENG-074 | 74% | Система локализации и таблиц строк (UTF-8) | Assets & UI | game.ui.localization | reaper | planned | ENG-073 |
| ENG-075 | 75% | Рендеринг шрифтов (SDF / MSDF Bitmap Fonts) | Assets & UI | game.ui.presentation | platform-host | delegated | ENG-074 |
| ENG-076 | 76% | Ядро UI-фреймворка (Layout, Anchors, Bento) | Assets & UI | game.ui.presentation | platform-host | delegated | ENG-075 |
| ENG-077 | 77% | Анимации интерфейса и Glassmorphism-шейдер | Assets & UI | game.ui.presentation | platform-host | delegated | ENG-076 |
| ENG-078 | 78% | Встроенный редактор / оверлей (ImGui) | Assets & UI | game.ui.presentation | platform-host | delegated | ENG-077 |
| ENG-079 | 79% | Система сохранений прогресса и настроек | Assets & UI | game.persistence.snapshot | platform-host | delegated | ENG-078 |
| ENG-080 | 80% | Низкоуровневый UDP-сокет и сериализация битов | Netcode & Scripting | game.network.session | platform-host | delegated | ENG-079 |
| ENG-081 | 81% | Слой синхронизации времени и RTT/Jitter | Netcode & Scripting | game.network.session | platform-host | delegated | ENG-080 |
| ENG-082 | 82% | Детерминированный снапшот состояния игры | Netcode & Scripting | game.replay.journal | reaper | specified | ENG-081 |
| ENG-083 | 83% | Rollback-неткод (предсказание и откат кадров) | Netcode & Scripting | game.network.session | platform-host | delegated | ENG-082 |
| ENG-084 | 84% | Компенсация задержки (Input Delay 0–4f) | Netcode & Scripting | game.network.session | platform-host | delegated | ENG-083 |
| ENG-085 | 85% | Лобби, матчмейкинг и защита от десинков | Netcode & Scripting | game.network.session | platform-host | delegated | ENG-084 |
| ENG-086 | 86% | Система записи и воспроизведения реплеев | Netcode & Scripting | game.replay.journal | reaper | specified | ENG-085 |
| ENG-087 | 87% | Скриптовый слой для логики бойцов и режимов | Netcode & Scripting | game.script.sandbox | reaper | specified | ENG-086 |
| ENG-088 | 88% | Деревья поведения и ИИ-бот (Behavior Trees) | Netcode & Scripting | game.ai.scheduler | reaper | specified | ENG-087 |
| ENG-089 | 89% | API для модов и пользовательских сценариев | Netcode & Scripting | game.mod.package | platform-host | specified | ENG-088 |
| ENG-090 | 90% | Встроенный CPU/GPU профайлер (Tracy / зоны) | Optimization & Ship | game.performance.policy | reaper | reference_policy | ENG-089 |
| ENG-091 | 91% | Оптимизация кэш-промахов и выравнивания структур | Optimization & Ship | game.performance.policy | reaper | reference_policy | ENG-090 |
| ENG-092 | 92% | Пакетный рендер и отсечение невидимого (Culling) | Optimization & Ship | game.render.commands | pytyliki | delegated | ENG-091 |
| ENG-093 | 93% | Анализ графических кадров (RenderDoc) | Optimization & Ship | game.render.commands | pytyliki | delegated | ENG-092 |
| ENG-094 | 94% | Автоматизированные стресс-тесты и soak-тест | Optimization & Ship | game.quality.conformance | reaper | planned | ENG-093 |
| ENG-095 | 95% | Проверка стабильности 60 FPS на мин. железе | Optimization & Ship | game.performance.policy | reaper | reference_policy | ENG-094 |
| ENG-096 | 96% | Конвейер CI/CD и автоматическая сборка билдов | Optimization & Ship | game.release.pipeline | platform-host | planned | ENG-095 |
| ENG-097 | 97% | Инструменты телеметрии и краш-репортинга | Optimization & Ship | game.telemetry.metrics | reaper | specified | ENG-096 |
| ENG-098 | 98% | Упаковщик релиза и проверка целостности | Optimization & Ship | game.release.pipeline | platform-host | planned | ENG-097 |
| ENG-099 | 99% | Документация архитектуры и API движка | Optimization & Ship | game.documentation.contract | reaper | planned | ENG-098 |
| ENG-100 | 100% | Финальный релизный замороз (Gold Master 100%) | Optimization & Ship | game.release.pipeline | platform-host | planned | ENG-099 |

Категории 101-step plan: Core & Build (0–9), Platform & Input (10–19), Math & ECS (20–29), Rendering (30–39), Physics & Combat (40–49), Animation (50–59), Audio (60–69), Assets & UI (70–79), Netcode & Scripting (80–89), Optimization & Ship (90–100).

**Ownership correction:** engine catalog historically assigned audio mechanics to Pytyliki in some rows; system audio creation/DSP/product ownership remains in VentuSample. Pytyliki owns low-level native/ABI/device mechanisms only when specifically justified by a qualified boundary; VentuSample owns audio domain runtime, render, packs, mixing and output. Reconcile ENG-060…ENG-069 adapters accordingly before claiming execution.



## 8. Domain-specific additional waves and plans

### 8.1 Pytyliki P7–P14 (adapted sequence)

| Wave | Workstream |
|---|---|
| P7 | Диагностики и стабильные коды | Единый error registry; стабильные IDs; source coordinates; CLI/Shell completion. |
| P8 | Self-test и воспроизводимость | Self-test, smoke suite, portable test fixtures, strict option tables. |
| P9 | Fuzz и boundary hardening | Fuzz harness, malformed input, overflow, parser and ABI boundaries. |
| P10 | Измерения и telemetry evidence | Deterministic measurements, bounded workloads, host/compiler provenance. |
| P11 | Win32 session and UI parity | Sessions, DPI, accessibility, keyboard/focus, high-resolution UI scaling. |
| P12 | ABI/contracts and integration | Versioned C ABI/layouts, DAK adapters and cross-project consumers. |
| P13 | Performance and packaging | Target benchmarks, reproducible Windows artifacts and release manifest. |
| P14 | Release/compatibility gate | Integration conformance, migration compatibility, release verification; target-only claims. |

### 8.2 VentuSample V7–V14 (adapted sequence)

| Wave | Workstream |
|---|---|
| V7 | Cohesive packs | One-shots, loops, chops, stems, naming/metadata and pack manifests. |
| V8 | Seeded generation | Deterministic generation IDs, seed propagation and variation provenance. |
| V9 | Offline rendering reliability | Offline render, import/export formats, sample-rate conversion, buffer and channel bounds. |
| V10 | DSP quality | Peak/clipping/silence/transient/loudness/QC fixtures; callback safety. |
| V11 | Workstation workflow | Session/project model, source management, editing, preview, export. |
| V12 | Plugin and host boundaries | Versioned plugin/API surfaces; explicit VST SDK, host and real-time qualification. |
| V13 | Cross-project integration | Typed creative events, Reaper policy, DIND/Noi/game consumers without duplicate DSP. |
| V14 | Packaging and release evidence | Reproducible packs, license/source provenance, checksums and supported target matrix. |

### 8.3 OPlague O7–O14 (adapted sequence)

| Wave | Workstream |
|---|---|
| O7 | Evidence quality | Source attribution, immutable snapshots, stable error states and evidence classes. |
| O8 | Package parser hardening | Archive bounds, traversal prevention, nesting, expanded size and malformed INF/UDRV tests. |
| O9 | Compatibility graph | Hardware IDs, OS/build/arch, package claims and evidence provenance kept separate. |
| O10 | Security policy integration | BAV/Beelzebul rule IDs, severity, deterministic policies and false-positive review. |
| O11 | Approval/recovery lifecycle | Preview/execution split, user approval, rollback/restore readiness and audit receipts. |
| O12 | App guard coverage | Bounded static/runtime guard contracts; not a claim of complete antivirus protection. |
| O13 | Release integrity | Signed/provenance package verification, version compatibility and integrity checks. |
| O14 | Target qualification | Only tested/approved target-specific management operations; no implicit driver installation. |

These wave sequences synthesize the broad P/V/O stage labels and checked repository ownership. They are an updated practical mapping, not a verbatim reconstruction of undocumented historical stage definitions.

### 8.4 DAK Mora M0–M4

| Stage | Goal |
|---|---|
| M0 | Host shell hardening | Qt host shell reference, UI contracts, tokens, conformance tests |
| M1 | Freestanding UI core | Port widgets to C11 library; software compositor/layout; boot to native static test pattern |
| M2 | System integration | SAM telemetry to system bar; workspace switch via kernel IPC; first native app |
| M3 | Application ecosystem | Reaper/VentuSample surfaces through DABI64; capability prompts; performance qualification |
| M4 | Polish and certification | Accessibility, keyboard navigation, recovery UI, audit and release evidence |

Mora host-shell completion does not certify a running kernel, native compositor, DABI64 app launcher or hardware acceleration. The native path needs kernel IPC, surface/window lifecycle, bounded allocations, input/capability policy, recovery and target verification.

### 8.5 DAK runtime capability completion RCC-0…RCC-4

- RCC-0: capability and owner inventory; distinguish existing kernel service from host preview/mock.
- RCC-1: contract/ABI freeze, versioned descriptor, typed inputs/outputs and permission model.
- RCC-2: actual kernel/host provider implementation with bounded operations and negative tests.
- RCC-3: load/unload or enable/disable, rollback/recovery, crash isolation and lifecycle tests.
- RCC-4: target-qualified capability release with source revision, test receipt, ABI compatibility and explicit approval.

Kernel extension, driver or firmware effects must not be promoted by an API stub, callback registration or generated UI.

## 9. Cross-repository integration graph — 55 historical links

These are preserved from the 2026-12-04 Library connection map. They are **candidate architecture edges**, not a statement that all providers/consumers still exist or that all 55 edges currently pass tests. For every edge, re-pin both repositories and verify schema, ownership, exact revision, positive/negative/boundary tests before promotion to active.

### Reaper ↔ DAK

1. Reaper .rpr policy files → DAK kernel contracts: DAK tests are authored as Reaper policy contracts and run in the reference runtime.
2. DAK federation repository pins → Reaper commit: DAK pins the exact Reaper revision; updates require reviewed source changes.
3. Reaper Typed IR → DAK Capability Ledger: typed integer/resource contracts map to generation-bound grants under DAK enforcement.
4. DAK boot marker → Reaper conformance: boot markers are consumed by native conformance tests where the path exists.
5. Reaper native backend → DAK host-tool builds: compiler outputs can build host utilities; this does not make Reaper the DAK kernel.
6. DAK performance policy → Reaper system functions: resource/latency policies are checked against bounded system contracts.
7. Reaper CapsuleStore → DAK session snapshots: session data is consumed through versioned snapshot contracts.
8. DAK Mora layout policy → Reaper UI adapters: layout policy is consumed by supported UI adapters.
9. Reaper GodRa frontend → DAK math invariants: formal syntax/semantic bridges for numeric/system invariants.
10. DAK LCO evidence → Reaper evidence APIs: continuity/evidence schemas bridge to Reaper policy.
11. Reaper Result/error builtins → DAK policy validation: structured outcomes are consumed by DAK system contracts.
12. DAK recovery/capsule flows → Reaper restore policy: recovery state and validation are versioned and fail closed.

### Reaper ↔ Pytyliki

13. Pytyliki C11 core → Reaper FFI bridge: native library integration through typed/explicit ABI boundary.
14. Reaper CPU profile request → Pytyliki CPUID: processor feature inventory returned as read-only evidence.
15. Pytyliki PCM/DSP primitives → Reaper numerical contracts: native bounded operations with parity tests.
16. Reaper native backend → Pytyliki target profiles: target and ABI constraints are supplied by Pytyliki.
17. Pytyliki benchmark → Reaper latency budgets: measured, source-attributed profiles tune planning inputs.
18. Reaper embedded budget → Pytyliki ELF/section analysis: native binary inspection returns evidence to Reaper.
19. Pytyliki plugin catalog → Reaper typed catalog handling: catalog metadata is validated before consumption.
20. Reaper metric-space contracts → Pytyliki vector primitives: native vector execution only with differential parity.

### Reaper ↔ VentuSample

21. VentuSample pack manifest → Reaper JSON/schema parser: import and validate versioned pack manifests.
22. Reaper export intent → VentuSample pack export: atomic output and provenance are performed by VentuSample/host adapter.
23. VentuSample cadence/QC evidence → Reaper metric contracts: bounded metrics and provenance, not audio ownership migration.
24. Reaper content workflow → VentuSample offline rendering: creative planning is separated from DSP/render execution.
25. VentuSample deterministic seed → Reaper snapshot metadata: seed and variation provenance are replayable.
26. Reaper impact ranking → VentuSample profile selection: ranking produces recommendations; producer retains approval.
27. VentuSample script surface → bounded execution: only explicit supported sandbox/host capabilities; never arbitrary script execution.

### Reaper ↔ OPlague

28. OPlague device inventory → Reaper evidence normalization: snapshots are source-attributed and read-only.
29. Reaper comparison policy → OPlague snapshot comparison: policy requests are consumed by OPlague evidence providers.
30. OPlague UDRV schema → Reaper typed registry: static structure validation only, no installation authority.
31. Reaper secret-patrol policy → OPlague text inspection: scan results are findings, not a complete security certification.
32. OPlague GPU telemetry → Reaper metric normalization: telemetry retains source, target and sampling provenance.
33. Reaper driver manifest planning → OPlague candidate matching: candidate match remains non-authoritative until approved.

### Historical Reaper ↔ Ynifed

34. Historical Ynifed Reaper source contracts: treat as external/historical until a current repository and revision are confirmed.
35. Historical Ynifed CLI validation → Reaper checks: candidate adapter requiring current source pin.
36. Reaper Result types → historical Ynifed snapshot evolution: keep transformations explicit and auditable if re-adopted.
37. Historical Ynifed GraphML/JSON export → Reaper serialization: only re-enable after repository presence and schema pins.
38. Reaper capsule backup → historical Ynifed archive: candidate link; do not assume MEMENTO/Ynifed remain current projects.

### Historical Reaper ↔ MEMENTO

39. Historical MEMENTO capsule schema → Reaper storage: keep local-first and ownership boundaries if project is restored.
40. Reaper checkpoint → historical MEMENTO versioning: migration and idempotency tests required.
41. Historical recovery policy → Reaper restore validation: no silent state overwrite.
42. Reaper epoch arenas → historical MEMENTO lifetime grouping: memory lifetime semantics are not persistence semantics.

### Reaper ↔ Kaskad

43. Kaskad JS/web views ↔ Reaper DOM adapters: UI bridge only, canonical mathematics stays in Kaskad.
44. Reaper theory-claim DAG → Kaskad graph views: preserve claim IDs, assumptions and evidence classes.
45. Kaskad research archive → DAK catalog: candidate indexed resource; no claim of DAK-hosted complete archive.
46. Reaper neural/system catalog → Kaskad research profiles: catalog data requires provenance and separate proof status.

### DAK ↔ Pytyliki

47. Pytyliki CPUID → DAK processor capability profile: read-only CPU feature evidence used to select supported targets.
48. DAK host broker → Pytyliki DXGI/PDH telemetry: telemetry adapter with explicit host/session authority.
49. Pytyliki embedded inspection → DAK boot validation: binary/boot artifact evidence, not boot authorization.
50. DAK DABI64 Process ABI ↔ Pytyliki capability/layout contracts: DAK remains grant authority; Pytyliki supplies native layout evidence.

### DAK ↔ VentuSample

51. VentuSample waveform preview → DAK Mora desktop: presentation-only waveform view.
52. DAK audio routing → VentuSample offline render: host audio routing is separate from offline render engine; no claim of real-time path until qualified.
53. VentuSample pack manifest → DAK ecosystem payload: package inclusion requires license, hash and release gate.

### DAK ↔ OPlague

54. OPlague UDRV evidence → DAK driver runtime: packages are inspected and admitted by DAK only after capability and signature checks.
55. DAK capability ledger → OPlague compatibility graph: use versioned, read-only grant/evidence exports; no authority inversion.

**Integration edge states:** candidate → specified → implemented on producer → implemented on consumer → bidirectional conformance → target verified. An open PR or registry edge cannot skip stages. Typed IR and Plan IR are distinct; Plan IR is not a capability token. DAK alone grants kernel/device capabilities.

## 10. Security, hardware and performance initiatives

### BAV / Beelzebul / Weelzevul lineage

- One canonical security policy/rule registry; stable rule IDs, severity, evidence sources, policy version and false-positive handling.
- Per-repository adapters in Reaper, DAK, Pytyliki, OPlague, VentuSample and other active owners according to actual runtime responsibility.
- Historical “66 rules” and “666 guard levels” are catalogue/coverage targets, not a declaration of protection or security certification.
- Read-only inspection is separate from enforcement; host/OS owner controls any state-changing operation.

### Atomic-Quantum 133 / Psychoporter 666 / hardware evolution

- Atomic-Quantum 133 is treated as a bounded classical state-vector simulator with 133 stable identifiers; it is not quantum hardware or quantum advantage.
- Hardware Graph Planner has native C17 source and tests for deterministic CPU/GPU DAG planning/cost estimates; this is not physical GPU dispatch.
- AtomForge and QuantumLab remain candidate-generation/benchmark workstreams; Psychoporter Driver Analysis remains inspection/proposal unless an authorized host adapter is qualified.
- A target profile, benchmark throughput or MMIO schema is not device authority. DAK grants capabilities; physical MMIO/DMA/interrupt/driver lifecycle needs target qualification and human approval.

### Performance/architecture targets

Consider E2K/VLIW, SIMD, fixed-point, cache alignment, zero-copy DMA, CPU pinning, LTO and multicore scheduling only on named toolchain/target profiles and measured workloads. No universal speedup or target support claim is inferred from a CMake toolchain file or architecture note.

## 11. Product and system application catalogs

### 11.1 Reaper in-process products (not separate apps/repos)

- Operandu — bounded value/type inspection
- Dropaul — dependency DAG planning and approval-gated registered operations
- Zdoro — workspace integrity/baseline inspection
- Pyemont — source/project inventory
- Dilly — design-token consistency lint
- Baplap — deterministic local file index with SHA-256
- Sretuo — quality/test discovery and plan output
- Kali — static secret-pattern scan (not full security audit)
- Zalam — versioned contract validation
- Liur — repository size/largest-file metrics
- Keel Koh — Markdown heading/link index
- Vorof — static Python AST/symbol/import inspection
- Vprof — static code-shape metrics (not live profiling)
- Profe — source parseability baseline
- Prossee — dependency graph validation and dry-run order
- Vprossee — requirement/evidence completeness matrix
- Professiya — repository-grounded learning paths
- Profevo — compatibility-aware migration proposals

These are bounded package services and registries; they are not proof that a full desktop product or runtime capability exists. Dropaul plans/dispatches only registered operations under explicit approval; it does not run arbitrary shell commands.

### 11.2 DAK/Mora product concepts

- Reaper IDE / Studio — язык, редактор, диагностики, LSP/DAP.
- DAK Mora Shell — desktop/workspaces/window manager/compositor; current OS maturity is independent of UI mockups.
- Illidia / DAKBridge — launcher and compatibility boundary for external Wine/Proton/Lutris providers; not a kernel feature.
- VentuSample — all audio authoring, DSP, generation, sample packs, mixing and output.
- Kavun — photo/gallery concept; owner and implementation status require source reconciliation.
- Ka-bon — finance/expenses concept; must not inject monetary/day-budget mechanics into unrelated products.
- Cockos — earlier audio-system UI concept; merge into VentuSample/DAK app integration only if current product decision confirms it.
- Gloverty — automation/gestures concept; no unverified standalone repository assumed.
- Po — notes/ideas concept; no unverified standalone repository assumed.
- Unify — project/synchronization concept; no unverified standalone repository assumed.
- CineForge — Hollywood stem/sample/media-engine concept; audio generation remains VentuSample, video planning/render jobs DIND.
- DuckStory, UTKA, Modniy, BAV, Weelzevul — initiative/brand/security/workflow names, not current GitHub repositories unless source registry confirms otherwise.

### 11.3 System-utility backlog

Ниже сохранён utility idea catalog из разговоров. Он должен стать owner-mapped, versioned and tested inventory, а не быть автоматически объявленными системными командами.

1. sysmon-pulse
2. fd-watch
3. mmap-bench
4. dir-tree-diff
5. inotify-exec
6. proc-env-dump
7. disk-hotspots
8. cgroup-runner
9. netns-sandbox
10. lockfile-guard
11. signal-tracer
12. fs-dedup-scan
13. tmp-reaper
14. elf-section-map
15. pe-header-peek
16. strace-lite
17. ringbuf-logger
18. udev-hook-sim
19. mount-audit
20. cpu-affinity-pin
21. pagecache-dropper
22. socket-fd-peek
23. core-dump-triage
24. cron-dryrun
25. service-watch
26. bin-patcher
27. hex-diff
28. file-magic-db
29. swap-pressure
30. io_uring-echo
31. epoll-mux
32. kqueue-watch
33. dev-null-tap
34. sparse-hole-map
35. xattr-sync
36. acl-lint
37. zombie-reaper-init
38. oom-score-map
39. sysfs-browser
40. boot-stage-timer
41. fd-leak-hunt
42. mem-leak-canary
43. slab-top
44. irq-balance-check
45. clock-jitter
46. entropy-gauge
47. chroot-builder
48. seccomp-gen
49. capability-audit
50. thermal-log
51. usb-tree-dump
52. pci-bar-info
53. nvme-smart-watch
54. block-trace-parse
55. fs-quota-check
56. symlink-loop-find
57. atomic-write
58. tail-follow-rot
59. pipe-tee-split
60. env-subst-strict
61. umask-check
62. locale-sanity
63. timezone-drift
64. pidfile-check
65. job-queue-mem
66. worker-pool-rx
67. rwlock-contend
68. spinlock-sim
69. barrier-sync
70. shm-ring-inspect
71. unix-sock-proxy
72. fd-pass-demo
73. coredump-clean
74. boot-arg-lint
75. module-dep-graph
76. page-size-probe
77. madvise-bench
78. file-lock-tree
79. watchdog-ping
80. sysinfo-snapshot
81. btrfs-snap-diff
82. zfs-arc-stats
83. ext4-frag-check
84. inodes-watch
85. dir-size-cache
86. file-age-hist
87. ext-hist
88. zero-byte-hunt
89. line-ending-norm
90. bom-stripper
91. chmod-batch
92. chown-dry
93. tar-peek
94. zip-crc-verify
95. zstd-bench
96. chunk-split
97. chunk-join
98. delta-patch
99. memfd-exec
100. proc-maps-view

Правила принятия utility: один canonical owner; stable CLI contract; bounded input/output/runtime; no privileged effects by default; positive/negative/edge tests; platform support declared; docs and receipts. DAK owns privileged OS services, Pytyliki native host diagnostics, Reaper policy/analysis and Builder-UPT build orchestration.

### 11.4 Audio-plugin and creative product inventory

- Идеи о 66 audio plugins и 133 atomic/quantum plugin concepts остаются каталогами для inventory/reconciliation; названия/счётчики не являются implementation evidence.
- Sample packs, chops, loops, stems, DSP, mastering, generation, plugin output and audio-device routing belong to VentuSample.
- DIND plans video/animation; Noi validates playback/raw frames and visual grading. They consume audio artifacts/events but do not duplicate DSP.

## 12. Cross-project product initiatives

| Инициатива | Согласованная постановка | Владелец/граница |
|---|---|---|
| Modniy / shared capability convergence | Common config, diagnostics, telemetry, logs, import/export, validation, accessibility and UI primitives; assign one owner per shared capability. | Reaper owns contracts; native owner implements mechanism; product repos consume adapters. |
| BAV security and application guard | Rule registry, evidence, deterministic decisions, CI and product-specific adapters. | DAK privileged enforcement; OPlague evidence; Reaper policy; no protection claims without tests. |
| Mora | Consistent DAK desktop shell, focus, windows, workspaces, app catalog, notifications, accessibility and low idle overhead. | DAK only. |
| Illidia / DuckBridge | User-space app/game launch brokerage with capability prompts and compatibility provider contract. | DAK; Wine/Proton/Lutris are external. |
| CineForge | Video/audio stem and sample pack workflows; split media planning from audio generation. | DIND video job planning; VentuSample audio/DSP. |
| UTKA / DuckStory | Branding, documentation, media and content concepts. | Product initiative until explicit repo/owner/source manifest exists. |
| Independent Review / QWEN Forge / Neural Catalog | Contract profiles, review/evaluation and integration metadata. | Candidate systems; pin current schemas and do not infer providers from names. |

## 13. Standard maturity and acceptance rules

Use the following one common state model across portfolio workstreams:

| State | Meaning | Minimum evidence |
|---|---|---|
| idea | Untriaged suggestion/catalog item | Owner candidate and problem statement |
| specified | Requirement/contract documented | Versioned schema/spec and acceptance tests designed |
| planned | Accepted but not yet implemented | Owner, dependency, task and gate |
| ready | Dependencies/inputs/adapter available | Exact source SHA, verified prerequisite receipts, permissions |
| in_progress | Bounded implementation has started | Work record and current head SHA |
| implemented | Artifact exists | Changed source/docs/config paths, local test results still separate |
| partial | Only declared subset exists | Exact implemented subset + known exclusions |
| delegated | Mechanism owned by native/platform provider | Contract plus provider and target test still required |
| verified | Acceptance tests pass on exact revisions/target | CI run ID, source/head SHA, logs, artifact/evidence digest |
| blocked | External dependency/check/permission missing | Concrete blocker, evidence needed, next safe action |
| superseded | Newer canonical entry replaces it | Link to successor and reason |
| released | Protected release completed | Signed/provenance artifact, target qualification and approvals |

### Definition of done for every roadmap item

1. One owner, one canonical source and versioned inputs/outputs.
2. Positive, negative, malformed input, boundary, overflow and permission-denial tests as applicable.
3. Deterministic replay or explicit nondeterminism.
4. Resource limits, timeout, cancellation, idempotency and failure cleanup.
5. ABI/API/schema/source compatibility review.
6. Exact base/head SHA, changed paths, toolchain, commands, exit codes and evidence digest.
7. CI/review gates are green; target claims are limited to targets actually run.
8. Docs/migration/rollback notes are updated.
9. No completion claim from a roadmap row, mock, schema, source catalogue or open PR alone.

### Cross-repository change sequence

Observe → resolve canonical owner → validate contract → implement provider → implement consumer adapter → conformance both sides → exact target integration → review → remote reconciliation. Each arrow requires its own evidence; a candidate integration edge is not automatically active.

## 14. NEXT-10 rolling operating cycle

Before each substantial task, record Known / Inferred / Unknown and ten next concrete outcomes. Each outcome has dependencies, acceptance evidence, risk, confidence and status. Execute only the first ready step, then reforecast after pass/failure/scope change.

1. Reconcile exact repository heads, PRs, branch policies, test workflows and source inventories.
2. Identify blockers and classify failures (code defect, pre-existing CI, startup failure, unavailable adapter, missing permission).
3. Repair proven root causes with focused regression tests.
4. Select dependency-ready item and verify owner/contract.
5. Create/update implementation on feature branch with pinned base SHA.
6. Run bounded local verification/Builder-UPT plan and relevant repo CI.
7. Capture evidence receipt with commands, exit codes, hashes, run IDs and artifact digest.
8. Submit PR/review request through SAM and preserve branch protections.
9. Reconcile exact remote PR/head/check/review state; no premature merge claim.
10. Update the canonical master stage/maturity and refill NEXT-10 from current facts.

### Current portfolio adoption NEXT-10 snapshot

| # | Next action | Snapshot status |
|---:|---|---|
| 1 | Check all 12 product roadmap PR heads and CI status | in_progress at last observed snapshot |
| 2 | Fix actionable CI failures; keep missing startup logs unresolved | blocked by exact diagnostics |
| 3 | Review/merge 12 product PRs only after each repo’s own checks/review | blocked by 1–2 |
| 4 | Verify each task record, roadmap and evidence schema on main | blocked by 3 |
| 5 | Run Reaper controller and global 13-repo gate on exact head | blocked by 4 |
| 6 | Implement Builder-UPT bounded host adapter | planned |
| 7 | Implement SAM PR/reconciliation adapter | planned |
| 8 | Connect Reaper step executor and run non-mutating dry-run | planned |
| 9 | First systems vertical slice: Pytyliki ↔ DAK ↔ OPlague | planned |
| 10 | First game/media vertical slice: HopeYouRise ↔ Potreby ↔ VentuSample/DIND/Noi | planned |

Last observed blockers on 2027-01-01: VentuSample PR #808 showed Native DSP and Qt validation failure with zero returned jobs; Kaskad PR #666 showed startup_failure with zero returned jobs; Potreby #204 had no PR-associated workflow returned in that query; Reaper #1522 was Draft pending other repo main-branch adoption. This is a historical CI snapshot, not a current run result; re-fetch before acting.

## 15. Reaper automatic step realization

Reaper controller files already present on the working branch:

- automation/portfolio/roadmap_controller.rpr — pure admissibility/state-transition/receipt policy.
- automation/portfolio/step_executor.rpr — typed dispatch-envelope builder; it does not execute shell/network/device actions.
- automation/portfolio/host-adapter-contract.v1.json and portfolio-step-envelope.v1.schema.json — request/receipt contracts.
- tests/portfolio_roadmap_controller.rpr — policy conformance suite.
- portfolio-roadmap.v1.json — current machine-readable 13-repository P0–P7 projection.

**Not yet end-to-end operational:** actual audited host adapters in Builder-UPT and SAM still need implementation and connection. Reaper remains policy-only. No direct main writes, merges, deployment, publication, driver install, firmware flash, secret rotation or destructive cleanup are permitted by this controller.

## 16. Source register and consolidation policy

Each supporting document remains available for technical detail and provenance. It no longer competes with this master for cross-project priority, milestone order or status vocabulary.

| Source owner | Source document / collection | What is preserved here |
|---|---|---|
| Reaper | docs/AUTOMATION_ROADMAP.md | 20 направления автоматизации; встраивается в мастер-реестр. |
| Reaper | NEXT10_DEVELOPMENT_FORECAST.md | Нормативный rolling forecast; остаётся методикой пересчёта, а конкретный горизонт хранится в master. |
| Reaper | docs/ECOSYSTEM_RECONSTRUCTION_BACKLOG_V1.md | Исторические требования и cross-repo initiatives; часть repo inventory старше текущего набора. |
| Reaper | docs/ENGINEERING_48_ROADMAP.md | 48 инженерных требований языка/компилятора. |
| Reaper | docs/LANGUAGE_ROADMAP_0.3_PLUS.md | Версии Reaper 0.2–1.0. |
| Reaper | docs/RELEASE_ROADMAP_AI.md | IDE end-to-end delivery. |
| Reaper | docs/REAPER_R7_R14_RECONCILIATION_V1.md | Согласование R7–R14 с текущим исходным кодом. |
| Reaper | docs/LEGACY_ECOSYSTEM_ADOPTION_V1.md | Перенос исторических ReaperCripple/E2K решений в актуальные владельцы. |
| Reaper | docs/REAPER_GAME_ENGINE_ROADMAP_100_V1.md | Интерпретация 101-stage workbook и уровни зрелости. |
| Reaper | backend/game_engine_roadmap_100.rpr | Машиночитаемый источник ENG-000…ENG-100; 101 записей. |
| Reaper | docs/HARDWARE_EVOLUTION_ENGINE.md | Atomic-Quantum 133, hardware graph, Psychoporter and adapter maturity. |
| Reaper | docs/FOUNDATIONAL_FRAMEWORKS_26_30.md | Frameworks 26–30; не отдельные приложения. |
| Reaper | docs/INTERNAL_PRODUCTS.md | 18 in-process product services внутри Reaper package. |
| Reaper | docs/DIND and ecosystem_parts/dind/docs/roadmap.rpr | M0–M9 для studio, timeline, animation, AI job orchestration and backend release. |
| Reaper | docs/PORTFOLIO_AUTOMATIC_STEP_EXECUTION_V1.md + portfolio-roadmap.v1.json | Предыдущая 13-repo automation/policy layer; интегрирована в этот мастер. |
| DAK / Library | 00-MASTER-ARCHITECTURE.md | Главная схема Reaper/Pytyliki/DAK/OPlague/VentuSample/Kaskad. |
| DAK / Library | DUCK_RUNTIME_CAPABILITY_COMPLETION.md | RCC-0…RCC-4, kernel extensions, ABI/load/unload/recovery gates. |
| DAK / Library | Mora native-shell roadmap | Host shell → freestanding UI core → system integration → app ecosystem → qualification. |
| DAK / Library | Potreby combat NEXT-10 and legacy roadmap | Historical/alternative Potreby combat path; must reconcile to current Potreby repo before adoption. |
| Library | Reaper_Game_Engine_Roadmap_0_to_100.xlsx | 4-tab workbook; 101 engine items plus supporting game feature and QA lists; original statuses are not proof. |
| Library | Reaper_Pytyliki_Institutionalization_Plan.docx | P0–P7 governance and adoption gates. |
| Library | 2026-12-04 cross-repository connections (55 items) | Historical candidate graph. All 55 edges require current pinned producer/consumer evidence. |
| Library | VentuSample Audio Upgrade implementation pack | Resampling, export formats, deterministic Generation Assistant, DSP QC; the original pack was described as unapplied. |
| Library | Ivan-VHS repository improvement audit (2026-12-09) | Historic repo inventory and CI snapshot; not current status. |
| Current GitHub | 13 per-repository PORTFOLIO_ROADMAP_2027.md files and local task records | Current branch contributions prepared in this task; PRs remain open until merged. |
| Current GitHub | portfolio-integration-contract.v1.schema.json in each product repo | Role-specific evidence contracts prepared in the same branch. |

### Historical sources requiring re-validation

- The old eight-repository map and 55 links include Ynifed and MEMENTO, which are not in the current 13-repository live inventory returned for this task. Preserve those edges as historical candidate data only.
- Older Potreby/Ivan/Mora Library roadmaps disagree with the current live Potreby game definition. Current repository source wins until explicit product re-scope.
- Old workbooks include source statuses like “Готово” and 0–100 progress labels. These are not runtime/build proof; the Reaper catalog maturity is authoritative for the ENG catalog.
- Old ReaperCripple and other historical repository names are lineage, not separate current products unless a live repository/source pin is confirmed.
- 66 security rule and 666 app-guard counts, 66 audio-plugin ideas, 133 atomic/quantum concepts and 100+ utility names are catalogs or requests; they must be enumerated, assigned owners and tested before describing them as shipped products.

## 17. Single-master maintenance rules

1. Add new ideas only to the relevant owner section in this master, with stable ID, owner, source, dependency, maturity and acceptance gate.
2. Do not create a second portfolio roadmap, master backlog or cross-repository list. Project-specific specs may remain but must link back to this source.
3. Machine-readable projections must be generated/validated from the same IDs and dependency rules; never change one projection silently.
4. When source documentation changes, update this master’s source register and record whether the detail is adopted, historical, rejected or pending reconciliation.
5. Change of owner/architecture requires explicit reviewed decision and migration notes.
6. Maturity is per target and per contract; partial/contract-only/host-only/reference-only are not promoted to verified without proof.
7. Keep old source documents read-only as decision history; do not delete them merely to simulate consolidation.

**Canonical rule:** this file is the only combined project roadmap and priority register. Per-project specifications and machine-readable schemas provide detail and validation, not competing roadmap authority.


## 18. Per-repository canonical master roadmaps

Every repository now owns its substantive, role-specific docs/MASTER_ROADMAP_2027.md. The matching docs/PORTFOLIO_ROADMAP_2027.md is a compatibility index only. The central work order and machine-readable portfolio projection link to these masters.

| Repository | Canonical master | Project boundary |
|---|---|---|
| Reaper | [Reaper master](https://github.com/Ivan-VHS/Reaper/blob/feat/portfolio-roadmap-auto-realization-2027-01-01/docs/MASTER_ROADMAP_2027.md) | Language, compiler, portfolio policy and coordination |
| DAK | [DAK master](https://github.com/Ivan-VHS/DAK/blob/feat/portfolio-roadmap-auto-realization-2027-01-01/docs/MASTER_ROADMAP_2027.md) | Desktop OS and separate DAK Anthem mobile OS |
| Pytyliki | [Pytyliki master](https://github.com/Ivan-VHS/Pytyliki/blob/feat/portfolio-roadmap-auto-realization-2027-01-01/docs/MASTER_ROADMAP_2027.md) | Native C11 systems workbench and read-only hardware evidence |
| OPlague | [OPlague master](https://github.com/Ivan-VHS/OPlague/blob/feat/portfolio-roadmap-auto-realization-2027-01-01/docs/MASTER_ROADMAP_2027.md) | Read-only device and package evidence |
| VentuSample | [VentuSample master](https://github.com/Ivan-VHS/VentuSample/blob/feat/portfolio-roadmap-auto-realization-2027-01-01/docs/MASTER_ROADMAP_2027.md) | Exclusive audio/DSP/production owner |
| Kaskad | [Kaskad master](https://github.com/Ivan-VHS/Kaskad/blob/feat/portfolio-roadmap-auto-realization-2027-01-01/docs/MASTER_ROADMAP_2027.md) | Mathematical research, proofs and reproducible computation |
| SAM | [SAM master](https://github.com/Ivan-VHS/SAM/blob/feat/portfolio-roadmap-auto-realization-2027-01-01/docs/MASTER_ROADMAP_2027.md) | GitHub policy, queue and remote reconciliation |
| Kungen | [Kungen master](https://github.com/Ivan-VHS/Kungen/blob/feat/portfolio-roadmap-auto-realization-2027-01-01/docs/MASTER_ROADMAP_2027.md) | Karate curriculum, provenance and safeguarding |
| Potreby | [Potreby master](https://github.com/Ivan-VHS/Potreby/blob/feat/portfolio-roadmap-auto-realization-2027-01-01/docs/MASTER_ROADMAP_2027.md) | Independent fighting-game application |
| DIND | [DIND master](https://github.com/Ivan-VHS/DIND/blob/feat/portfolio-roadmap-auto-realization-2027-01-01/docs/MASTER_ROADMAP_2027.md) | Video/animation production and render-job planning |
| Noi | [Noi master](https://github.com/Ivan-VHS/Noi/blob/feat/portfolio-roadmap-auto-realization-2027-01-01/docs/MASTER_ROADMAP_2027.md) | Offline playback and visual review |
| Builder-UPT | [Builder-UPT master](https://github.com/Ivan-VHS/Builder-UPT/blob/feat/portfolio-roadmap-auto-realization-2027-01-01/docs/MASTER_ROADMAP_2027.md) | Bounded local build/test/package execution |
| HopeYouRise | [HopeYouRise master](https://github.com/Ivan-VHS/HopeYouRise/blob/feat/portfolio-roadmap-auto-realization-2027-01-01/docs/MASTER_ROADMAP_2027.md) | Reusable game-agnostic C17 engine |

The master in each repository is the local authority for its own implementation priorities and acceptance gates. Reaper's master coordinates cross-project dependencies but does not absorb peer implementation ownership. A source document remains subordinate when the master indexes and reconciles it; it is not deleted and does not become evidence of implementation by reference.


## 19. Complete legacy planning-source inventory

The following source paths were present in the Reaper repository tree when this master was rebuilt. Their requirements, architecture decisions, task lists, acceptance constraints and historical context are integrated in the master sections above. Files remain as subordinate technical specifications, executable contracts or decision history; their original status words are not implementation evidence. When a source changes, reconcile its master requirement and this inventory.

- docs/APPROVAL_BUDGET_LANGUAGE_POLICY_V1.md
- docs/ARCHITECTURE.md
- docs/ARCHITECTURE_66.md
- docs/AUTOFORGE_ECOSYSTEM_STATUS_V1.md
- docs/AUTOMATION_ROADMAP.md
- docs/AUTONOMOUS_REPOSITORY_TO_RELEASE_ADOPTION.md
- docs/BAV_POLICY_RUNTIME_CONTRACT.md
- docs/BIOMIMETIC_POLYGLOT_FABRIC_V1.md
- docs/BOOTSTRAP_RECOVERY_STATUS.md
- docs/BUA_UNIFIED_ARCHITECTURE_V1.md
- docs/CODE_HELPER_HOST_CONTRACT_V1.md
- docs/COGNITIVE_COMPUTE_FABRIC_V1.md
- docs/CONCATENATION_ARCHITECTURE.md
- docs/CREATIVE_CAPABILITY_FEDERATION_V1.md
- docs/C_GITHUB_LANGUAGE_BRIDGE_V1.md
- docs/DAK_DESKTOP_BOOT_CONTRACTS_V1.md
- docs/DAK_HARDWARE_AUDIT.md
- docs/DAK_SYSTEM_LANGUAGE_PROFILE_V1.md
- docs/DAK_SYSTEM_SERVICE_CONTRACTS.md
- docs/DISCRETE_GIFT_PLANNER.md
- docs/DOM_FOUNDATION_IMPLEMENTATION.md
- docs/DUCK_LANGUAGE_PROFILE.md
- docs/EARLY_MATH_CONTRACTS.md
- docs/ECOSYSTEM_CONTRACT_MATRIX_V1.md
- docs/ECOSYSTEM_LANGUAGE_UNIFICATION_V1.md
- docs/ECOSYSTEM_RECONSTRUCTION_BACKLOG_V1.md
- docs/ENGINEERING_48_ROADMAP.md
- docs/ENGINEERING_GOVERNANCE_V1.md
- docs/EVOLUTION_ATLAS_2026-12-13.md
- docs/EXPERIMENTAL_LANGUAGE_WORKBENCH.md
- docs/FORMAT_FABRIC_V1.md
- docs/FRAMEWORKS_66X5_ROADMAP.md
- docs/FREE_TOOLCHAIN_AND_PRODUCT_QUALITY_2027.md
- docs/FUNCTION_ARCHITECTURE_CATEGORIES.md
- docs/GAME_LAUNCH_TASK_CONTRACT.md
- docs/GAMING_TASK_PLAN.md
- docs/GODRA_CONTRACT_V1.json
- docs/GODRA_LANGUAGE_SPEC.md
- docs/GOVERNANCE_FRAMEWORKS_V1.md
- docs/GRAPHIC_RUNTIME_GAP_IMPLEMENTATION.md
- docs/HARDWARE_EVOLUTION_ENGINE.md
- docs/HARDWARE_LANGUAGE.md
- docs/HARDWARE_WORKSPACE_V1.md
- docs/HOPE_YOU_RISE_ARCHITECTURE_STANDARD_V1.md
- docs/HOPE_YOU_RISE_TECHNOLOGY_ROADMAP_V1.md
- docs/HUMAN_FIRST_GOVERNANCE.md
- docs/HYR_EDITOR_REAPER_COMMAND_CONTRACT_V1.md
- docs/HYR_PORTFOLIO_ARCHIVE_CONTRACT_V1.md
- docs/IMAGEFORGE_VISUAL_LANGUAGE_V1.md
- docs/IMPLEMENTATION_ROADMAP.md
- docs/IMPLEMENTATION_UPDATE_2026-11-20.md
- docs/INFERNAL_OS_DOMAIN_ARCHITECTURE_V1.md
- docs/INFORMATION_ARCHITECTURE.md
- docs/INTERNAL_LANGUAGE_MIGRATION_V1.md
- docs/IVAN_VHS_ECOSYSTEM_ARCHITECTURE_V1.md
- docs/IVAN_VHS_SYSTEM_ARCHITECTURE_V1.md
- docs/IVHS_RELEASE_CONTRACT_V1.md
- docs/JAVA_CAPABILITY_ADOPTION.md
- docs/LANGUAGE_CANON.md
- docs/LANGUAGE_FABRIC_V1.md
- docs/LANGUAGE_FEDERATION_4X_V1.md
- docs/LANGUAGE_FUNCTIONS_AND_DISTINCTIONS_V1.md
- docs/LANGUAGE_MAPS.md
- docs/LANGUAGE_QUALITY.md
- docs/LANGUAGE_REFERENCE_0.2.md
- docs/LANGUAGE_ROADMAP_0.3_PLUS.md
- docs/LANGUAGE_SURFACE_300_V1.md
- docs/LANGUAGE_WORK_ROUTER_V1.md
- docs/LINUX_UIO_HARDWARE_BACKEND.md
- docs/LOW_LEVEL_LANGUAGES.ru.md
- docs/LOW_LEVEL_LANGUAGE_SYSTEMS_ATLAS.md
- docs/MATHEMATICAL_FORMALIZATION_ATLAS.md
- docs/MATHEMATICAL_RESEARCH_CONTRACTS_V1.md
- docs/MICROBUDGET_PLANNER.md
- docs/MORA_ARCHIVE_CONTRACTS.md
- docs/MORA_PRODUCT_ARCHITECTURE_2026.md
- docs/MOST_FUNCTION_ATLAS_STAGE_0_2.md
- docs/MOST_FUNCTION_CONTRACT_REGISTRY.md
- docs/MOST_IMPLEMENTATION_PLANNER.md
- docs/MOST_IMPLEMENTATION_STATUS.md
- docs/MOST_LANGUAGE_SPEC.md
- docs/MOST_SYSTEMS_ARCHITECTURE.md
- docs/MUSIC_GENRE_LANGUAGE_V1.md
- docs/NATIVE_CAPABILITY_SUITE.md
- docs/NATIVE_LANGUAGE_SUPPORT_V1.md
- docs/NEURAL_CONTRACT_SYSTEM.md
- docs/NEURAL_SYSTEMS_CONTRACT_V1.md
- docs/NEURAL_SYSTEM_CONTRACT.md
- docs/NEURO_HARDWARE_FUNCTIONS_V1.md
- docs/OFFLINE_COMPUTE_FABRIC_V1.md
- docs/OMNICORE_LANGUAGE_EVOLUTION.md
- docs/OPENAI_PLUGIN_CAPABILITY_FABRIC_V1.md
- docs/PLAN_IR_V1_QUICKSTART.md
- docs/PLATFORM_ARCHITECTURE.md
- docs/PLATFORM_EVIDENCE_CONTRACT.md
- docs/POLYGLOT_CAPABILITY_LAYER.md
- docs/POLYGLOT_FABRIC.md
- docs/POLYGLOT_FABRIC_V1.md
- docs/POLYSYNTAX_ARCHITECTURE_66.md
- docs/POST_APPLICATION_ARCHITECTURE_V1.md
- docs/PRIVACY_GUARD_CONTRACT_V1.md
- docs/PROCESSOR_CONTROL_PLANE.md
- docs/PROCESSOR_FABRIC_TYPED_IR.md
- docs/PRODUCT_RELEASE_TARGET.md
- docs/PROJECT_FEDERATION_MATRIX.md
- docs/PROJECT_HIERARCHY_AND_REFERENCE_MODEL.md
- docs/PROJECT_LADDER.md
- docs/PROJECT_QUALITY_V1.md
- docs/PROJECT_STEWARDSHIP_STANDARD.md
- docs/PYTYLIKI_HARDWARE_IR_V1.md
- docs/PYTYLIKI_PROCESSOR_FABRIC_BRIDGE.md
- docs/PYTYRE_UNIFIED_ARCHITECTURE.md
- docs/QI_MASTERY_TECHNICAL_ATLAS_V1.md
- docs/QUALITY_AND_CLARITY_ASSURANCE.md
- docs/QUALITY_COMMERCIAL_STANDARD.md
- docs/QUALITY_REMEDIATION_STANDARD.md
- docs/QUALITY_REPEATABILITY_NATIVE.md
- docs/REAPERS_ARCHITECTURE.md
- docs/REAPER_2027_LANGUAGE_STANDARD.md
- docs/REAPER_2027_LANGUAGE_STANDARD.ru.md
- docs/REAPER_456_NEUROFABRIC_V1.md
- docs/REAPER_ARCHITECTURE_FOUNDATION_66.md
- docs/REAPER_ARCHITECTURE_PROFILE_V1.md
- docs/REAPER_BACKEND_66_IMPLEMENTATION.md
- docs/REAPER_CAPABILITY_FEDERATION_V1.md
- docs/REAPER_COMPILER_CONTRACTS_V2_RU.md
- docs/REAPER_COMPILER_RELEASE_CANDIDATE_V1.md
- docs/REAPER_COMPUTE_FABRIC_V1.md
- docs/REAPER_EFFECT_CONTRACTS_V1.md
- docs/REAPER_FEATURE_PROPOSAL_ATLAS_STAGE_0_2.md
- docs/REAPER_FIRST_ARCHITECTURE_V1.md
- docs/REAPER_FIVE_LANGUAGE_CONVERGENCE_V1_RU.md
- docs/REAPER_FIXED_INTEGER_CONTRACT_V1.md
- docs/REAPER_GAME_ENGINE_ROADMAP_100_V1.md
- docs/REAPER_GPU_PROGRAM_AND_TALENT_CONTRACT_V1.md
- docs/REAPER_LANGUAGE_COMPLETE_SPEC_V1_RU.md
- docs/REAPER_LANGUAGE_EVOLUTION_CONTRACTS_V1_RU.md
- docs/REAPER_LANGUAGE_EXCELLENCE_CHARTER_V1.md
- docs/REAPER_LANGUAGE_EXPERIENCE_PROFILE_V1_RU.md
- docs/REAPER_LANGUAGE_FOUNDATIONS_V1.md
- docs/REAPER_LANGUAGE_GRAMMAR_V1.md
- docs/REAPER_LANGUAGE_MIGRATION_V1.md
- docs/REAPER_LANGUAGE_PLATFORM_V2.md
- docs/REAPER_LANGUAGE_STUDIO_PRODUCTIZATION_V1_RU.md
- docs/REAPER_LOOM_WORKSPACE_FABRIC_V1.md
- docs/REAPER_MULTILANGUAGE_NATIVE_EXPANSION_V1_RU.md
- docs/REAPER_NEXTGEN_SEMANTIC_FABRIC_V1.md
- docs/REAPER_NEXUS_PROJECT_ATLAS_V1.md
- docs/REAPER_PROJECT_ATLAS_V1.md
- docs/REAPER_PROJECT_CHECK_V1.md
- docs/REAPER_PROJECT_HUB_V1.md
- docs/REAPER_PROJECT_LOOM_V1.md
- docs/REAPER_REPOSITORY_FABRIC_V1.md
- docs/REAPER_SEMANTIC_CORE_MIGRATION_ROADMAP.md
- docs/REAPER_STUDIO_IMPLEMENTATION_PROFILE.md
- docs/REAPER_STUDIO_WHITE_CONCEPT_IMPLEMENTATION_V1.md
- docs/REAPER_STUDIO_WHITE_CONCEPT_IMPLEMENTATION_V2.md
- docs/REAPER_UNIFIED_ARCHITECTURE.md
- docs/REAPER_UNIVERSAL_LANGUAGE_EXPANSION_V1_RU.md
- docs/REAPER_WORKSPACE_ATLAS_V1.md
- docs/RECIPROCAL_REPOSITORY_LANGUAGE_EVOLUTION_V1.md
- docs/RELEASE_READINESS_CONTRACT_V1.md
- docs/RELEASE_ROADMAP_AI.md
- docs/RELEASE_TRUST.md
- docs/REORG_PLAN.md
- docs/REPOSITORY_LANGUAGE_SYMBIOSIS_V1.md
- docs/REPOSITORY_REORGANIZATION_PLAN.md
- docs/REPOSITORY_TREE_IMPLEMENTATION_GUIDE_RU.md
- docs/REPO_LANGUAGE_SYMBIOSIS_V1.md
- docs/RFS_01_BLOCKPULSE_ARCHITECTURE.md
- docs/RIPER_CATALYTIC_LANGUAGE_PACK.md
- docs/RUSSIAN_LANGUAGE_PROFILE.md
- docs/SEAM_ARCHITECTURE_V1.md
- docs/SNAPSHOT_INTEGRITY_CAPABILITY.md
- docs/STRICT_TYPE_CONTRACTS_V1_RU.md
- docs/STRUCTURAL_CONTRACTS.md
- docs/STUDIO_QT_BRIDGE_CONTRACT_V1.md
- docs/SYSTEM_CAPABILITY_PROFILE.md
- docs/UI_UX_ATLAS_2026.md
- docs/UNIFIED_PROJECT_CONTRACT.md
- docs/UNIVERSAL_LANGUAGE_V1_MIGRATION.md
- docs/VENTUSAMPLE_GENERATION_AND_QUALITY_ASSISTANT_V1.md
- docs/VENTUSAMPLE_GENERATION_QUALITY_ADVISOR_V1.md
- docs/VENTU_AUDIO_QUALITY_GOVERNOR_V1.md
- docs/VHS_AGENT_GITHUB_FABRIC_V1.md
- docs/VHS_FOUNDRY_IMPLEMENTATION_STATUS_V1.md
- docs/VHS_LANGUAGE_SOCIETY_V1.md
- docs/WIN32_FABRIC_V1.md
- docs/XENOLITH_FLOW_CONTRACT_V1.md
- docs/architecture/CORE_FUNCTION_ARCHITECTURE.md
- docs/clusters/architecture-systems.md
- docs/clusters/language-toolchain.md
- docs/clusters/planning-governance.md
- docs/clusters/quality-evidence.md
- docs/engineering/CHANGE_PLAN_IMPLEMENTATION_V1.md
- docs/engineering/SOURCE_COORDINATE_CONTRACT_V1.md
- docs/engineering/native-quality-standard.md
- docs/engineering/next10/assembly-fabric-v1.md
- docs/engineering/next10/language-gate-polyglot-coverage-2026-12-09.md
- docs/engineering/next10/native-format-fabric-v1.md
- docs/engineering/next10/native-language-support-v1.md
- docs/engineering/next10/partition-plan-integrity.md
- docs/engineering/next10/reaper-language-foundations-v1.md
- docs/engineering/next10/reaper-poly-style-fabric-v1.md
- docs/engineering/next10/rvoid-learning-governance-v1.md
- docs/engineering/next10/vhs-language-society-task-loop-v1.md
- docs/engineering/next10/vhs-language-stack-v1.md
- docs/handbook/ARCHITECTURE_MAP.md
- docs/handbook/QUALITY_AND_COMPLETION.md
- docs/integrations/CODE_HELPER_HOST_CONTRACT.md
- docs/markdown-implementation-index-2026-12-30.json
- docs/superpowers/plans/2026-11-26-reaper-325-frameworks.md
- docs/superpowers/plans/2026-11-26-reaper-domain-frameworks.md
- docs/superpowers/plans/2026-11-26-reaper-skeleton-frameworks.md
- docs/superpowers/plans/2026-11-27-robotics-core.md
- docs/superpowers/plans/2026-11-29-godra-language.md
- docs/superpowers/plans/2026-12-02-axiom-computational-reasoning.md
- docs/superpowers/plans/2026-12-02-mobile-first-source-syntax.md
- docs/superpowers/plans/2026-12-02-reaper-typed-backend-integrity.md
- docs/superpowers/plans/2026-12-10-gpu-render-compute.md
- docs/superpowers/plans/2026-12-13-adaptive-distillation-boundaries.md
- docs/superpowers/plans/2026-12-13-infernal-foundations.md
- docs/superpowers/plans/2026-12-13-reaper-ecosystem-application-adoption.md
- docs/superpowers/plans/2026-12-13-repo-language-symbiosis.md
- docs/superpowers/plans/2026-12-16-hope-you-rise-sprite-presentation.md
- docs/superpowers/plans/2026-12-22-reaper-portfolio-10-repositories.md
- docs/superpowers/plans/2026-12-23-ivhs-experience-system.md
- docs/superpowers/plans/2026-12-23-portfolio-ui-modernization.md
- docs/superpowers/plans/2026-12-23-unified-visual-system.md
- docs/superpowers/plans/2026-12-30-portfolio-go-to-market.md
- docs/visual-atlas/IDENTITY.md
