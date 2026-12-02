![Ivan-VHS / Reaper](assets/ivan-vhs-brand.svg)

# Reaper

**Системный язык с семантикой, которую можно проверить.**

Reaper — язык системного программирования и локальная toolchain с собственным исходным форматом `.rpr`. Он объединяет специализированный frontend, диагностику исходников, нормативное Semantic Core, bytecode VM и экспериментальный путь нативной компиляции на C17. Смысл программы задаёт контракт языка, а не отдельный runtime.

**Для кого:** инженеры компиляторов, системные программисты и разработчики инструментов, которым нужны явные типы, эффекты, границы исполнения и воспроизводимое поведение.

**Основной цикл:** `Писать → Проверять → Исполнять → Подтверждать`

[Возможности языка](docs/FEATURES.md) · [Semantic Core v1](docs/REAPER_SEMANTIC_CORE_V1.md) · [Корпус соответствия](conformance/README.md) · [Архитектура](docs/ARCHITECTURE.md) · [Studio / IDE](docs/REAPER_IDE.md) · [Целевая архитектура языка и Studio](docs/REAPER_LANGUAGE_STUDIO_PRODUCTIZATION_V1_RU.md)

[English](README.md) · [Русский](README.ru.md) · [Українська](README.uk.md) · [简体中文](README.zh-CN.md)

---

## Что даёт Reaper

- **Собственный исходный язык.** Пишите программы `.rpr` с отдельными lexer, parser и диагностикой, привязанной к исходному коду.
- **Определённая семантика.** Semantic Core v1, машиночитаемый контракт, профиль грамматики и conformance corpus являются нормативными источниками для поддерживаемого среза языка.
- **Отдельный bytecode-путь.** Исследуйте и исполняйте программы через виртуальную машину Reaper.
- **Практический локальный цикл.** Используйте CLI, REPL и основу Windows Studio; LSP и DAP через стандартный ввод/вывод обеспечивают интеграцию с редакторами.
- **Нативное системное направление.** Путь C17 AOT охватывает явно заданное подмножество. Это ещё не полноценный backend с подтверждённым паритетом.

## Состояние реализации

| Область | Статус | Что это означает |
|---|---|---|
| Семантическая база, поддерживаемое reference-исполнение, bytecode VM, загрузка модулей и ограничение ресурсов | `DONE` | Проверено только для документированного среза языка |
| Native C17 AOT, единый Typed AST → verified IR pipeline, self-hosting и полная семантическая интеграция LSP/DAP | `PARTIAL` | Подмножества или структурные контракты; полного паритета нет |
| Детерминированный package manager и полный self-hosted compiler pipeline | `MISSING` | Не поставляются |

Python tree-walk runtime — совместимая/reference-реализация и differential oracle, а не определение семантики Reaper. VM и нативный компилятор — отдельные пути исполнения. Успешный seed corpus не подтверждает полноту языка или эквивалентность backend. См. [план миграции](docs/REAPER_SEMANTIC_CORE_MIGRATION_ROADMAP.md).

## Запуск сохранённого reference harness

Команды ниже запускают сохранённую Python tree-walk compatibility-реализацию поддерживаемого среза языка. Это временный differential oracle, а не семантический авторитет, production runtime или основа новых функций Reaper. Путь native C17 AOT пока частичный, поэтому репозиторий не заявляет о готовом production-ready native runtime.

Семантика языка определяется версионируемым Semantic Core и conformance corpus. Новая работа над runtime/compiler должна развивать нативную реализацию Reaper и её проверяемые интерфейсы, а не расширять Python reference harness.

Требования к сохранённому harness: Python 3.10–3.12. Для нативного compiler track: CMake 3.16+ и компилятор C17. Дополнительные compatibility-инструменты: Node.js 22/24. Основа Windows Studio требует Tkinter.

```sh
python -m venv .venv
python -m pip install -e .
python -m reaper --check examples/flow.rpr
python -m reaper examples/flow.rpr
```

Запуск REPL или основы Studio:

```sh
python -m reaper --repl
python reaper_desktop.py
```

Тесты reference runtime:

```sh
python -m unittest discover -s tests -v
```

Эти команды проверяют текущий reference workflow и не означают паритет native AOT.

Полный последовательный цикл проверки репозитория, native build, IDE-протоколов, conformance, примеров и упаковки:

```sh
bash scripts/verify-all.sh
# или: make verify-all
```

Отчёт, логи этапов, native build и wheel помещаются в `build/verify-all/`. Текущая проверка ещё использует сохранённые Python/Node compatibility-инструменты; это переходный test harness, а не целевой runtime Reaper.

## Язык и архитектура

Начните с [карты возможностей](docs/FEATURES.md), затем изучите [Semantic Core](docs/REAPER_SEMANTIC_CORE_V1.md) и [conformance corpus](conformance/README.md). [Compiler pipeline](docs/COMPILER_PIPELINE_V1.md), [dependency-first flow](docs/DEPENDENCY_FIRST_FLOW_V1.md), [hardware language](docs/HARDWARE_LANGUAGE.md) и [индекс документации](docs/README.md) раскрывают общую архитектуру.

[Stream Processing profile](docs/REAPER_STREAM_PROCESSING_V1.md) — специфицированное предложение, а не заявление о поставке всех описанных примитивов.

## Частые вопросы

**Что определяет поведение Reaper?** Версионируемое Semantic Core, грамматика и контракт conformance. Runtime обязан им соответствовать.

**Нативный компилятор завершён?** Нет. C17 AOT поддерживает ограниченное подмножество; полный паритет backend и единый verified IR pipeline ещё предстоит реализовать.

**Reaper — это оболочка над скриптами?** Нет. Он определяет собственный исходный язык и семантический контракт. Compatibility-инструменты — пути реализации, а не спецификация языка.

## Инженерные принципы

Явная семантика. Проверяемое исполнение. Версионируемые интерфейсы. Ограниченные эффекты. Никаких заявлений без свидетельств.

Перед вкладом прочитайте [CONTRIBUTING.md](CONTRIBUTING.md). Сообщения о безопасности — через [SECURITY.md](SECURITY.md). Reaper распространяется по [Apache-2.0](LICENSE).
