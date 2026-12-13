# Практический профиль принципов для Reaper v1

**Назначение:** перевести идеи из KNGN-LANG / Kungen в реальные инженерные решения Reaper, не создавая параллельный язык и не выдавая спецификацию за реализацию.

**Статус документа:** интеграционная карта и последовательность работ. Наличие этого документа само по себе не меняет статус функций в Feature Matrix.

## 1. Главный принцип переноса

Reaper остаётся Reaper: существующая грамматика .rpr, Semantic Core, AST, IR, reference runtime, VM, LSP и C17 compiler track сохраняют свои роли. Переносится не боевая терминология и не отдельная онтология, а набор инженерных принципов:

- форма → точная грамматика и единые семантические правила;
- стойка → проверяемое состояние значения и его допустимые операции;
- ресурсная дисциплина → явное владение, границы и освобождение;
- качественный срез → локальный контракт с проверяемыми предусловиями и постусловиями;
- ритм → фиксированный порядок вычислений и явные эффекты;
- исправление формы → стабильная диагностика с координатами и рекомендацией;
- практика → conformance, differential, boundary и regression tests;
- устранение лишнего движения → только доказуемо сохраняющие поведение оптимизации.

Это не повод добавлять ключевые слова stance, linear, refinement, effect, kata, bunkai, macro или proof в грамматику. Новая конструкция допустима только после обновления grammar, Semantic Core, AST/IR, verifier, runtime/backend и conformance corpus.

## 2. Карта переноса в существующие части Reaper

| Идея исходного KNGN-LANG | Практическая часть Reaper | Фактическая граница |
|---|---|---|
| Типы как стойки | Semantic Core, typecheck, Typed AST, фиксированные целочисленные типы | Статический анализ частичный. Он проверяет поддерживаемые типы и операции; полного state/dependent type system нет. |
| Линейные типы и контроль ресурсов | reference runtime: file_open/read/write/close, with_file, region_begin/end, heap/open-handle quotas; ресурсные ABI/IR-контракты | Ресурсные функции reference runtime работают в своей области. C17 handle registry и source-level move/borrow enforcement нельзя считать готовыми только по заголовкам и спецификации. |
| Refinement types | существующие проверки диапазонов fixed-width integers, индексов, размеров и явные assert/Result-проверки на границах | Это не dependent types. Не вводить типы с произвольными compile-time предикатами, пока нет типового представления, доказуемого checker и runtime parity. |
| Effect system | Effect vocabulary в Native IR, RuntimeCall contracts, capability-gated host APIs, Semantic Core | В Native IR уже различаются pure, allocate, mutate и io. Полного source-level вывода эффектов по функциям и импортам пока нет. Объявленный effect не является разрешением на операцию. |
| Синтаксис как ката | существующая грамматика .rpr: craft, make, vary, change, yield, emit, when/otherwise, each, loop while, import/export и оператор :: | Никаких параллельных ключевых слов. :: остаётся каноническим pipeline-оператором и передаёт левый аргумент первым аргументом вызова. |
| Модуль как единица знания | существующие import/export, module resolver, dependency graph и module contracts | Это не package manager. В компиляторном вертикальном срезе import/export и вызовы функций ещё не следует объявлять поддержанными, даже если их принимает общий parser/reference runtime. |
| Макрос как bunkai | обычные craft-функции, библиотечные helper-функции и отдельные AST/IR transformation passes | Макросистема не является текущей функцией языка. Текстовая подстановка запрещена как обход resolver/typechecker. Будущее AST-метапрограммирование требует hygiene, origin spans и повторной полной верификации результата. |
| Диагностика как коррекция | diagnostic_catalog, diagnostics, language_service, CLI и LSP | Стабильные RPR-коды и actionable help уже существуют. Автоматический quick-fix не следует обещать без отдельного проверенного code-action пути. |
| Доказательства инвариантов | Typed AST validator, reaper.ir.v1 verifier, native IR verifier, pass pre/postconditions, conformance fixtures | Это инженерная проверка структуры, типов и переходов на ограниченном наборе операций, а не theorem prover и не доказательство произвольных программ. |
| Устранение muda | constant folding и conservative DCE в selfhost compiler pipeline; отдельные проверенные оптимизаторы | Оптимизировать только покрытую область. Multi-block CFG не получает branch-sensitive DCE/folding без dominance/dataflow evidence. Не добавлять aggressive inlining или PGO декларативно. |
| Runtime как додзё | Python reference runtime, bytecode VM, execution budgets, quotas и native runtime-call boundary | Это несколько реализаций с разной зрелостью, а не единый завершённый native runtime. Поддержка одной цели не доказывает parity остальных. |
| Zanshin / наблюдаемость | структурированные diagnostics, source spans и Execution Trace v1 native event ledger | Native ledger API существует, но compiler/frontend/VM/backend hooks отмечены как незавершённые. Нельзя называть весь runtime полностью трассируемым. |
| Randori / практика | conformance, golden, differential, negative, boundary, fuzz/property и regression tests | Тесты нужно расширять по семантическим разделам. Размер набора тестов не равен проценту покрытия языка. |
| Школа / package ecosystem | существующие module contracts и локальный dependency graph | Полноценные manifest, lockfile, offline resolver, package cache и registry остаются отдельной работой. |
| Устная традиция / документация | нормативные спецификации, machine-readable schemas, examples и executable fixtures | Генерация всей документации из кода пока не является завершённой возможностью. |
| Self-hosting dojo | Reaper-authored selfhost frontend/compiler modules and pipeline fixture | Self-hosted вертикальный срез экспериментальный и ограниченный; это ещё не независимая двухстадийная bootstrap-цепочка для всего языка. |

