<!-- Reaper README · Українська · top-tier repository identity v1 -->
<div align="center">
<img src="assets/reaper-hero.svg" alt="Reaper language and toolchain hero artwork" width="100%" />
<img src="assets/reaper-architecture.svg" alt="Reaper source-to-runtime architecture diagram" width="49%" />
<img src="assets/screenshots/reaper-studio.png" alt="Reaper Studio desktop screenshot" width="49%" />

# Reaper — мова програмування з потоком виконання

**Єдине семантичне ядро. Типізований FlowIR. Перевірюване зниження. Передбачуване виконання.**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<img src="https://img.shields.io/badge/Language-.rpr-171717?style=for-the-badge" alt="Reaper .rpr language" />
<img src="https://img.shields.io/badge/IR-Typed%20FlowIR-d4af37?style=for-the-badge" alt="Typed FlowIR" />
<img src="https://img.shields.io/badge/Tools-CLI%20%7C%20Studio-171717?style=for-the-badge" alt="CLI and Studio" />
</div>

## Огляд

Reaper — мова програмування та набір інструментів із пріоритетом потоків виконання для вихідного коду `.rpr`. Конвеєр перетворює текст програми на типізоване проміжне подання, перевіряє його та виконує контрольоване зниження до середовища виконання або цільового артефакту. Репозиторій також містить засоби розробки, робочі середовища, адаптери інтеграцій і контракти відповідності.

## Основні можливості

- Лексер, парсер, профілі синтаксису та структуроване середовище виконання для `.rpr`.
- Типізований FlowIR і поетапний конвеєр «код → перевірка → зниження → артефакт».
- Виконання байткоду Reaper та семантичні моделі на `.rpr`; нативний бекенд C17 виконує документовану обмежену підмножину.
- Статична діагностика, REPL, JSON-вивід, ліміти виконання та необов’язкові хеш-зв’язані журнали аудиту.
- Модулі з явними імпортами, ізольованими областями видимості, кешованими експортами та діагностикою циклів залежностей.
- CLI, Clo Reaper Studio, багатодокументний редактор RPR, інструменти NEKO та засоби фреймворку SPIT.

## Модель компіляції та виконання

```text
Код `.rpr` → лексер і парсер → типізований FlowIR → перевірка → контрольоване зниження → VM або цільовий артефакт.
```

## Швидкий старт

Для робочих процесів `.rpr` потрібен CLI/runtime Reaper. Для нативного бекенда потрібні CMake і компілятор із підтримкою C17. Необов’язкові настільні засоби й інтеграції мають окремі вимоги до середовища.

Запустіть REPL і перевірте вихідний код без його виконання:

```bash
reaper --version
reaper --repl
reaper --check path/to/program.rpr
reaper path/to/program.rpr
```

## Нативний бекенд

Необов’язкові нативні цілі:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

## Інженерні межі

Нативний бекенд C17 наразі підтримує лише документовану перевірену підмножину. Загальний сумісний хост і bootstrap самостійного збирання залишаються перехідними компонентами; твердження про нативність або самостійне збирання потребує проходження acceptance-гейтів без Python і доказів паритету. Збирання нативних цілей через CMake не означає, що кожна програма `.rpr` вже є окремим нативним виконуваним файлом.

## Архітектурна відповідальність

Reaper `.rpr` є канонічним джерелом семантики мови, політик застосунків, робочих процесів, перевірок, тестів і власних інструментів розробника. Нативні компоненти залишаються для підтверджених меж платформи, ABI, обладнання, візуалізації, медіа та роботи реального часу.

## Документація

- [Посібник з мови](LANGUAGE.md)
- [Початок роботи](GETTING_STARTED.md)
- [Архітектура](ARCHITECTURE.md)
- [Контракт Flow-First конвеєра](PRODUCT_CORE_V1.md)
- [Інтерактивний атлас модулів](PROJECT_ATLAS.md)
- [Фреймворк SPIT](docs/SPIT_V1.md)
- [Локальний процес ImageForge](docs/IMAGEFORGE_V1.md)
- [Міграція Reaper в екосистемі](docs/REAPER_ECOSYSTEM_MIGRATION_V1.md)
- [Ліцензування та співпраця](LICENSING_AND_COLLABORATION.md)
- [Історія випусків](https://github.com/Ivan-VHS/Reaper/releases)

## Перевірка

Run source checks with `reaper --check`. Native targets use CMake where enabled; conformance expectations are defined by project contracts and tests.

## Участь і ліцензія

Contributions should follow [CONTRIBUTING.md](CONTRIBUTING.md). Licensing terms are in [LICENSING_AND_COLLABORATION.md](LICENSING_AND_COLLABORATION.md).

---

<sub>Maintained by [Ivan-VHS](https://github.com/Ivan-VHS). Status claims are limited to the verified implementation boundaries described above.</sub>
