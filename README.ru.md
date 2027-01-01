# Reaper — язык программирования Flow-First и набор инструментов

![Reaper — Ivan-VHS portfolio hero](docs/uiux/hero.svg)

**IVAN-VHS / IMPERIAL NOIR & GLASS.** Проекты портфеля используют общую визуальную оболочку; назначение, технические границы, зрелость и собственная идентичность каждого продукта остаются определяющими.

![Reaper — Ivan-VHS portfolio hero](docs/uiux/hero.svg)

**IVAN-VHS / IMPERIAL NOIR & GLASS.** Проект входит в инженерный портфель с общей визуальной оболочкой; идентичность языка Reaper, технические границы и фактическая зрелость остаются определяющими. [Стандарт портфельного бренда](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_BRAND_STANDARD_V1.md).

**Язык программирования с потоковой композицией, семантическим ядром и многоуровневым toolchain.**

[English (US)](README.md) · [Українська](README.uk.md) · **Русский** · [简体中文](README.zh-CN.md)

Reaper — язык программирования и набор инструментов для описания намерений программы в структурированном исходном коде `.rpr`. Редактор, frontend, runtime, консольные инструменты и интеграции — отдельные этапы единой контрактной системы. Проект делает упор на понятные процессы, чёткие границы и диагностику с сохранением полезного контекста.

## Возможности языка и инструментальной цепочки

- **Frontend языка:** разбор и проверка Reaper-кода, типизированные структуры и стабильные диагностические коды `RPR-E####` там, где они определены.
- **CLI и Studio:** проверка исходного кода через командную строку и настольную среду.
- **RPR File Editor:** многодокументное редактирование `.rpr`, подсветка синтаксиса, каноническая диагностика, безопасное сохранение и форматирование. Открытие и сохранение файла не запускает его.
- **NEKO v2:** упаковка, проверка, анализ и распаковка индексированного контейнера без потерь через API Reaper и CLI `reaper-neko`.
- **Hyter:** преобразование ограниченных описаний фреймворков в детерминированные планы с привязкой к digest и явными снимками promotion/rollback. Это не универсальное слияние исходного кода разных языков.
- **.SPIT:** анализ .NET workspace, транзитивных зависимостей проектов, расхождений версий NuGet и построение детерминированных планов развития инструментом C# 14 / .NET 10.
- **ImageForge:** необязательный локальный сервис генерации изображений, устанавливаемый отдельно. Веса моделей и совместимые inference-backend не входят в комплект.

## Быстрый старт

Требования зависят от сценария. Документированный пакет языка использует Python; у дополнительных сервисов и интеграций собственные зависимости.

```sh
python -m pip install -e .
python -m reaper --check examples/flow.rpr
python -m reaper --help
```

Необязательные компоненты устанавливаются и настраиваются отдельно. Успешная проверка исходника не означает, что установлен каждый runtime, нативный компилятор или внешний provider.

## Текущая зрелость и ограничения

В проекте работают frontend языка, диагностика, CLI, Studio и безопасное редактирование RPR. Паритет компилятора и runtime, расширенное conformance-покрытие, зрелость нативного toolchain и self-hosting — отдельные цели развития. Reaper не заявляет компилятор без зависимостей или полностью автономную загрузку.

ImageForge работает только при наличии совместимого локального backend и установленной модели. План Hyter или отчёт .SPIT — проверяемые данные; они не запускают код проекта и не изменяют workspace скрытно.

## Документация и навигация

- [Обзор языка](LANGUAGE.md)
- [Архитектура](ARCHITECTURE.md)
- [Начало работы](GETTING_STARTED.md)
- [Визуальный справочник](VISUAL_HELP_ATLAS.md)
- [Спецификация NEKO v2](docs/NEKO_V2.md)
- [Спецификации Hyter и .SPIT](docs/)
- [Релизы](https://github.com/Ivan-VHS/Reaper/releases)
- [Участие в разработке](CONTRIBUTING.md) · [Безопасность](SECURITY.md) · [Лицензия](LICENSE)

## Поисковые темы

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
