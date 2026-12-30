# Reaper: потоково-ориентированный язык программирования

<!-- README_LANGUAGE_SWITCHER -->
**Языки:** [English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)
<!-- /README_LANGUAGE_SWITCHER -->
> Карта проектов: [единый каталог проектов Ivan-VHS](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_INDEX.md).

[English](README.md) · [Українська](README.uk.md) · **Русский** · [简体中文](README.zh-CN.md)

![Скриншот настольного приложения Reaper Studio](assets/screenshots/reaper-studio.png)

> Превью интерфейса Reaper Studio; наличие дистрибутива проверяйте отдельно в GitHub Releases.

**IVAN-VHS / IMPERIAL NOIR & GLASS.** Проект входит в инженерный портфель с общей визуальной оболочкой; идентичность языка Reaper, технические границы и фактическая зрелость остаются определяющими. [Стандарт портфельного бренда](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_BRAND_STANDARD_V1.md).

- Лексер, парсер, профили синтаксиса и структурированная среда выполнения для файлов .rpr.
- Статический анализ и диагностика через командную строку.
- Явные импорты модулей, изолированные области видимости, кэшируемые экспорты и диагностика циклов зависимостей.
- Canonical IR с выбираемой Python bytecode VM; tree-walk interpreter сохраняется как путь совместимости.
- REPL, JSON-вывод, лимиты исполнения и необязательные hash-chained журналы аудита.
- Инструменты и интеграции для редакторов, фреймворков и локальных рабочих сред.

## Статус реализации

Python reference runtime — основная исполняемая реализация языка. Нативные библиотеки и интеграции на C17 развиваются параллельно, но это пока не означает полной совместимости нативного компилятора, self-hosting или native AOT для всех возможностей языка.

## Быстрый старт

Требуется Python 3.10 или новее. Выполняйте команды из корня репозитория:

~~~bash
python -m reaper --version
python -m reaper --repl
~~~

Проверить файл без его выполнения:

~~~bash
python -m reaper --check path/to/program.rpr
~~~

Запустить программу Reaper:

~~~bash
python -m reaper path/to/program.rpr
~~~

## Нативные компоненты

В репозитории также есть компоненты на C17 и конфигурация CMake. Нативные цели можно собрать компилятором с поддержкой C17:

~~~bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
~~~

## Платформы

Reference runtime ориентирован на Windows, Linux и macOS. Графическая рабочая среда сейчас сосредоточена на Windows.

## Документация

- [Руководство по языку](LANGUAGE.md)
- [Начало работы](GETTING_STARTED.md)
- [Контракт проекта](docs/UNIFIED_PROJECT_CONTRACT.md)
- [Примеры](examples/README.md)

## Участие и лицензия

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

## Reaper Studio, desktop build и установщик

Reaper Studio — Tk desktop IDE для файлов `.rpr` и `.ka`. Workflow desktop build настроен на создание отдельного ZIP приложения и универсального Python runtime wheel для version tags `v*`.

