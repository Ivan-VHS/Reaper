<!-- Reaper README · Українська · project maintainer: Ivan-VHS -->
<div align="center">
<img src="assets/reaper-hero.svg" alt="Головна графіка мови та інструментів Reaper" width="100%" />
<img src="assets/reaper-architecture.svg" alt="Архітектура Reaper від вихідного коду до виконання" width="49%" />
<img src="assets/screenshots/reaper-studio.png" alt="Знімок настільного середовища Reaper Studio" width="49%" />

# Reaper — мова програмування з потоком виконання

**Єдине семантичне ядро. Типізований FlowIR. Перевірюване зниження. Передбачуване виконання.**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<img src="https://img.shields.io/badge/Language-.rpr-161616?style=for-the-badge" alt="Reaper .rpr language" />
<img src="https://img.shields.io/badge/Pipeline-typed_FlowIR-f0c94a?style=for-the-badge" alt="Typed FlowIR" />
<img src="https://img.shields.io/badge/Tooling-CLI%20%7C%20Studio-161616?style=for-the-badge" alt="CLI and Studio tooling" />
<img src="https://img.shields.io/badge/README-4_languages-f0c94a?style=for-the-badge" alt="Four languages" />
</div>

## Про проєкт

Reaper — мова програмування та набір інструментів із пріоритетом потоку виконання для вихідних файлів `.rpr`. В основі — поетапний конвеєр: вихідний текст, типізоване проміжне представлення, перевірюване зниження та артефакт виконання. Репозиторій також містить інструменти мови, нативні компоненти, робочі середовища розробника й явні контракти інтеграцій.

## Основні можливості

- Лексер, парсер, профілі синтаксису та структуроване середовище виконання програм `.rpr`.
- Типізований FlowIR і поетапний конвеєр «вихідний код → перевірка → зниження → артефакт».
- Reaper bytecode VM для перевіреної підмножини; колишній compatibility host залишається тимчасовим шляхом.
- Статична діагностика, REPL, JSON-вивід, ліміти виконання та необов’язкові хеш-ланцюги аудиту.
- Модулі з явними імпортами, ізольованими областями видимості, кешованими експортами та діагностикою циклів залежностей.
- Середовища розробника: Clo Reaper Studio, багатодокументний RPR File Editor, інструменти NEKO й утиліти фреймворку SPIT.

## Шлях компіляції та виконання

``.rpr вихідний код` → лексер / парсер → типізований FlowIR → перевірка → верифіковане зниження → VM або цільовий артефакт`

## Технології

| Area | Details |
|---|---|
| Вихідна мова | `.rpr` |
| Середовище виконання й інструменти | Reaper (.rpr); обмежений нативний backend C17 |
| Нативні компоненти | C17 / CMake |
| Інструменти розробника | CLI, REPL, Studio та редактори |
| Модель інтеграції | Версійовані контракти й окремо налаштовувані адаптери |

## Швидкий старт

**Запустити REPL**

```bash
reaper --version
python -m reaper --repl
```

**Перевірити вихідний код без виконання**

```bash
python -m reaper --check path/to/program.rpr
```

**Запустити файл**

```bash
python -m reaper path/to/program.rpr
```

Optional native targets:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

## Мапа проєкту

- [Language runtime and tooling](reaper/)
- [Applications and developer workbenches](applications/)
- [Integrations and adapters](integrations/)
- [Tests and conformance checks](tests/)
- [Native source and build configuration](CMakeLists.txt)

## Інженерні межі

Reaper (`.rpr`) є канонічною мовою та джерелом семантики. Нативний backend C17 поки підтримує лише перевірену підмножину; широкий compatibility host і self-host bootstrap залишаються перехідними компонентами. Python-сумісні поверхні не є цільовою архітектурою та вилучаються лише після parity-перевірок і CI без Python. Наявність нативних цілей не означає, що кожна програма `.rpr` вже компілюється в самостійний виконуваний файл.

## Документація

- [Посібник з мови](LANGUAGE.md)
- [Початок роботи](GETTING_STARTED.md)
- [Архітектура](ARCHITECTURE.md)
- [Контракт Flow-First конвеєра](PRODUCT_CORE_V1.md)
- [Інтерактивний атлас модулів](PROJECT_ATLAS.md)
- [Фреймворк SPIT](docs/SPIT_V1.md)
- [Локальний процес ImageForge](docs/IMAGEFORGE_V1.md)

- [Licensing and collaboration](LICENSING_AND_COLLABORATION.md)
- [Release history](https://github.com/Ivan-VHS/Reaper/releases)

## Керівник проєкту

[ Ivan-VHS ](https://github.com/Ivan-VHS) · [Ліцензія](LICENSE)


## Архітектура Reaper-first

Reaper (`.rpr`) — канонічна мова прикладної логіки, предметних правил, оркестрації, тестів і власних інструментів. Нативний код зберігається для ABI, системних інтерфейсів та обмежених runtime-цілей. Перехід виконується за поведінкою й conformance-тестами; старі реалізації не видаляються до підтвердження еквівалентності. Див. [архітектуру Reaper-first](docs/REAPER_FIRST_ARCHITECTURE_V1.md).
