# Reaper Language + Studio: продуктовая архитектура v1

**Статус:** целевая архитектура и план закрытия разрывов. Этот документ не повышает статус функций автоматически. Фактическая зрелость определяется исходным кодом, conformance fixtures и результатами CI.

## 1. Продуктовая граница

Reaper — самостоятельный системный язык с исходным форматом `.rpr`, собственным семантическим контрактом, frontend, промежуточными представлениями, VM, инструментами разработчика и IDE Clo Reaper Studio.

Цель — не присоединить к репозиторию набор независимых приложений, а обеспечить один сквозной контур:

```text
.rpr source
  → source manager / lexer / parser
  → canonical AST + source spans
  → name resolution + type/effect analysis
  → Typed AST
  → HIR → MIR / CFG
  → verified IR
  → optimization with invariant checks
  → Reaper VM or explicitly qualified native backend
  → diagnostics / debug events / source maps
  → Clo Reaper Studio
```

**Нормативное поведение** задают Semantic Core, профиль грамматики и versioned conformance corpus. Ни Python reference runtime, ни отдельный backend, ни редактор не являются источником семантики.

## 2. Десять правил для Reaper

### Правило 1. Один язык — одна семантическая власть

Канонический продуктовый язык — Reaper `.rpr`. Следующие артефакты образуют единый нормативный набор:

- `docs/REAPER_SEMANTIC_CORE_V1.md` и `language/semantic_core.v1.json` — значение конструкций и семантические ограничения;
- `docs/REAPER_LANGUAGE_GRAMMAR_V1.md` — точный профиль принимаемой грамматики;
- `conformance/` — версионируемые положительные и отрицательные свидетельства соответствия;
- versioned AST, Span, Typed AST, IR, bytecode, ABI и diagnostic envelopes — публичные машинные границы по мере их утверждения.

MOST-лексемы и русские spellings остаются точными aliases Reaper там, где они зарегистрированы. Они не создают второй parser, второй runtime или параллельную семантику. Зарезервированный токен не считается реализованной конструкцией.

### Правило 2. Единый frontend с восстановлением после ошибок

Frontend обязан сохранять исходник и продолжать анализ неполного документа. Целевая модель:

1. Source Manager хранит неизменённый UTF-8 source, source identity и line index.
2. Lexer производит стабильные token kinds, trivia/позиции и bounded lexical diagnostics.
3. Parser строит единое дерево и использует явные error/missing nodes для незавершённых выражений, блоков, аргументов и деклараций.
4. Resolver, type checker и effect checker пропускают ошибочные поддеревья контролируемо, не маскируя первичную ошибку каскадом фиктивных ошибок.
5. Formatter, LSP, CLI, Studio и компилятор используют эти же структуры.

Канонический Span должен иметь half-open UTF-8 byte offsets и стабильный source identity. Line/column и UTF-16 positions для LSP — проекции, а не конкурирующие системы координат. Сейчас часть parser/AST и bootstrap Span ещё не соответствует этому целевому контракту; переход требует versioned schema и golden tests.

Каждая диагностика должна содержать стабильный code, severity, message, primary span, связанные spans при необходимости, а также machine-readable fix-it, если исправление однозначно. Предложение исправления никогда не применяется автоматически без действия пользователя.

**Важно:** текущий tolerant-structure слой и parser diagnostics — существующая база, но это ещё не полный lossless/incremental frontend. Recovery считается реализованным только после golden-тестов для незакрытых скобок, строк, аргументов, блоков, неполного оператора и нескольких независимых ошибок в одном документе.

### Правило 3. Единый проверяемый compiler pipeline

Нормативная цепочка компиляции:

```text
Source → Tokens → AST → Resolved AST → Typed AST
       → HIR → MIR/CFG → IR Verify
       → Optimize → IR Verify → VM / backend
```

- Каждый pass имеет входной schema/version, preconditions, postconditions и diagnostics.
- Binding identity, type, effect, ownership/lifetime и source provenance сохраняются между уровнями.
- Verifier запускается до и после оптимизаций, перед VM и перед каждым backend.
- CFG, SSA use-def, dominance, terminators, phi joins и effect constraints проверяются явно.
- VM и native backend потребляют одно и то же verified IR; прямые независимые ветки AST → backend не становятся альтернативной семантикой.
- Неподдерживаемая возможность завершается точной диагностикой, а не молчаливым fallback.

