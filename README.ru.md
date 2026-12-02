# Reaper — язык программирования с композицией потоков

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

**Reaper — expression-oriented язык с читаемым синтаксисом и явным потоком данных.** Оператор `::` передаёт значение следующей операции. В репозитории находятся эталонный интерпретатор Python, разрабатываемая нативная реализация C17 и первый компонент self-hosting, написанный на самом Reaper.

## Пример

```reaper
craft double(value) {
    yield value * 2
}
make numbers := [1, 2, 3, 4]
make answer := numbers :: map(double) :: sum()
emit "answer = " ++ text(answer)
```

## Каталог из 666 символических токенов

Reaper включает канонический словарь из 666 уникальных трёхсимвольных лексем без цифр на алфавите `: ; [ { ] } + = _ - *`. Python- и C-лексеры распознают зарезервированные коды; посмотреть их можно командами `reaper --catalog`, `--catalog-group memory` и `reaper --catalog-token ':::'`. Зарезервированные записи пока не являются исполняемыми операциями. См. [каталог токенов](docs/TOKEN_CATALOG.md).

## Что реализовано

- **Эталонная среда Python:** Python 3.10+, tree-walking интерпретатор, lexer, parser, runtime, CLI и тесты на стандартной библиотеке.
- **Ядро языка:** Unicode-идентификаторы, комментарии, строки, функции и closures, рекурсия, неизменяемый `make`, изменяемый `vary` с явным `change`, условия, циклы и композиция потоков.
- **Встроенные операции и диагностика:** конвейеры :: , map/filter/fold/reduce, стабильная сортировка по ключу, chunk/take/drop/flatten/unique, UTF-8-операции над строками, явные преобразования, диагностика с координатами и лимиты исполнения.
- **Метрическая библиотека:** нормы L1/L2/L∞, нормализация, евклидовы/манхэттенские/чебышёвские расстояния, косинусное сходство, угол, проекция и центроид, а также квадратичные формы и неевклидовы модели.
- **CLI:** --lint, постоянный построчный --repl, структурированный --json, --profile, выбор --engine vm, граф модулей --module-graph и отдельное разрешение --allow-native-ffi.
- **Модули .rpr:** import/export, изолированные пространства модулей, кэш экспортов, транзитивный граф зависимостей и диагностика циклов.
- **Память и ресурсы reference runtime:** учёт heap-аллокаций вложенных контейнеров, mark/sweep roots, LIFO-регионы, лимит памяти, файловые handles и гарантированное закрытие при завершении запуска.
- **C ABI / Pytyliki:** opt-in ctypes FFI с проверяемыми сигнатурами и типизированный адаптер публичного pl_* API Pytyliki.
- **Canonical IR / VM:** Python bytecode VM поверх Canonical IR; tree-walk остаётся стандартным движком.
- **Reaper Studio debugger:** breakpoints (F9), stepping, Continue/Stop, инспектор переменных и стек вызовов.
- **Нативное направление C17:** lexer, expression parser и AST с управлением памятью, проверенный integer Canonical IR, контролируемое свёртывание констант, ограниченный AST-to-IR lowering, начальный CLI и C-тесты.
- **Self-hosting, этап 0 + частичный этап 1:** `selfhost/lexer.rpr` реализует токенизацию, а `selfhost/parser.rpr` — Pratt-парсер выражений на самом Reaper. Он учитывает реальный оператор потока `::`, приоритеты, правоассоциативное `**`, списки, вызовы функций и индексацию. Оба модуля проверяются bootstrap-assertions, Python unit-тестами и CTest. У lexer пока есть ограничение ASCII-идентификаторов; parser ещё не покрывает объявления, блоки и грамматику операторов и не заменяет эталонный frontend. См. [план bootstrap](docs/SELF_HOSTING_BOOTSTRAP.md).
- **МОСТ:** точные русские псевдонимы ключевых слов REAPER 0.1. Используются тот же parser, AST, операции, runtime и CLI; Python-эталон исполняет базовое русское подмножество, а C17-лексер предоставляет каноническое написание токенов REAPER. Отдельных грамматики, морфологии, resolver, системы типов или runtime МОСТ нет. [Спецификация псевдонимов](docs/MOST_LANGUAGE_SPEC.md) · [66 правил русской записи](docs/MOST_RUSSIAN_66_RULES.md).

