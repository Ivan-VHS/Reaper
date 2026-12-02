# Reaper — системна мова та робоче середовище

> Мова `.rpr` із потоковою моделлю, еталонне середовище виконання та native-компілятор/toolchain C17, що розвивається, для системного й апаратно-орієнтованого програмування.

**Специфікація**

> **Psychoporter 666** — точність архітектора × енергія дослідника × простежувані докази. [Спільний стандарт документації](https://github.com/Ivan-VHS/DAK/blob/main/docs/PSYCHOPORTER_DOCUMENTATION_STYLE_V1.md).  
> **Редакційна редакція · 2026-11-28:** оновлено подачу й навігацію; авторство, умови ліцензій і сторонню атрибуцію збережено.


<picture><source media="(prefers-color-scheme: dark)" srcset="assets/readme/dashboard.svg"><img src="assets/readme/dashboard-light.svg" alt="Мова Reaper та інструменти розробника" width="100%"></picture>

[![CI](https://img.shields.io/github/actions/workflow/status/Ivan-VHS/Reaper/ci.yml?branch=main&label=CI)](https://github.com/Ivan-VHS/Reaper/actions/workflows/ci.yml) [![Native C17](https://img.shields.io/github/actions/workflow/status/Ivan-VHS/Reaper/native-c.yml?branch=main&label=Native%20C17)](https://github.com/Ivan-VHS/Reaper/actions/workflows/native-c.yml) [![Apache-2.0](https://img.shields.io/github/license/Ivan-VHS/Reaper)](LICENSE)

> **Flow-first-синтаксис. Явні контракти. Діагностика зі збереженням контексту вихідного коду.**

## Пакет творчих і дослідницьких модулів HARVEST

HARVEST об’єднує 16 версіонованих модулів Reaper для профілів голосових характеристик, творчих циклів, хронології, мовних метрик, обліку конфліктів, культурного контексту, доказів, аудіоанотацій, метрик ритму й римування, структури альбомів і графів співпраці. Спільні компоненти забезпечують перевірку контрактів, діагностику, зберігання знімків, транзакційні переходи та синхронний граф залежностей. Див. [інтеграцію HARVEST у Reaper](docs/HARVEST_REAPER_INTEGRATION.md). Пакет залишається `authored_unverified`, доки відповідність не підтверджено перевірками runtime та CI.

## Склад

- Processor Engineering Platform v1: маніфести проєктів і цілей, перевірки Typed Registry, read-only дані CPU/ISA від Pytyliki та поточний host AOT-зріз scalar C17. Генерація коду під конкретні ISA й привілейовані операції з процесором не заявляються.
- Прототипи процесорних backend-ів v1: п’ять незалежних обмежених реалізацій на C17 — кодер RV32I, flat-image linker, емулятор підмножини ISA, комбінаторний SystemVerilog emitter і перевірка булевої еквівалентності. Кваліфікація для цільового процесора чи реального обладнання не заявлена.
- Мова Reaper, lexer/parser, еталонне середовище та діагностика.
- Neural Contract System v1: версіоновані контракти моделі, портів даних, інференсу, навчання, федерації, безпеки, походження даних і поведінки виходів. Реалізовано модель політик еталонного середовища; виконання/навчання нейромережі та паритет C17 не заявляються.
- CLI, REPL, основа Windows Studio, служби LSP і DAP.
- Експериментальна реалізація на C17; вона ще не має повного паритету з еталонним середовищем.
- NOO TAH делегує виконання JavaScript офіційному Node.js.
- Генерація каркасів Jora та композиція можливостей; пакети каталогу поки є специфікаціями, а не встановлюваними редакторами.

Документи: [Processor Engineering Platform](docs/PROCESSOR_ENGINEERING_PLATFORM.md) · [Можливості](docs/FEATURES.md) · [Архітектура](docs/ARCHITECTURE.md) · [Hardware Language](docs/HARDWARE_LANGUAGE.md) · [Фабрика Jora](docs/JORA_APPLICATION_FACTORY.md) · [Studio](docs/REAPER_IDE.md) · [NOO TAH](docs/NOO_TAH.md).

Reaper — мова системного програмування та локальне середовище розробки. Поточна реалізація розділена на два окремі напрями: еталонне середовище Python та експериментальна нативна реалізація C17. Нативна гілка ще не має повного паритету з еталонним середовищем. Windows Studio, служби LSP/DAP і зовнішні адаптери є окремими інструментальними компонентами.

## Приклад мови

Мова `.rpr` використовує flow-first-вирази й оператор `::`: значення ліворуч передається першим аргументом функції праворуч.

~~~reaper
craft double(value) {
    yield value * 2
}

make values := [1, 2, 3]
make result := values :: map(double) :: sum()
emit "result = " ++ text(result)
~~~

Після встановлення еталонного середовища запустіть приклад із репозиторію:

~~~sh
python -m venv .venv
python -m pip install -e .
python -m reaper --check examples/flow.rpr
python -m reaper examples/flow.rpr
~~~

## Реалізовані компоненти

- **Еталонне середовище мови:** lexer, parser, AST-інтерпретатор, CLI/REPL, структурована діагностика та обмежене виконання.
- **Canonical IR і VM:** доступна для вибору Python bytecode VM поверх Canonical IR; обхід дерева залишається режимом сумісності за замовчуванням.
- **Модулі:** версіоновані імпорти/експорти `.rpr`, ізольовані області видимості, кеш експортів, граф залежностей і діагностика циклів.
- **Статичний аналіз:** консервативне виведення типів для підтримуваних конструкцій AST. Невідомі значення на межах модулів і хоста залишаються `Any`; це ще не повна sound type system.
- **Облік ресурсів:** квоти heap і відкритих файлів, обмеження виконання та детерміноване очищення. Це запобіжники runtime, а не security sandbox для недовірених програм.
- **Нативна гілка C17:** часткові lexer/parser, власний AST, перевірюваний IR, оптимізатор і обмежене lowering. Scalar AOT-підмножина генерує C17 для встановленого toolchain GCC/Clang; повного паритету з reference runtime немає.
- **Реєстр архітектури:** 66 стабільних архітектурних концепцій у дев’яти шарах, точний пошук і обмежена перевірка графа залежностей.
- **Інструменти розробника:** основа Windows Studio, служби LSP/DAP через stdio, помічники Kora та необов’язкова інтеграція NOO TAH. NOO TAH делегує виконання JavaScript офіційному середовищу Node.js.
- **Композиція продуктів:** еталонне середовище надає 18 внутрішньопроцесних продуктових сервісів. Записи каталогу Jora й описи framework не стають автоматично встановлюваними застосунками.

Embedded workbench створює та перевіряє довідкові MCU-проєкти й може викликати встановлені користувачем toolchain. Вбудованого прошивання пристроїв і live hardware debugging немає. MMIO-дескриптори перевіряються через bus, наданий хостом; фізична пам’ять не відображається.

## Збирання та тести

Вимоги: Python 3.10+ для еталонного середовища; CMake 3.16+ і компілятор C17 для нативної гілки; Node.js 22/24 для необов’язкових compatibility-перевірок; Tkinter для Windows Studio.

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DREAPER_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
~~~

CTest запускає нативні тести C і, якщо знайдено інтерпретатор Python, додаткові перевірки еталонного середовища та репозиторію.

Запуск REPL або встановленої Studio:

~~~sh
python -m reaper --repl
reaper-studio
~~~

## Інтеграції та межі довіри

- Знімки пристроїв OPlague імпортуються як версіонований JSON і порівнюються offline.
- Виклики C ABI Pytyliki потребують явного ввімкнення та вибору довіреної ABI-сумісної бібліотеки стороною-викликом.
- Обмін із VentuSample використовує manifest: Reaper читає оголошені метадані й не змінює WAV-файли.
- Федерація OCTA-8 фіксує peer-контракти; вона не створює центрального середовища виконання й не надає привілеїв.

Ефекти файлової системи, процесів, мережі, годинника, shell і native-бібліотек мають залишатися явними або opt-in. Native FFI виконує код усередині процесу й повинен завантажувати лише довірені бібліотеки.

## Документація

- [Можливості](docs/FEATURES.md) · [Архітектура](docs/ARCHITECTURE.md)
- [Нативний компілятор](docs/NATIVE_COMPILER.md) · [Hardware Language](docs/HARDWARE_LANGUAGE.md)
- [Ліміти runtime](docs/RUNTIME_PLATFORM.md) · [Бібліотека Kora](docs/KORA.md)
- [Studio та IDE](docs/REAPER_IDE.md) · [Фабрика Jora](docs/JORA_APPLICATION_FACTORY.md)
- [План реалізації](docs/IMPLEMENTATION_ROADMAP.md) · [Індекс документації](docs/README.md)
- [NOO TAH JavaScript boundary](docs/NOO_TAH.md)
- [Shared ecosystem standards](https://github.com/Ivan-VHS/DAK/blob/main/docs/UNIFIED_DOCUMENTATION_STANDARD.md)

[Внесок у проєкт](CONTRIBUTING.md) · [Безпека](SECURITY.md) · [Apache-2.0](LICENSE)

## Пов'язане математичне дослідження

[Пропозиція Теорії В'юненка K3 v0.4.0](https://github.com/Ivan-VHS/Kaskad/pull/36) документує CRT-розклад поповнення з основою 1000 та єдині нескінченні позиційні послідовності коефіцієнтів. Це зовнішнє математичне посилання: воно не додає синтаксису Reaper, залежності середовища виконання, компілятора, стандартної бібліотеки, ABI або збірки. Докладніше — [у локальній довідці](docs/VYUNENKO_K3_RESEARCH_REFERENCE.md).