## 3. Что уже можно использовать как рабочую основу

### 3.1. Семантика и синтаксис

Основная точка правды — Reaper Semantic Core v1 и реализованный grammar profile. Семантика должна быть общей для reference tree-walk, VM и native paths. Нельзя менять поведение языка только потому, что конкретный backend устроен иначе.

Уже имеющаяся форма исходного кода достаточна для практического выражения контрактов:

- craft — именованная функция;
- make — неизменяемая привязка;
- vary/change — изменяемое состояние;
- when/otherwise и loop while — ветвление и цикл;
- assert — исполняемая проверка условия;
- yield — результат функции;
- :: — передача значения первым аргументом следующего вызова.

Новые синтаксические формы не нужны для первого этапа. Сначала расширяется корректность существующего подмножества.

### 3.2. Компиляторный pipeline

Текущий экспериментальный Reaper-authored pipeline уже связывает lexer, parser, анализ имён и типов, Typed AST v1, HIR, reaper.ir.v1, verifier, constant folding, conservative DCE, CFG projection и opt-in C17 source emission.

Его подтверждаемая рабочая область ограничена. В текущем compiler slice описаны bindings, reassignment, emit, i64-арифметика и сравнения, when/otherwise и loop while. Контрольный fixture также содержит положительные и отрицательные случаи для scope, immutable reassignment, type mismatch, integer bounds, malformed source и fail-closed native text emission.

Важная граница: parser может понимать больше синтаксиса, чем текущий self-hosted lowering/backend. Наличие parse node, токена, alias или записи в каталоге не означает, что конструкцию можно скомпилировать или выполнить на всех backend.

### 3.3. Semantic IR и несколько IR-форматов

Не смешивать три существующие линии:

1. SemanticIR — выраженческий граф для анализа, типизации, контрактов и provenance.
2. Canonical stack IR — существующий формат инструкций bytecode VM.
3. Reaper basic-block IR / native HIR-MIR-LIR — отдельные версии и backend-представления.

Цель — не переименовать их в одну систему, а постепенно сделать проверяемые адаптеры между ними. Ни один backend не должен заново придумывать правила evaluation order, типов, ошибок или эффектов.