Реализация C пока не является полноценным интерпретатором. Полные declarations/blocks, проверка типов, анализ ownership, генерация native code и WASM REAPER ещё не реализованы. МОСТ не создаёт параллельных этапов для этих функций. Python остаётся эталоном совместимости до подтверждения паритета runtime и CLI.

## Скриншоты

Сейчас это проект языка и runtime, а не графическое приложение. В репозитории нет проверенного скриншота работающего терминала; иллюстративная терминальная графика удалена, чтобы не выдавать её за реальный захват. Фактический вывод можно получить запуском примеров ниже.

## Запуск интерпретатора Python

Требуется Python 3.10 или новее. Сторонние runtime-зависимости отсутствуют.

```bash
git clone https://github.com/Ivan-VHS/Reaper.git
cd Reaper
python -m reaper examples/hello.rpr
python -m reaper examples/flow.rpr
python -m reaper --check examples/flow.rpr
python -m reaper --repl
python -m reaper --json --profile examples/flow.rpr
python -m reaper polyglot init --target-language Spanish --code es --support-language Russian
python -m reaper polyglot plan
python -m reaper polyglot status
python -m unittest discover -s tests -v
```

Установка CLI в editable-режиме:

Ветка интеграции собирает совместимые изменения из открытой истории разработки:

## Сборка нативного ядра C17