Существующий Reaper-authored pipeline — реальный, но ограниченный вертикальный срез: top-level bindings, прямолинейный Typed AST/HIR, одноблочный IR/CFG и несколько оптимизаций. Функции, lexical scopes, control-flow joins, полноценные source maps и полноценный target backend ещё требуют отдельных acceptance gates.

C17-код остаётся временным native/differential слоем там, где это прямо обозначено текущими контрактами. Он не становится целевой production-реализацией языка только потому, что собирается. Целевой путь — Reaper-authored compiler/VM с нативными системными примитивами через явный Pytyliki/DABI64 контракт.

### Правило 4. Runtime и стандартная библиотека не получают скрытых полномочий

Reaper Runtime владеет исполнением, памятью, ошибками, ресурсными лимитами, детерминизмом и моделью effects/capabilities. Стандартная библиотека предоставляет языковые абстракции и стабильные typed APIs; она не обходит capability model.

Любая работа с файловой системой, сетью, процессами, временем, устройствами, MMIO, DMA или FFI требует явного эффекта/полномочия и отдельного host contract. Интерпретация, VM и нативная реализация обязаны одинаково отклонять запрещённые действия.

Package manager — самостоятельная часть языка/toolchain, но пока отсутствует как завершённый продукт. Его целевой контракт: versioned project manifest, deterministic lockfile, offline-first resolution, content-addressed cache, provenance, integrity/signature policy и воспроизводимая сборка. До появления этих интерфейсов не следует объявлять package workflow готовым.

### Правило 5. Репозиторий делится по ответственности, а не по модным именам папок

Не создавать второй `compiler/`, `parser/`, `runtime/` или `stdlib/`, если соответствующая реализация уже имеет владельца. Существующие поверхности и их границы:

| Поверхность | Владелец | Обязательная граница |
|---|---|---|
| `language/` | языковые контракты и registries | Только versioned данные и спецификации; не второй runtime |
| `selfhost/` | Reaper-authored frontend/compiler | Авторитетная реализация целевого bootstrap пути |
| `reaper/` | сохранённая Python reference/compatibility implementation и текущие editor services | Oracle и переходная реализация до доказанного замещения |
| `src/`, `include/` | существующие native C ABI/прототипы | Ограниченный native bridge; никаких самостоятельных языковых правил |
| `conformance/`, `tests/`, `examples/` | проверяемое поведение | Положительные/отрицательные fixtures, golden files, интеграционные сценарии |
| `editors/` и Studio | представление и протоколы | Не дублировать lexer/parser/type checker |
| `docs/` | спецификации, архитектура и maturity ledger | Заявления о возможностях строго соответствуют доказательствам |
| `.github/workflows/`, `scripts/`, `CMakeLists.txt`, `Makefile` | сборка и проверка | Один воспроизводимый entry point; отчёт и артефакты в `build/` |

Рефакторинг переносит ответственность постепенно, с адаптерами и проверкой совместимости. Переименование папок само по себе не считается архитектурным улучшением.

### Правило 6. LSP и DAP являются клиентами ядра, а не отдельными языками

**LSP** должен использовать canonical document model и предоставлять только доказанные обработчики: completion, hover, semantic diagnostics, definition/references, rename, symbols, formatting и code actions. Все offsets переводятся через один SourceMap. При неполном вводе сервер возвращает доступные данные и не падает.

**DAP** использует единый Runtime/VM debug interface: breakpoints, continue, stepping, stack frames, scopes, locals, exception stops и source mapping. Значения, оптимизированные компилятором и недоступные в точке останова, должны отображаться как unavailable/optimized-out, а не выдумываться.

Сегодня stdio LSP/DAP transport существует. Навигация и rename ограничены lexical/open-buffer моделью; полноценного cross-file semantic resolution, expression evaluation и полного debugger parity нет. Объявлять такие функции реализованными можно только вместе с handler tests и воспроизводимыми сценариями.

### Правило 7. Clo Reaper Studio — полноценная IDE, а не оболочка над CLI