### 3.4. Ресурсы и эффекты

Практическая последовательность:

1. Сохранить существующие reference-runtime resource APIs и quotas.
2. Для каждой операции определить входной тип, результат, ошибку, эффект, требуемую capability и поведение при отмене/ошибке.
3. Сначала покрыть эти контракты положительными и отрицательными tests в reference runtime.
4. Затем передать те же контракты в Typed AST / resource-aware IR и verifier.
5. Только после этого добавлять native lowering, runtime registry и POSIX/Win32 adapters.

Нельзя считать линейное владение статически обеспеченным, если проверка выполняется только во время исполнения. Нельзя считать C ABI реализованным, если существуют лишь struct layout и объявления функций.

## 4. Конкретные рабочие направления

### P0 — закрыть разрывы в уже существующем пути

- Свести статусы compiler pipeline, Semantic Core migration roadmap и Feature Matrix к одному фактическому состоянию.
- Устранить противоречия в описании CFG: selfhost compiler fixture проверяет multi-block ветвления/цикл, тогда как часть roadmap всё ещё описывает one-block-only участок.
- Зафиксировать точный backend matrix: какие конструкции проходят parse, semantic analysis, IR verification, reference execution, VM execution и C17 emission.
- Довести source identity и spans до единого контракта: canonical UTF-8 byte offsets внутри compiler, UTF-16 только на LSP-границе. Не преобразовывать code-point offsets в byte offsets догадкой.
- Проверить, что новые compiler codes RPR-E31xx/RPR-E41xx/RPR-E42xx/RPR-E43xx классифицируются и объясняются тем же diagnostic contract, что и CLI/LSP registry.

**Критерий P0:** для каждой конструкции есть точный статус по этапам и воспроизводимый положительный/отрицательный fixture; CLI, selfhost pipeline и редактор не дают противоречивые сообщения.

### P1 — сделать контракты сквозными

- Расширить Typed AST producer на функции, параметры, вызовы и лексические области, сохраняя binding IDs и source provenance.
- Расширять SemanticIR только на реально существующие AST-конструкции; не моделировать field access, lambdas или record literals, пока grammar/runtime их не поддерживают.
- Добавить source-level effect propagation для зарегистрированных функций и импортов. Неизвестные host functions должны оставаться неизвестными, а privileged boundaries — закрытыми по умолчанию.
- Свести resource lifetime contracts и resource-aware IR в один проверяемый путь; отдельно покрыть double close, use-after-close, stale handle, borrow/cleanup on return/error и quota exhaustion.
- Каждое преобразование IR оформить как pass с версией, предусловиями, постусловиями, verifier и semantic-preservation fixtures.

**Критерий P1:** одинаковые входные программы дают одинаковые результаты, ошибки, порядок наблюдаемых действий и resource accounting на каждом backend, который заявляет поддержку.

### P2 — расширять исполнение, а не словарь обещаний

- Сделать VM и native backend потребителями одного verified target-independent IR.
- Расширять C17 subset по одному семейству операций: строки, массивы, map, вызовы, функции, затем полноценные ресурсы и cleanup.
- Для каждого семейства отдельно проверять ABI, ownership, error path, quotas, source map и differential parity.
- Дорабатывать trace hooks только там, где они реально подключены к frontend, VM и backend.

**Критерий P2:** native backend принимает только verified operations, для которых есть runtime implementation и conformance evidence; всё остальное завершается стабильной диагностикой.

### P3 — отложенные возможности

- package manager и lockfile;
- hygienic AST macros;
- более широкая система generic/refinement/effect types;
- PGO и агрессивные межпроцедурные оптимизации;
- автоматически генерируемая документация и package registry.

Эти пункты не являются обязательными предпосылками для улучшения уже работающих lexer/parser/typecheck/IR/VM/LSP. Их нельзя вводить раньше, чем стабилизированы идентичность исходника, типизированное представление, verifier и тестовый корпус.

