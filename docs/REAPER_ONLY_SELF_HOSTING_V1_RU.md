# Reaper-only Self-Hosting v1 — полный переход на Reaper

**Статус:** принятое архитектурное решение; миграция не завершена.  
**Дата:** 2026-12-02  
**Область:** язык Reaper, compiler, VM, стандартная библиотека, CLI, REPL, LSP/DAP, Reaper Studio, тестирование, сборка, документация и все исполняемые инструменты репозитория.  
**Нормативность:** этот документ и ADR-0004 supersede прежние формулировки, допускающие Python как runtime, compatibility oracle, IDE host, test runner или build dependency.

## 1. Решение

Reaper полностью отказывается от Python как реализации, среды исполнения и инженерной зависимости языка.

**Reaper переходит на Reaper.** Единственный допустимый язык реализации собственных языковых и продуктовых слоёв Reaper — Reaper (.rpr). Низкоуровневые механизмы, которые невозможно выразить в пользовательском языке, принадлежат Pytyliki и предоставляются через версионируемый DABI64-контракт.

Python не является целевым или временным runtime, reference implementation, differential oracle, compiler, lexer, parser, resolver, type checker, VM, CLI, REPL, formatter, linter, package manager, LSP, DAP, IDE host, test runner, conformance runner, build orchestrator или release packager.

Запрещено добавлять новые Python-файлы, развивать существующие Python-компоненты, вводить Python-зависимости или делать новые CI/build/test этапы зависимыми от Python.

Существующие Python-файлы не объявляются удалёнными этим решением. Они переводятся в **замороженный инвентарь удаления**: им нельзя назначать новые функции или считать их доказательством корректности Reaper-native реализации. Физическое удаление выполняется вместе с проверенной Reaper-native заменой соответствующей способности. Отсутствие замены означает BLOCKED, а не разрешение вернуть Python.

## 2. Владение архитектурой

| Слой | Единственный владелец | Граница |
|---|---|---|
| Source, grammar, lexer, parser, AST | Reaper | .rpr, единый frontend и canonical spans |
| Name/scope resolution | Reaper | Binding identity, lexical scopes, module graph |
| Types, effects, ownership, capabilities | Reaper | Нормативная семантика и диагностики |
| HIR/MIR/LIR, IR, verifier, optimizer | Reaper | Versioned typed IR и проверяемые границы |
| Bytecode, VM, execution semantics | Reaper | Reaper-authored реализация; детерминированное исполнение |
| Standard library, modules, package semantics | Reaper | Типизированные API, явные эффекты |
| CLI, REPL, formatter, linter, tests, conformance | Reaper | Исполняемые .rpr-источники и собственный runner |
| LSP, DAP, completion, construction engine | Reaper | Клиенты canonical frontend и semantic results |
| Reaper Studio | Reaper | Продуктовая логика, workspace, editor и workflows |
| OS, memory, threading, windowing, device/native mechanisms | Pytyliki | Явные platform primitives через DABI64 |
| Native ABI | DABI64 | Версия, layout, ownership, errors и target identity |

Pytyliki не определяет grammar, semantics, typing, control flow, source transformation или compiler pipeline. Он не становится вторым языком реализации Reaper.

C17/C23 могут использоваться внутри Pytyliki для нативных механизмов, где это предусмотрено его контрактом. Они не являются альтернативным языком реализации Reaper и не дают основания возвращать generated-C17 AOT как production-компилятор.

JavaScript/Node для отдельного продукта или изолированного адаптера не становится частью семантического ядра Reaper. Он не может реализовывать или подменять compiler, VM, LSP, DAP, test runner или Reaper Studio language services.

## 3. Самохостинг и цепочка bootstrap

Целевая цепочка:

    Signed Reaper Stage 0
            |
            | compiles
            v
    Reaper Stage 1 source tree
            |
            | rebuilds itself
            v
    Reaper Stage 2
            |
            | deterministic parity
            v
    Python-free Reaper toolchain

### Stage 0 — trusted bootstrap

Подписанный и версионируемый исполняемый артефакт Reaper compiler + VM. Он должен запускаться без Python, pip, Node-based implementation helpers или внешнего language runtime. Его provenance, digest, target triple, ABI и поддерживаемый subset фиксируются в release manifest.

### Stage 1 — Reaper builds Reaper

Stage 0 компилирует Reaper-authored:
- compiler frontend и semantic passes;
- canonical typed AST / HIR / MIR / LIR;
- IR verifier и optimizer;
- bytecode format и VM;
- standard library и module/package implementation;
- CLI, REPL, formatter, linter и conformance runner;
- LSP/DAP, completion engine и structural construction providers;
- Studio language/workspace services.

### Stage 2 — self-rebuild

Stage 1 собирает тот же исходный tree повторно. Сравниваются нормализованные compiler artifacts, bytecode, diagnostics, source maps, ABI manifests и результаты conformance. Два чистых rebuild должны давать одинаковые результаты.

Stage 0 можно заменить новым self-hosted артефактом только после успешного Stage 2, clean-checkout проверки и подписанного provenance. Неудачный rebuild блокирует выпуск; Python fallback запрещён.

## 4. Контракт языка и редактора