Целевая Clo Reaper Studio состоит из согласованных рабочих областей:

- **Workspace:** проекты, модули, зависимости, targets и build profiles;
- **Editor:** multi-document tabs, split views, устойчивые diagnostics, syntax/semantic highlighting, completion и безопасные refactorings;
- **Structure:** outline, symbols, references, call graph и AST/IR inspection;
- **Build:** единый check/build/run/test, build graph, incremental results и артефакты;
- **Debug:** breakpoints, stack, locals, watches и VM/backend events;
- **Test:** обнаружение тестов, запуск по scope, результаты, coverage и conformance fixture explorer;
- **Target:** target triple, ABI, CPU features, memory map и ограничения среды;
- **Output:** diagnostics, build log, test results, runtime trace и provenance;
- **Settings:** темы, keymap, locale, accessibility и project toolchain.

Существующая Tkinter Studio — переходная desktop foundation. Целевой desktop должен быть native Windows Studio на Reaper/Pytyliki архитектуре: Reaper владеет IDE workflow и языковой семантикой; Pytyliki предоставляет ограниченные native OS/windowing/system primitives. UI не запускает программы и привилегированные hardware actions автоматически. Наличие панели без рабочего service contract и тестов не означает наличие функции.

Критерии зрелости: keyboard-first workflow, доступность, корректная навигация по Unicode source, отзывчивый UI при долгих задачах, отмена, детерминированные project sessions, безопасное открытие workspace и отсутствие блокировки UI-потока.

### Правило 8. Интеграции идут через versioned contracts

- **Pytyliki:** узкие native primitives и platform services через DABI64; явные версии, layout, ownership, errors и capability checks.
- **DAK:** потребляет версионируемые Reaper policy/configuration/telemetry contracts; Reaper не становится владельцем kernel logic DAK.
- **MOST:** локализованные aliases и совместимые source spellings там, где они явно включены в grammar profile; не отдельная реализация Reaper.
- Любой внешний adapter работает по typed request/response schema и conformance tests. Вызов внешней системы не переносит её полномочия в обычный runtime Reaper.

### Правило 9. Качество доказывается conformance, интеграционными и пользовательскими сценариями

Минимальная матрица проверки:

| Область | Положительные проверки | Отрицательные/граничные проверки |
|---|---|---|
| Lexer/parser | все productions профиля, aliases, precedence, spans | битый UTF-8, unknown token, незакрытая строка/скобка, EOF внутри конструкции |
| Semantics | binding, type/effect rules, evaluation order | duplicate/unknown name, invalid mutation, invalid effect |
| Typed AST/IR | schema, identity, types, effects, source provenance | malformed operands, use-before-def, invalid CFG/phi/effect |
| Optimization | same observable result before/after | overflow/trap, side effects, unreachable code with observable effects |
| VM/backend | результат, errors, output, order, resource usage | unsupported target/feature, denied capability, quota exhaustion |
| LSP | incremental edits, diagnostics, completion, navigation | stale version, invalid UTF-16 position, incomplete buffer, cancellation |
| DAP | breakpoints, stepping, stack and locals | invalid source, missing location, termination, optimized-out values |
| Studio | open/save, project load, check/run/test/debug | corrupted project, cancel, failed build, inaccessible path |
| Packaging | locked offline install, repeatable build | modified lockfile, missing artifact, incompatible ABI |
| Documentation | examples execute and match expected output | broken links, stale commands, unsupported feature claims |

Дифференциальные тесты сравнивают не только stdout: они сверяют value/result, structured diagnostics, source ranges, deterministic event order, resource outcomes и разрешённые side effects. Fixture declares backend support explicitly. Seed fixture count не является процентом полноты языка.

### Правило 10. Один последовательный verify/build цикл — официальный локальный вход

Единая команда:

```sh
bash scripts/verify-all.sh
# или
make verify-all
```

Она выполняет этапы в детерминированном порядке: toolchain preflight → repository structure → docs/contracts → Reaper conformance → IDE protocols → native CMake build/CTest → полного reference unit suite → executable examples → package build → итоговый report.