Требуются CMake и компилятор с поддержкой C17.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/reaper-c --tokens examples/hello.rpr
./build/reaper-c --evolution-status
```

Нативный executable сейчас предоставляет реализованные bring-up и аналитические сценарии; он не является полноценной заменой интерпретатора Python.

## Новая runtime-платформа

Контракты и примеры: [RUNTIME_PLATFORM.md](docs/RUNTIME_PLATFORM.md).

```sh
python -m reaper --engine vm examples/flow.rpr
python -m reaper --module-graph examples/modules/main.rpr
python -m reaper --heap-bytes 67108864 --open-resources 64 examples/flow.rpr
python -m reaper --allow-native-ffi path/to/ffi_program.rpr
```

Модульный пример: [examples/modules](examples/modules/).

Важно: managed heap — это учёт и сборка достижимости поверх Python allocator с оценкой sys.getsizeof, а не самостоятельный физический allocator. Bytecode VM пока работает в Python reference runtime. Нативное C17 ядро не заявляется как VM с полным паритетом. C ABI работает в процессе и загружает только доверенные библиотеки; ctypes не гарантирует переносимый физический dlclose.

## Нативное desktop-приложение

**Reaper Studio** — desktop-среда Windows x64 поверх существующего Python reference runtime: редактирование файлов `.rpr`, открытие и сохранение исходников, синтаксическая проверка, запуск программ и просмотр вывода/ошибок. Разработка ядра C17 продолжается отдельно; полного паритета C runtime пока нет.

- [Релизы Windows x64](https://github.com/Ivan-VHS/Reaper/releases)
- [Сборка приложения и CI-артефакты](https://github.com/Ivan-VHS/Reaper/actions/workflows/desktop-build.yml)
- [Последние сборки](https://github.com/Ivan-VHS/Reaper/actions/workflows/desktop-build.yml?query=branch%3Amain)

Успешная сборка публикует `Reaper-Studio-windows-x64.zip`; тег `v*` создаёт GitHub Release. Запуск из исходников (Python 3.10+): `python reaper_desktop.py`.

## Полиглот-система погружения

В Python reference package Reaper добавлена локальная подсистема обучения языкам: несколько языковых профилей, офлайн-библиотека текстов и субтитров, контекстные карточки фраз, интервальное повторение, адаптивный ежедневный план, оценка понятности материалов, журнал занятий и экспорт JSON.

```sh
reaper polyglot init English --native Russian --level A0 --minutes 45
reaper polyglot content add lesson.srt --kind dialogue --level A1
reaper polyglot phrase add "Could you say that again?" --translation "Не могли бы вы повторить?" --context "Вежливая просьба повторить фразу"
reaper polyglot plan
reaper polyglot review
reaper polyglot report
```

Данные хранятся локально в SQLite.

Профили также хранят письменность, тональность, фонетический фокус и временный мост транслитерации. Карточки поддерживают личные примеры и необязательный частотный ранг от пользователя; отчёт показывает приблизительный этап по накопленным часам практики. Это учебные ориентиры, а не прогноз уровня владения языком. Диапазон 70–90% рассчитывается как приближённая доля токенов из уже повторённых карточек, а не как автоматический тест понимания. Воспроизведение медиа, ASR/TTS, автоматический перевод и AI-оценка произношения пока не реализованы. См. [руководство по полиглот-системе](docs/POLYGLOT_IMMERSION.md).

## Полиглот-система языков программирования

Отдельная подсистема `polyglot-code` превращает освоение языков программирования в инженерную практику: карта семантических концепций, модели исполнения и памяти, сопоставление с уже известными языками, ката, база идиом, журнал ошибок, адаптивный план и экспорт прогресса. Она не подменяет и не изменяет команду `polyglot` для естественных языков.

```sh
reaper polyglot-code init Rust --known C,C++ --level working --minutes 60
reaper polyglot-code concept list
reaper polyglot-code compare memory --known-language C++ --known-model "References and RAII" --target-model "Ownership and borrowing"
reaper polyglot-code kata list
reaper polyglot-code plan
reaper polyglot-code diagnose
reaper polyglot-code report
```

Данные хранятся в отдельной локальной базе SQLite. Поиск тулчейнов проверяет только PATH: компиляторы не устанавливаются, пользовательский код не запускается, а выполнение ката и оценка прогресса отмечаются самим разработчиком. См. [руководство по поглощению языков программирования](docs/POLYGLOT_CODE.md).

## Поглощение внешних языков и эволюция Reaper

OmniCore добавляет локальный ограниченный контур анализа внешних кодовых баз. Он обнаруживает исходники, грамматики, манифесты сборки и JSONL-трассы, нормализует распознанную структуру в UAST, извлекает признаки языковых возможностей и формирует детерминированные проверяемые предложения `lang-evo-*` с происхождением. Для Python используется стандартный AST; при наличии уже установленного Tree-sitter применяется соответствующая грамматика; для остальных языков пока используется консервативный структурный анализатор.

```sh
reaper absorb ./external-project
reaper absorb ./external-project --mode co-design
reaper absorb ./external-project --json --include-uast --output ./omnicore-report.json
reaper absorb ./external-project --proposal-dir ./.reaper/evolution/proposals --memory ./.reaper/evolution/memory.json
```

В M1 все режимы остаются аналитическими: чужой код не запускается, компиляторы и package managers не вызываются, сеть не используется, исходники и ядро Reaper не изменяются. Полные парсеры, типизация, CFG/ownership/effects, изолированное воспроизведение runtime, дифференциальная проверка, генерация кода и нативное внедрение в C17 остаются отдельными этапами с критериями приёмки. См. [документацию OmniCore](docs/OMNICORE_LANGUAGE_EVOLUTION.md).

## Дизайн и границы безопасности

Программа проходит токенизацию, парсинг в AST и выполняется ограниченным интерпретатором. Консольные эффекты явные: `emit`, `say`, `ask`. Обычные выражения не получают скрытый доступ к файловой системе, сети, часам, процессам, shell или оборудованию.

Стандартные лимиты включают 1 000 000 шагов, 256 вложенных вызовов, 100 000 элементов коллекции и 1 000 000 символов конкатенации. Это ограничения ресурсов, **а не sandbox безопасности**. Не считайте запуск недоверенного кода изолированным от хост-системы.

## Self-hosting frontend: подтверждённая частичная реализация

Reaper уже выполняет часть логики frontend на собственном языке, но **пока не является self-hosting-компилятором**.

- **Stage 0 — lexer:** selfhost/lexer.rpr сканирует поддерживаемое ASCII-ориентированное подмножество токенов и формирует записи с координатами исходника. Совместимость Unicode-идентификаторов с Python lexer ещё не завершена.
- **Stage 1 — Pratt expression parser:** selfhost/parser.rpr разбирает литералы, имена, унарные и сгруппированные выражения, списки, вызовы функций, индексацию и инфиксные операторы. Таблица приоритетов включает потоковый оператор :: и правоассоциативное возведение в степень (**).
- **Эталон:** Python parser и AST остаются oracle совместимости. Reaper-парсер возвращает промежуточное представление в виде массивов; грамматика объявлений и операторов, а также совместимость с каноническим AST пока не реализованы.

Запуск профильных bootstrap-тестов:

~~~bash
python -m unittest discover -s tests -p 'test_self_hosting.py' -v
~~~

См. [контракт этапов self-hosting](docs/SELF_HOSTING_BOOTSTRAP.md), [парсер на Reaper](selfhost/parser.rpr) и [lexer на Reaper](selfhost/lexer.rpr). Этап считается реализованным только в пределах, подтверждённых тестами; одного наличия файла недостаточно.

## Документация

- [Справочник языка](LANGUAGE.md)
- [Runtime platform: modules, heap, FFI, VM и debugger](docs/RUNTIME_PLATFORM.md)
- [Полиглот-система погружения](docs/POLYGLOT_IMMERSION.md)
- [Реализованные расширения runtime и CLI (20.11.2026)](docs/IMPLEMENTATION_UPDATE_2026-11-20.md)
- [Объединённая архитектура REAPER/MOST](docs/REAPER_UNIFIED_ARCHITECTURE.md)
- [48 инженерных требований и план приёмки](docs/ENGINEERING_48_ROADMAP.md)
- [План self-hosting bootstrap](docs/SELF_HOSTING_BOOTSTRAP.md)
- [Архитектура](docs/ARCHITECTURE.md)
- [Спецификация MOST](docs/MOST_LANGUAGE_SPEC.md)
- [МОСТ: 66 правил русского языка программирования](docs/MOST_RUSSIAN_66_RULES.md)
- [План миграции на C](docs/C_MIGRATION.md)
- [Примеры](examples/) · [Тесты](tests/)

## CI и лицензия

GitHub Actions тестирует Python 3.10, 3.11 и 3.12, запускает unit-тесты (включая Reaper-written bootstrap lexer и частичный Pratt parser), проверяет пример и выполняет flow-пример. У нативного ядра C есть отдельное покрытие CMake/CTest.

[Apache License 2.0](LICENSE).

> 千里之行，始于足下。 — Путь в тысячу ли начинается с первого шага.


## Execution audit trail

The optional audit mode writes a local hash-chained journal of source fingerprints and run lifecycle events without copying program output. Enable it with --audit-log PATH and verify it with --verify-audit-log PATH. The chain detects record edits but is not a digital signature or remote attestation; see docs/EXECUTION_AUDIT.md. 

## Обновление нативного оптимизатора C17

Проверяемый Canonical IR теперь включает операции целочисленных ADD, SUB, MUL и DIV для типа i64. Оптимизатор сворачивает их, только когда оба операнда являются проверенными константами. Переполнение сложения, вычитания и умножения, деление на ноль и случай INT64_MIN / -1 отклоняются с диагностикой вместо неопределённого поведения.

Нативный IR поддерживает сложение, вычитание, умножение и деление i64. Свёртывание выполняется только для двух констант; переполнение signed i64, деление на ноль и INT64_MIN / -1 возвращают диагностику. Fixed-point pipeline остаётся ограниченным бюджетом 1–64 итерации с проверкой IR до и после каждого прохода. Это гарантия уровня IR, а не заявление о полном паритете C-фронтенда или runtime.


## Экосистема проектов

Этот репозиторий входит в федерацию трёх самостоятельных проектов. Reaper отвечает за язык, среду выполнения и оркестрацию; OPlague — за инвентаризацию устройств Windows и анализ пакетов драйверов без изменений; Pytyliki — за ядро процессорных, memory- и математических операций на C11. See the [Матрица взаимосвязей 3 × 3](https://github.com/Ivan-VHS/Reaper/blob/main/docs/PROJECT_FEDERATION_MATRIX.md) for the 3 × 3 cross-product, implemented interfaces, data directions and safety boundaries.

- [Reaper — язык, среда выполнения и оркестрация](https://github.com/Ivan-VHS/Reaper/blob/main/README.ru.md) · [integration contract](https://github.com/Ivan-VHS/Reaper/blob/main/docs/FEDERATED_INTEGRATION.md)
- [OPlague — инвентаризация устройств Windows и анализ пакетов драйверов без изменений](https://github.com/Ivan-VHS/OPlague/blob/main/README.ru.md) · [integration contract](https://github.com/Ivan-VHS/OPlague/blob/main/docs/FEDERATED_INTEGRATION.md)
- [Pytyliki — ядро процессорных, memory- и математических операций на C11](https://github.com/Ivan-VHS/Pytyliki/blob/main/README.ru.md) · [integration contract](https://github.com/Ivan-VHS/Pytyliki/blob/main/docs/FEDERATED_INTEGRATION.md)