Автодостраивание и Contextual Construction Engine реализуются в Reaper Studio на Reaper.

Поток предложений:

    Document Snapshot
      -> Canonical Parser / AST
      -> Scope and Semantic Context
      -> Construction Providers
      -> Candidate AST / Edit
      -> Type + Effect + IR Validation
      -> Preview / Accept / Undo

Вставки не принимаются на основании одной лишь текстовой эвристики. Каждый кандидат обязан сохранять source map, binding identity, type/effect constraints и существующие диагностики. Большие структурные вставки показывают diff и применяются только по действию пользователя.

Подсказки строятся из подтверждённых грамматических форм. Неподдерживаемые визуальные символы остаются предложениями дизайна, а не исполняемым синтаксисом.

## 5. Доказательная точка отсчёта

Инвентаризация Git tree на commit 421e55351f316f3990dd7e1355798640cd34dc38 (2026-12-02):

| Показатель | Наблюдаемое значение |
|---|---:|
| Отслеживаемые файлы репозитория | 2 228 |
| Файлы с расширением .py | 413 |
| Python-файлы в reaper/ | 151 |
| Python-файлы в tests/ | 200 |
| Python-файлы в tools/ | 32 |
| Python-файлы в scripts/ | 13 |
| Остальные Python-файлы в продуктах, примерах и инфраструктуре | 17 |
| Reaper-native файлы в selfhost/ | 73 |
| Все файлы .rpr в репозитории | 700 |

Эти числа описывают только инвентарь указанного commit. Они не означают, что 73 selfhost-файла уже образуют полный компилятор или что 413 Python-файлов можно безопасно удалить одним коммитом.

Подтверждённая база: Reaper-authored lexer/parser, typed AST/IR, verifier, lowering и compiler-pipeline fixtures уже существуют. Ограничение: доступные текущие workflow запускают Reaper .rpr-источники через Python implementation; полноценный Python-free Stage 0/1 пока не подтверждён.

## 6. Порядок миграции

| Этап | Работа | Условие завершения |
|---|---|---|
| P0 — Freeze | Запретить новый Python-код, Python-зависимости и расширение старых компонентов | CI policy gate запрещает новые/изменённые Python-файлы и новые Python-команды в build-конфигурации |
| P1 — Bootstrap | Подготовить подписанный Reaper Stage 0 и native bootstrap manifest | Stage 0 работает на чистой машине без Python |
| P2 — Language core | Завершить Reaper lexer/parser, AST recovery, resolver, types/effects, verified IR и bytecode VM | Позитивные/негативные fixtures и детерминированное исполнение проходят в Reaper |
| P3 — Toolchain | Перенести CLI, REPL, formatter, linter, package manager, tests и conformance runner | Проверка source tree выполняется средствами Reaper |
| P4 — Developer experience | Перенести LSP, DAP, Studio, completion и structural construction engine | IDE работает без Python и использует общий semantic core |
| P5 — Repository migration | Заменить или вывести из эксплуатации все 413 Python-файлов, packaging metadata и Python-only workflows | Нулевой исполняемый Python-инвентарь; build/test/release не требуют Python |
| P6 — Self-host proof | Выполнить Stage 0 -> Stage 1 -> Stage 2 на clean checkout | Два воспроизводимых rebuild и полный conformance без Python |

Миграция охватывает весь инвентарь репозитория, а не только language_service: tests, tools, scripts, products, examples, security utilities, package metadata и CI.

## 7. Release gates

Reaper-only выпуск проходит только при одновременном выполнении условий:

1. На clean runner отсутствуют Python interpreter, pip и Python packages.
2. Stage 0 собирает полный объявленный Reaper toolchain.
3. Все canonical tests и conformance fixtures исполняются через Reaper.
4. Stage 1 и Stage 2 совпадают по нормализованным артефактам.
5. CLI, LSP, DAP и Studio не запускают Python-процессы.
6. Ни один workflow не устанавливает Python или Python-пакеты.
7. Поиск по исполняемому дереву не находит .py, pyproject.toml, Python-only requirements или Python packaging entry points.
8. Удалённые Python-компоненты имеют Reaper-native replacement evidence либо явно зарегистрированы как выведенные из продукта.
9. Pytyliki/DABI64 сохраняет узкую native-mechanism роль; source semantics остаётся в Reaper.
10. Rollback возвращается к последнему подписанному Reaper Stage 0/Stage 1. Возвращение Python не является допустимым rollback-маршрутом.

## 8. Запреты

- Не добавлять Python «временно», «только для тестов», «только для генерации» или «только для IDE».
- Не сохранять Python reference runtime как oracle.
- Не переписывать Reaper compiler в C17/JavaScript/другом языке под видом bootstrap.
- Не заменять отсутствующую Reaper-функцию фиктивной меткой DONE.
- Не удалять старую реализацию до Reaper-native замены и не продолжать считать её поддерживаемой реализацией.
- Не вводить второй parser, grammar profile или semantic authority.

**Итоговый критерий:** после завершения миграции Reaper собирает, проверяет, тестирует, редактирует и развивает Reaper. Python отсутствует в исполняемом дереве и во всём build/test/release контуре. Pytyliki остаётся только нативным механизмом под явными контрактами.
