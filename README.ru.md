# Reaper — системный язык и рабочая среда

> Язык `.rpr` с потоковой моделью, эталонная среда исполнения и развиваемый native-компилятор/toolchain C17 для программирования систем и аппаратно-ориентированных задач.

**Спецификация**

> **Psychoporter 666** — точность архитектора × энергия исследователя × прослеживаемые доказательства. [Общий стандарт документации](https://github.com/Ivan-VHS/DAK/blob/main/docs/PSYCHOPORTER_DOCUMENTATION_STYLE_V1.md).  
> **Редакционная редакция · 2026-11-28:** обновлены подача и навигация; авторство, условия лицензий и сторонняя атрибуция сохранены.


<picture><source media="(prefers-color-scheme: dark)" srcset="assets/readme/dashboard.svg"><img src="assets/readme/dashboard-light.svg" alt="Язык Reaper и инструменты разработчика" width="100%"></picture>

[![CI](https://img.shields.io/github/actions/workflow/status/Ivan-VHS/Reaper/ci.yml?branch=main&label=CI)](https://github.com/Ivan-VHS/Reaper/actions/workflows/ci.yml) [![Native C17](https://img.shields.io/github/actions/workflow/status/Ivan-VHS/Reaper/native-c.yml?branch=main&label=Native%20C17)](https://github.com/Ivan-VHS/Reaper/actions/workflows/native-c.yml) [![Apache-2.0](https://img.shields.io/github/license/Ivan-VHS/Reaper)](LICENSE)

> **Flow-first-синтаксис. Явные контракты. Диагностика с сохранением контекста исходника.**

## Пакет творческих и исследовательских модулей HARVEST

HARVEST объединяет 16 версионируемых модулей Reaper для профилей голосовых характеристик, творческих циклов, хронологии, языковых метрик, учёта конфликтов, культурного контекста, доказательств, аудиоаннотаций, метрик ритма и рифмовки, структуры альбомов и графов сотрудничества. Общие компоненты предоставляют проверку контрактов, диагностику, хранение снимков, транзакционные переходы и синхронный граф зависимостей. См. [интеграцию HARVEST в Reaper](docs/HARVEST_REAPER_INTEGRATION.md). Пакет остаётся `authored_unverified`, пока соответствие не подтверждено проверками runtime и CI.

## Состав

- Processor Engineering Platform v1: манифесты проектов и целей, проверки Typed Registry, read-only сведения CPU/ISA от Pytyliki и текущий host AOT-срез scalar C17. Генерация кода под конкретные ISA и привилегированные операции с процессором не заявляются.
- Процессорные backend-прототипы v1: пять независимых ограниченных реализаций на C17 — кодировщик RV32I, flat-image linker, эмулятор подмножества ISA, комбинаторный SystemVerilog emitter и проверка булевой эквивалентности. Квалификация для целевого процессора или реального оборудования не заявлена.
- Исходный язык Reaper, lexer/parser, эталонная среда и диагностика.
- Neural Contract System v1: версионируемые контракты модели, портов данных, инференса, обучения, федерации, безопасности, происхождения данных и поведения выходов. Реализована модель политик эталонной среды; выполнение/обучение нейросети и паритет C17 не заявляются.
- CLI, REPL, основа Windows Studio, службы LSP и DAP.
- Экспериментальная реализация на C17; она пока не равна по возможностям эталонной среде.
- NOO TAH передаёт выполнение JavaScript официальному Node.js.
- Генерация каркасов Jora и композиция возможностей; пакеты каталога пока являются спецификациями, а не устанавливаемыми редакторами.

Документы: [Processor Engineering Platform](docs/PROCESSOR_ENGINEERING_PLATFORM.md) · [Возможности](docs/FEATURES.md) · [Архитектура](docs/ARCHITECTURE.md) · [Hardware Language](docs/HARDWARE_LANGUAGE.md) · [Фабрика Jora](docs/JORA_APPLICATION_FACTORY.md) · [Studio](docs/REAPER_IDE.md) · [NOO TAH](docs/NOO_TAH.md).

Reaper — язык системного программирования и локальная среда разработки. Текущая реализация разделена на два самостоятельных направления: эталонная среда Python и экспериментальная нативная реализация C17. Нативная ветка пока не обладает полным паритетом с эталонной средой. Windows Studio, службы LSP/DAP и внешние адаптеры являются отдельными инструментальными компонентами.

## Пример языка

Язык `.rpr` использует flow-first-выражения и оператор `::`: значение слева передаётся первым аргументом функции справа.

~~~reaper
craft double(value) {
    yield value * 2
}

make values := [1, 2, 3]
make result := values :: map(double) :: sum()
emit "result = " ++ text(result)
~~~

После установки эталонной среды запустите пример из репозитория:

~~~sh
python -m venv .venv
python -m pip install -e .
python -m reaper --check examples/flow.rpr
python -m reaper examples/flow.rpr
~~~

## Реализованные компоненты

- **Эталонная среда языка:** lexer, parser, AST-интерпретатор, CLI/REPL, структурированная диагностика и ограниченное выполнение.
- **Canonical IR и VM:** выбираемая Python bytecode VM поверх Canonical IR; обход дерева остаётся режимом совместимости по умолчанию.
- **Модули:** версионированные импорты/экспорты `.rpr`, изолированные области видимости, кэш экспортов, граф зависимостей и диагностика циклов.
- **Статический анализ:** консервативный вывод типов для поддерживаемых конструкций AST. Неизвестные значения на границах модулей и хоста остаются `Any`; это ещё не полная sound type system.
- **Учёт ресурсов:** квоты heap и открытых файлов, лимиты выполнения и детерминированная очистка. Это ограничения среды выполнения, а не security sandbox для недоверенных программ.
- **Нативная ветка C17:** частичные lexer/parser, собственный AST, проверяемый IR, оптимизатор и ограниченное lowering. Scalar AOT-подмножество генерирует C17 для установленного toolchain GCC/Clang; полного паритета с reference runtime нет.
- **Реестр архитектуры:** 66 стабильных архитектурных концепций в девяти слоях, точный поиск и ограниченная проверка графа зависимостей.
- **Инструменты разработчика:** основа Windows Studio, службы LSP/DAP через stdio, помощники Kora и необязательная интеграция NOO TAH. NOO TAH передаёт выполнение JavaScript официальной среде Node.js.
- **Композиция продуктов:** эталонная среда предоставляет 18 внутрипроцессных продуктовых сервисов. Записи каталога Jora и описания framework не становятся автоматически устанавливаемыми приложениями.

Embedded workbench создаёт и проверяет справочные MCU-проекты и может вызывать установленные пользователем toolchain. Встроенной прошивки устройств и live hardware debugging нет. MMIO-дескрипторы проверяются через bus, предоставленный хостом; физическая память не отображается.

## Сборка и тесты

Требования: Python 3.10+ для эталонной среды; CMake 3.16+ и компилятор C17 для нативной ветки; Node.js 22/24 для необязательных compatibility-проверок; Tkinter для Windows Studio.

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DREAPER_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
~~~

CTest запускает нативные тесты C и, если найден интерпретатор Python, дополнительные проверки эталонной среды и репозитория.

Запуск REPL или установленной Studio:

~~~sh
python -m reaper --repl
reaper-studio
~~~

## Интеграции и границы доверия

- Снимки устройств OPlague импортируются как версионированный JSON и сравниваются offline.
- Вызовы C ABI Pytyliki требуют явного включения и выбора доверенной ABI-совместимой библиотеки вызывающей стороной.
- Обмен с VentuSample основан на manifest: Reaper читает объявленные метаданные и не изменяет WAV-файлы.
- Федерация OCTA-8 фиксирует peer-контракты; она не создаёт центральную среду выполнения и не выдаёт привилегии.

Эффекты файловой системы, процессов, сети, часов, shell и native-библиотек должны оставаться явными или opt-in. Native FFI выполняет код внутри процесса и должен загружать только доверенные библиотеки.

## Документация

- [Возможности](docs/FEATURES.md) · [Архитектура](docs/ARCHITECTURE.md)
- [Нативный компилятор](docs/NATIVE_COMPILER.md) · [Hardware Language](docs/HARDWARE_LANGUAGE.md)
- [Лимиты runtime](docs/RUNTIME_PLATFORM.md) · [Библиотека Kora](docs/KORA.md)
- [Studio и IDE](docs/REAPER_IDE.md) · [Фабрика Jora](docs/JORA_APPLICATION_FACTORY.md)
- [План реализации](docs/IMPLEMENTATION_ROADMAP.md) · [Индекс документации](docs/README.md)
- [NOO TAH JavaScript boundary](docs/NOO_TAH.md)
- [Shared ecosystem standards](https://github.com/Ivan-VHS/DAK/blob/main/docs/UNIFIED_DOCUMENTATION_STANDARD.md)

[Вклад в проект](CONTRIBUTING.md) · [Безопасность](SECURITY.md) · [Apache-2.0](LICENSE)

## Связанное математическое исследование

[Предложение Теории Вьюненко K3 v0.4.0](https://github.com/Ivan-VHS/Kaskad/pull/36) документирует CRT-разложение пополнения с основанием 1000 и единственные бесконечные позиционные последовательности коэффициентов. Это внешняя математическая ссылка: она не добавляет синтаксис Reaper, зависимость runtime, компилятора, стандартной библиотеки, ABI или сборки. Подробнее — [в локальной справке](docs/VYUNENKO_K3_RESEARCH_REFERENCE.md).