Артефакты складываются в `build/verify-all/`: отчёт, логи этапов, native build и собранный wheel. Ошибка этапа фиксируется отдельно; независимые следующие этапы продолжают работу, а итоговый код завершения становится ненулевым. Зависимые native build/test этапы пропускаются, если не прошёл configure/build. Временные результаты не размещаются в корне репозитория.

**Миграционное ограничение:** текущая проверка использует Python/Node как compatibility/test tooling, потому что эти зависимости ещё присутствуют в repository contract и CI. Это не утверждение, что Python является целевым runtime. По мере Reaper/Pytyliki parity соответствующие этапы должны быть заменены Reaper-authored runners; удалять старые проверки разрешено только после эквивалентного доказательства. CMake/native CTest остаётся отдельным проверяемым слоем, не подменяющим семантику языка.

## 3. План закрытия разрывов

| Приоритет | Результат | Критерий приёмки |
|---|---|---|
| P0 — source contract | Единая versioned source identity, UTF-8 byte Span и UTF-16 projection | Golden vectors для ASCII, кириллицы, supplementary Unicode, CRLF и EOF |
| P0 — tolerant frontend | Error/missing AST nodes и bounded recovery | Многоошибочные незавершённые документы обрабатываются без падения; LSP стабильно публикует diagnostics |
| P1 — semantic frontend | Resolver/type/effect checker охватывают объявленную грамматику | Positive/negative conformance для scopes, functions, calls, modules и effects |
| P1 — verified IR | Multi-block CFG, SSA, dominance, phi и verifier до/после pass | Malformed IR всегда отклоняется с устойчивой диагностикой |
| P1 — VM contract | VM исполняет verified IR без зависимости от Python host | Одинаковое поведение fixtures, quota/error/source map и deterministic events |
| P2 — Studio language intelligence | LSP использует resolver и type/effect results | Cross-file references, safe rename, completion, hover и code actions тестируются на workspace fixtures |
| P2 — native Studio | Win32 workspace/editor/debug/test shell на Pytyliki primitives | Native build, UI smoke suite, keyboard/accessibility и cancellation checks |
| P2 — package workflow | Manifest, lockfile и offline resolver | Чистая offline установка из lockfile с проверкой provenance/integrity |
| P3 — bootstrap | Reaper 0 → Reaper 1 → Reaper 2 | Два последовательных чистых детерминированных rebuild и одинаковая conformance |
| P3 — release | Versioned distribution, compatibility policy и reproducible bundles | Build/test/docs/package gates на чистом runner и release evidence |

## 4. Текущие факты и запреты на завышение статуса

- Semantic Core v1, grammar profile, seed conformance corpus, bytecode VM, stdio LSP/DAP и Studio foundation уже существуют.
- Compiler pipeline в Reaper-authored source существует как ограниченный straight-line slice, а не как полный компилятор.
- Span migration, full typed CFG/SSA verification, native backend parity, complete cross-file semantics, complete debugger, package manager и self-hosting bootstrap остаются открытыми воротами.
- Python tree-walk runtime — сохранённый compatibility oracle. Он не является целевым владельцем семантики.
- Не добавлять новую IDE grammar, независимый type checker, альтернативный bytecode format или прямой AST-to-backend путь.
- Не запускать проектный код при открытии workspace. Не предоставлять физический доступ, FFI, shell/network/filesystem полномочия без явного contract.
- Любая функция получает статус только по коду + тесту + воспроизводимому результату.

## 5. Нормативные исходные документы

- [Semantic Core v1](REAPER_SEMANTIC_CORE_V1.md)
- [Implemented grammar v1](REAPER_LANGUAGE_GRAMMAR_V1.md)
- [Compiler pipeline v1](COMPILER_PIPELINE_V1.md)
- [IR v1](REAPER_IR_V1.md)
- [IDE protocol contract](REAPER_IDE.md)
- [Studio implementation profile](REAPER_STUDIO_IMPLEMENTATION_PROFILE.md)
- [Semantic Core migration roadmap](REAPER_SEMANTIC_CORE_MIGRATION_ROADMAP.md)
- [Reaper/Pytyliki migration](REAPER_PYTYLIKI_MIGRATION_2026-11.md)
- [Conformance corpus](../conformance/README.md)
