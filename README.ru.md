# Reaper — универсальный язык программирования и системного проектирования

<p align="center"><strong>THE UNIVERSAL NATIVE LANGUAGE</strong></p>
<p align="center"><strong>Единая семантика. Проверяемая компиляция. Нативное исполнение.</strong></p>
<p align="center">[English (US)](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)</p>
<p align="center"><sub>SOVEREIGN EDITION 2027 · CLO REAPER</sub></p>

[English](README.md) · [Українська](README.uk.md) · **Русский** · [简体中文](README.zh-CN.md)

Reaper создаётся как единый универсальный язык программирования и нативная компиляторная платформа для всего стека разработки: продуктовых и AI/data-систем, облачных и распределённых сервисов, приложений и developer tools, операционных систем и средств безопасности, корпоративной и финансовой инфраструктуры. Архитектурная цель — одна семантика, единые типы, владение и эффекты, проверяемый IR и целевые backend'ы вместо пяти разрозненных языков и runtime.

Амбиция продукта высока, но заявления о реализации основаны на тестах. Сейчас прямой путь к исполняемому нативному файлу покрывает ограниченный профиль signed-i64 expressions для Linux x86-64/ELF64. Это ещё не AOT всего языка, не универсальный target-neutral Machine IR и не прямой компилятор PE/COFF. Ограниченный target-specific x86-64 Machine IR v1 уже реализован и проверяется. Ограниченный путь доступен через `reaper-native-aot`; точные границы и команды приведены в [контракте native AOT](docs/REAPER_NATIVE_AOT_TO_EXECUTABLE_V1.md).

- Лексер, парсер, профили синтаксиса и структурированная среда выполнения для файлов .rpr.
- Статический анализ и диагностика через командную строку.
- Явные импорты модулей, изолированные области видимости, кэшируемые экспорты и диагностика циклов зависимостей.
- Canonical IR с выбираемой Python bytecode VM; tree-walk interpreter сохраняется как путь совместимости.
- REPL, JSON-вывод, лимиты исполнения и необязательные hash-chained журналы аудита.
- Инструменты и интеграции для редакторов, фреймворков и локальных рабочих сред.

- **.SPIT 0.2.0:** C# 14 / .NET 10 framework для анализа архитектуры и совместимости .NET-проектов. Project Compass строит карту проектов и пакетов; Impact Radar показывает транзитивный радиус изменений; Atomic State Weave обеспечивает детерминированный граф и compare-and-commit snapshots. Опциональный **Roslyn API Radar** сохраняет baseline публичных объявлений и находит удалённые/изменённые сигнатуры до релиза. Команды: `spit doctor`, `spit impact`, `spit plan`, `spit api snapshot`, `spit api compare`. Анализ ограничен и read-only: исходники не запускаются. [Основная спецификация](docs/SPIT_V1.md) · [API Radar](docs/SPIT_API_RADAR_V1.md).
- **Публикация через NuGet:** подготовлены три согласованных пакета: `Reaper.SPIT` (core), `Reaper.SPIT.Roslyn` (опциональный API Radar) и `Reaper.SPIT.Tool` (глобальная команда `spit`). Публичная загрузка требует проверенного релиза, свободных package ID и секрета `NUGET_API_KEY` в GitHub Actions. [Инструкция](docs/SPIT_NUGET.md).
- Hyter остаётся существующим планировщиком framework descriptors; .SPIT его не заменяет и не дублирует.
- Исполнение внешних C#-проектов в .SPIT запрещено по умолчанию. Процессный supervisor не является OS sandbox.

## 3. 🩸 СПЕЦИФИКАЦИЯ КРОВАВОГО ПАКТА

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

См. [CONTRIBUTING.md](CONTRIBUTING.md), [SECURITY.md](SECURITY.md) и [LICENSE](LICENSE).