В [GitHub Releases](https://github.com/Ivan-VHS/Reaper/releases) сейчас указан только `preview-2026-12-04` без прикреплённых binary assets. ZIP приложения и wheel пока нельзя скачать. Python reference runtime можно установить из исходников:

```sh
python -m pip install -e .
python -m reaper --check examples/flow.rpr
python -m reaper examples/flow.rpr
reaper-studio
```

### IVHS-Installer

IVHS-Installer — общий пакетный установщик desktop-приложений Ivan-VHS. Он определяет ОС и архитектуру хоста, выбирает совместимые assets из репозиториев приложений и проверяет SHA-256 издателя, когда такой digest опубликован. Портативные пакеты устанавливаются в пользовательский каталог. Windows-only пакет не предлагается Linux или macOS.

Первый каталог охватывает Reaper Studio, Pytyliki Workbench, OPlague Workbench, VentuSample, DAK Native Desktop, Kaskad Workbench, Ynifed Workbench и MEMENTO Desktop. Фактическая доступность определяется опубликованными release assets каждого проекта. См. [IVHS-Installer v1](docs/IVHS_INSTALLER_V1.md).

## Neural learning и AutoTeacher

Reaper содержит локальный CPU neural-learning engine с восемью семействами моделей: Balam, Chinch Sopio-M, JJUUy, Bell AMI, U men YART, Soni Spros, Pbravanchio и EVANJELLY. Реализованы локальное automatic differentiation, mini-batch training, Adam/SGD и JSON checkpoints без внешних AI-сервисов.

```sh
reaper-neural catalog
reaper-neural self-test
reaper-neural-teacher train --data dataset.json --model all --task regression --checkpoint-dir models/learned
reaper-neural-teacher self-test
```

API `reaper.neural_teacher.AutoTeacher` выполняет preflight датасета, выбор режима обучения, детерминированное разделение validation, ограниченный training plan, early stopping и опциональные JSON checkpoints. Данные остаются локальными и используются только при явной передаче. См. [Neural Frameworks v1](docs/NEURAL_FRAMEWORKS_V1.md) и [Neural AutoTeacher v1](docs/NEURAL_AUTO_TEACHER_V1.md).

## HYR / HopeYouRise — самостоятельный игровой движок

HYR в каталоге `hyr/` — независимо собираемый C17 2D runtime. Reaper соединяет его с отдельно тестируемыми библиотеками combat и sprite presentation; игровые правила остаются в Reaper contracts, а не вшиваются в операционную систему.

Сборка и тестирование движка отдельно:

```sh
cmake -S hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
```

DAK использует HYR через user-space host boundary для ввода, прав сессии и отображения поверхностей. HYR не является kernel module. См. [HYR Engine v1](docs/HYR_ENGINE_V1.md) и [HYR ecosystem adapters v1](docs/HYR_ECOSYSTEM_ADAPTERS_V1.md).

## Проверка многомодульного проекта и лимиты ресурсов

Статическая проверка многофайлового проекта:

```sh
python -m reaper project check reaper.project.json
```

Команда проверяет import closure и effect policy без исполнения проекта. Reference runtime поддерживает ограничения `--steps N`, `--items N` и `--text-length N`. Native FFI включается только явно через `--allow-native-ffi`; загружать следует только доверенные библиотеки.

## Release lifecycle, стандарты качества и вклад

- [Reaper 2027 Language Quality Standard](docs/REAPER_2027_LANGUAGE_STANDARD.md): 300 критериев качества и шесть acceptance gates.
- [Release lifecycle specification](release/SPEC.md): требования Alpha/Beta/RC/GA/LTS, SemVer, воспроизводимые артефакты и разбор инцидентов.
- [Release controller policy](release/release_lifecycle.rpr) и [policy tests](release/release_lifecycle_tests.rpr).
- [Migration policy](release/MIGRATION.md) и [реестр известных проблем и evidence](release/KNOWN_ISSUES.md).
- [Product Core Audit](product-core/PRODUCT_CORE_AUDIT_V1.json): выбранные основные модули, наблюдаемый статус реализации и productization gates.
- [Единый стандарт документации](docs/UNIFIED_DOCUMENTATION_STANDARD.md) и [контроль документации](docs/DOCUMENTATION_CONTROL.md).

Общая визуальная система следует [IVHS Unified Visual System 2027](design-system/IVHS_UNIFIED_DESIGN_SYSTEM_2027.md). Инвентарь цветов описан в [IVHS Triad 22](docs/IVHS_COLOR_SYSTEM_V1.md). Файл CSS 2027 остаётся прототипом dark mode и не является законченной production-темой.

Проект распространяется по [Apache-2.0](LICENSE). Изменения обязаны сохранять контракты между синтаксисом, семантикой, IR, runtime, ABI и backend.