## 5. Набор обязательных инвариантов Reaper

Каждая новая или изменённая часть должна отвечать на следующие вопросы:

1. **Grammar:** конструкция действительно входит в реализованную грамматику, или пока только зарезервирована?
2. **Semantics:** определены ли evaluation order, типы, ошибки, scope и mutability?
3. **Provenance:** сохраняются ли source identity и точные spans на каждом переходе?
4. **Effects:** перечислены ли наблюдаемые эффекты и capability requirements?
5. **Resources:** определены ли owner, borrow, release, error cleanup и quotas?
6. **Verifier:** проверяет ли независимый verifier предусловия и постусловия?
7. **Backend:** существует ли реализация операции, а не только схема или каталог?
8. **Parity:** есть ли положительные, отрицательные, граничные и differential fixtures?
9. **Diagnostics:** получает ли пользователь стабильный code, span, объяснение и безопасный способ исправления?
10. **Status:** подтверждена ли зрелость чистым запуском тестов на конкретном commit и target?

Если ответ отрицательный, функция получает статус specified/partial/experimental, а не implemented.

## 6. Связанные существующие источники

- Reaper Semantic Core v1 — нормативная семантика и границы текущего языка.
- Reaper .rpr Grammar v1 — фактически реализованный профиль грамматики.
- Compiler Pipeline v1 — текущий экспериментальный selfhost вертикальный срез и его ограничения.
- Semantic IR — expression graph, provenance и ограничения поддерживаемых узлов.
- Reaper IR v1 — базовый block IR и structural/CFG verifier.
- Resource Handles / File I/O / SQLite IR Runtime v1 — ресурсный контракт и незавершённые implementation gates.
- Self-hosting Compiler and Backend v1 — архитектурная линия Reaper/Pytyliki и правила backend parity.
- Diagnostic registry — стабильные RPR-коды CLI/LSP.
- Feature Matrix — текущие maturity labels; именно она должна оставаться обзором фактической готовности.

## 7. Первый исполняемый increment: effect contracts

В этой ветке карта принципов дополнена реальной вертикальной реализацией:

- Существующий `reaper/effects.py` сохранён как runtime task-local effect context и расширен единым coarse effect vocabulary v1.
- Реестр builtin requirements соответствует словарю из `selfhost/type_system.rpr`; объявленный effect является требованием, а не capability grant.
- `TypeChecker` записывает прямые эффекты, ребра вызовов и известные callback-вызовы, затем вычисляет транзитивный набор на конечном call graph.
- Учитываются обычные вызовы, pipeline-вызовы через `::` и callbacks в `map`, `keep`, `filter`, `sort_by`, `fold` и `reduce`.
- JSON-результат typecheck содержит `function_effects` с объявленными и выведенными эффектами.
- `RPR-EFF0001`–`RPR-EFF0003` получили человекоориентированные объяснения EN/UK.
- LSP передаёт структурные данные диагностики и предлагает quick-fix для добавления недостающего или отсутствующего `effects(...)` к объявлению функции.
- Исправлены отсутствовавшие импорты `SourceSpan`/`span_for_node` и реестра эффектов в typechecker.

**Граница гарантии:** это статический анализ известного набора встроенных операций и пользовательских функций в текущей грамматике. Неизвестные динамические/host-вызовы не превращаются в доказанные pure-функции; source-level ownership/borrow, fine-grained subeffects и фактическая backend capability enforcement остаются отдельными gates.

## 8. Решение

Из KNGN-LANG в Reaper переносится не отдельная боевая языковая модель и не набор новых ключевых слов. Переносится строгая инженерная дисциплина: точная форма, ограниченное владение, явные эффекты, проверяемые IR-переходы, честные диагностики и тесты, которые подтверждают именно заявленную область поддержки.

**Reaper должен становиться надёжнее за счёт укрепления своих существующих рабочих частей, а не за счёт разрастания словаря ещё не реализованных возможностей.**
