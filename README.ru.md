<!-- Reaper README · Русский · top-tier repository identity v1 -->
<div align="center">
<img src="assets/reaper-hero.svg" alt="Reaper language and toolchain hero artwork" width="100%" />
<img src="assets/reaper-architecture.svg" alt="Reaper source-to-runtime architecture diagram" width="49%" />
<img src="assets/screenshots/reaper-studio.png" alt="Reaper Studio desktop screenshot" width="49%" />

# Reaper — язык программирования с потоком выполнения

**Единое семантическое ядро. Типизированный FlowIR. Проверяемое понижение. Предсказуемое выполнение.**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<img src="https://img.shields.io/badge/Language-.rpr-171717?style=for-the-badge" alt="Reaper .rpr language" />
<img src="https://img.shields.io/badge/IR-Typed%20FlowIR-d4af37?style=for-the-badge" alt="Typed FlowIR" />
<img src="https://img.shields.io/badge/Tools-CLI%20%7C%20Studio-171717?style=for-the-badge" alt="CLI and Studio" />
</div>

## Обзор

Reaper — язык программирования и набор инструментов с приоритетом потоков для исходного кода `.rpr`. Конвейер преобразует текст программы в типизированное промежуточное представление, проверяет его и выполняет контролируемое понижение к среде исполнения или целевому артефакту. Репозиторий также содержит средства разработки, рабочие среды, интеграционные адаптеры и контракты соответствия.

## Основные возможности

- Лексер, парсер, профили синтаксиса и структурированная среда исполнения для программ `.rpr`.
- Типизированный FlowIR и поэтапный конвейер «исходник → проверка → понижение → артефакт».
- Исполнение байткода Reaper и семантические модели на `.rpr`; нативный бэкенд C17 выполняет документированное ограниченное подмножество.
- Статическая диагностика, REPL, JSON-вывод, лимиты исполнения и необязательные хеш-связанные журналы аудита.
- Модули с явными импортами, изолированными областями видимости, кэшированными экспортами и диагностикой циклов зависимостей.
- CLI, Clo Reaper Studio, многодокументный редактор RPR, инструменты NEKO и средства фреймворка SPIT.

## Модель компиляции и исполнения

```text
Исходный код `.rpr` → лексер и парсер → типизированный FlowIR → проверка → контролируемое понижение → VM или целевой артефакт.
```

## Быстрый старт

Для работы с `.rpr` требуется CLI/runtime Reaper. Для нативного бэкенда нужны CMake и компилятор с поддержкой C17. Необязательные настольные средства и интеграции имеют собственные требования к среде.

Запустите REPL и проверьте исходный код без его исполнения:

```bash
reaper --version
reaper --repl
reaper --check path/to/program.rpr
reaper path/to/program.rpr
```

## Нативный бэкенд

Необязательные нативные цели:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

## Инженерные границы

Нативный бэкенд C17 пока поддерживает только документированное проверенное подмножество. Общий совместимый хост и bootstrap самосборки остаются переходными компонентами; заявления о нативности или самосборке требуют прохождения acceptance-гейтов без Python и подтверждения поведенческого паритета. Сборка нативных целей через CMake не означает, что каждая программа `.rpr` уже является отдельным нативным исполняемым файлом.

## Архитектурная ответственность

Reaper `.rpr` — канонический источник семантики языка, политик приложений, рабочих процессов, проверок, тестов и собственных инструментов разработки. Нативные компоненты сохраняются для подтверждённых границ платформы, ABI, оборудования, графики, медиа и реального времени.

## Документация

- [Руководство по языку](LANGUAGE.md)
- [Начало работы](GETTING_STARTED.md)
- [Архитектура](ARCHITECTURE.md)
- [Контракт конвейера Flow-First](PRODUCT_CORE_V1.md)
- [Интерактивный атлас модулей](PROJECT_ATLAS.md)
- [Фреймворк SPIT](docs/SPIT_V1.md)
- [Локальный процесс ImageForge](docs/IMAGEFORGE_V1.md)
- [Миграция Reaper в экосистеме](docs/REAPER_ECOSYSTEM_MIGRATION_V1.md)
- [Лицензирование и сотрудничество](LICENSING_AND_COLLABORATION.md)
- [История выпусков](https://github.com/Ivan-VHS/Reaper/releases)

## Проверка

Run source checks with `reaper --check`. Native targets use CMake where enabled; conformance expectations are defined by project contracts and tests.

## Участие и лицензия

Contributions should follow [CONTRIBUTING.md](CONTRIBUTING.md). Licensing terms are in [LICENSING_AND_COLLABORATION.md](LICENSING_AND_COLLABORATION.md).

---

<sub>Maintained by [Ivan-VHS](https://github.com/Ivan-VHS). Status claims are limited to the verified implementation boundaries described above.</sub>
