# Reaper

<!-- README_LANGUAGE_SWITCHER -->
**Языки:** [English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)
<!-- /README_LANGUAGE_SWITCHER -->
> Карта проектов: [единый каталог проектов Ivan-VHS](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_INDEX.md).

![Reaper — Ivan-VHS portfolio hero](docs/uiux/hero.svg)

**IVAN-VHS / IMPERIAL NOIR & GLASS.** Проект входит в инженерный портфель с общей визуальной оболочкой; идентичность языка Reaper, технические границы и фактическая зрелость остаются определяющими. [Стандарт портфельного бренда](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_BRAND_STANDARD_V1.md).

**Язык программирования с потоковой композицией, семантическим ядром и многоуровневым toolchain.**

Reaper предназначен для описания последовательных преобразований данных, типизированных контрактов и явных границ эффектов. Основной формат исходников — .rpr. Украинский профиль KA использует расширение .ka и те же канонические семантические правила.

[![CI](https://github.com/Ivan-VHS/Reaper/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Reaper/actions/workflows/ci.yml)
[![Desktop build](https://github.com/Ivan-VHS/Reaper/actions/workflows/desktop-build.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Reaper/actions/workflows/desktop-build.yml)
[![CodeQL](https://github.com/Ivan-VHS/Reaper/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Reaper/actions/workflows/codeql.yml)

## Модель языка

- **Потоковая композиция:** оператор :: задаёт порядок преобразований.
- **Контракты:** поддерживаемые конструкции описывают предусловия, постусловия и инварианты состояния.
- **Эффекты:** ввод-вывод, изменение состояния и привилегированные операции имеют явные границы.
- **Диагностика:** стабильные коды и координаты исходника используются CLI и редакторными инструментами.
- **Исполнение:** Python reference runtime задаёт эталонное поведение поддерживаемого подмножества.
- **KA:** украинские ключевые слова и Unicode-идентификаторы отображаются на каноническую семантику.

Пример:

~~~rpr
craft double(value) {
    yield value * 2
}

make values := [1, 2, 3, 4, 5]
make doubled := values :: map(double)
emit doubled
~~~

Поддержка конструкции зависит от конкретного backend. Наличие парсинга в одном инструменте не означает, что другой backend умеет её выполнять.

## Состояние реализации

| Поверхность | Назначение | Граница зрелости |
|---|---|---|
| Lexer, parser и semantic checks | Frontend поддерживаемого подмножества | Определяется семантическими тестами и conformance corpus |
| Python runtime | Эталонная семантика исполнения | Основной behavioral reference |
| CLI и REPL | Проверка, запуск и отчёты | Python package entry points |
| Reaper Studio | Tk desktop IDE для .rpr и .ka | Наличие IDE не означает паритет backend |
| LSP и DAP | Редакторные протоколы | Возможности учитываются отдельно |
| Native C17 compiler | Проверенный IR и ограниченный lowering | Частичная реализация без полного паритета языка, ABI и runtime |
| VOLT//15 backend | Native subset с ограниченными intrinsics | Не является универсальным native backend |

Успешная native-сборка подтверждает только реально собранные targets и проверенные случаи. Она не доказывает полную совместимость с .rpr или паритет с Python reference runtime.

## Требования и установка

- Python 3.10+ для пакета и reference runtime.
- CMake 3.16+ и компилятор C17 для native targets.
- Git.

Установка из корня репозитория:

~~~sh
python -m pip install -e .
~~~

Проверка без исполнения:

~~~sh
python -m reaper --check examples/flow.rpr
~~~

Запуск через reference runtime:

~~~sh
python -m reaper examples/flow.rpr
~~~

Запуск Reaper Studio:

~~~sh
reaper-studio
~~~

Либо напрямую из checkout:

~~~sh
python reaper_desktop.py
~~~

## Проверка репозитория

~~~sh
make verify-all
~~~

Основная точка входа проверки — [scripts/verify-all.sh](scripts/verify-all.sh). Конкретный перечень проверок определяется её выводом и CI workflow текущего commit.

Makefile также предоставляет стандартные цели:

~~~sh
make build
make test
~~~

## Основные параметры CLI

| Команда или опция | Назначение |
|---|---|
| python -m reaper FILE.rpr | Исполнение через reference runtime |
| --check / --lint | Парсинг и статический анализ без исполнения |
| --syntax-only | Только lexer и parser |
| --engine treewalk / --engine vm | Выбор reference execution engine |
| --json | Структурированный результат и диагностика |
| --profile | Время и число шагов интерпретатора |
| --steps N, --items N, --text-length N | Ограничения ресурсов reference runtime |
| --emit-c PATH | Генерация поддерживаемого подмножества C17 |
| --native PATH | Сборка поддерживаемого native subset |
| --capsule-root PATH | Локальное хранилище Capsule |

## Reaper Generative Studios

В репозитории добавлены пять Reaper-native движков генерации: [Glyphloom, Markforge, Surfacecraft, Diagramica и Kinetica](docs/GENERATIVE_STUDIOS_V1.md). Их исходники `.rpr` и контракты включены в пакет `reaper.generative`. Матрица покрытия связывает все 100 исходных идей с реальным статусом зрелости: запись в каталоге или метаданные не считаются полноценным редактором, рендерером или медиадвижком.

Запуск общего workbench на reference runtime:

```sh
python -m reaper applications/generative/workbench.rpr
python -m unittest tests.test_generative_studios -v
```

## Инженерные границы

## Архитектура и документация

- [Стандарт качества языка Reaper 2027](docs/REAPER_2027_LANGUAGE_STANDARD.ru.md) — реестр 300 качеств, шесть инженерных ворот и уровни зрелости.

- [Semantic Core](docs/REAPER_SEMANTIC_CORE_V1.md)
- [Матрица функций](docs/FEATURES.md)
- [Compiler pipeline](docs/COMPILER_PIPELINE_V1.md)
- [Архитектура](docs/ARCHITECTURE.md)
- [Conformance corpus](conformance/README.md)
- [Профиль KA](docs/KA_UKRAINIAN_CODING_PROFILE_V1.md)
- [Reaper Studio](docs/REAPER_IDE.md)
- [Индекс документации](docs/README.md)
- [Участие](CONTRIBUTING.md) · [Безопасность](SECURITY.md)

При изменениях сохраняйте контракты синтаксиса, семантики, IR, runtime и backend. Лицензия: [Apache-2.0](LICENSE).

## Материалы для новых участников

- [Начало работы](GETTING_STARTED.ru.md)
- [Частые вопросы](FAQ.ru.md)

## Полнота инженерной организации репозитория
Карта приёмки проекта по шкале 0→100: [профиль инженерной полноты](docs/REPOSITORY_ENGINEERING_COMPLETENESS_V1.md). Машинный контракт путей и workflow: [repository-completeness.v1.json](repository-completeness.v1.json). Проверка запускается командой `python tools/verify_repository_completeness.py`.
