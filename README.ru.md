<!-- Reaper README · Русский · project maintainer: Ivan-VHS -->
<!-- Reaper / editorial README identity 2027 -->
<div align="center">
<img src="docs/brand/readme-cover-2027.svg" alt="Reaper editorial identity cover" width="100%" />
<h1>Reaper — язык программирования с потоком выполнения</h1>
<p><strong>Единое семантическое ядро. Типизированный FlowIR. Проверяемое понижение. Предсказуемое выполнение.</strong></p>
<p><a href="README.md">English</a> · <a href="README.uk.md">Українська</a> · <a href="README.ru.md">Русский</a> · <a href="README.zh-CN.md">简体中文</a></p>
</div>

## О проекте

Reaper — язык программирования и набор инструментов с приоритетом потока выполнения для исходных файлов `.rpr`. В основе — поэтапный конвейер: исходный текст, типизированное промежуточное представление, проверяемое понижение и артефакт выполнения. В репозитории также находятся инструменты языка, нативные компоненты, рабочие среды разработчика и явные контракты интеграций.

## Основные возможности

- Лексер, парсер, профили синтаксиса и структурированная среда выполнения программ `.rpr`.
- Типизированный FlowIR и поэтапный конвейер «исходник → проверка → понижение → артефакт».
- Reaper bytecode VM для проверенного подмножества; прежний compatibility host остаётся временным путём.
- Статическая диагностика, REPL, JSON-вывод, лимиты выполнения и необязательные хеш-цепочки аудита.
- Модули с явными импортами, изолированными областями видимости, кэшированными экспортами и диагностикой циклов зависимостей.
- Среды разработчика: Clo Reaper Studio, многодокументный RPR File Editor, инструменты NEKO и утилиты фреймворка SPIT.

## Путь компиляции и выполнения

``.rpr исходник` → лексер / парсер → типизированный FlowIR → проверка → верифицируемое понижение → VM или целевой артефакт`

## Технологии

| Area | Details |
|---|---|
| Исходный язык | `.rpr` |
| Среда выполнения и инструменты | Reaper (.rpr); ограниченный нативный backend C17 |
| Нативные компоненты | C17 / CMake |
| Инструменты разработчика | CLI, REPL, Studio и редакторы |
| Модель интеграции | Версионированные контракты и отдельно настраиваемые адаптеры |

## Быстрый старт

**Запустить REPL**

```bash
reaper --version
reaper --repl
```

**Проверить исходник без выполнения**

```bash
reaper --check path/to/program.rpr
```

**Запустить файл**

```bash
reaper path/to/program.rpr
```

Optional native targets:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

## Карта проекта

- [Language runtime and tooling](reaper/)
- [Applications and developer workbenches](applications/)
- [Integrations and adapters](integrations/)
- [Tests and conformance checks](tests/)
- [Native source and build configuration](CMakeLists.txt)

## Инженерные границы

Reaper (`.rpr`) является каноническим языком и источником семантики. Нативный backend C17 пока поддерживает только проверенное подмножество; широкий compatibility host и self-host bootstrap остаются переходными компонентами. Python-совместимые поверхности не являются целевой архитектурой и удаляются только после parity-проверок и CI без Python. Наличие нативных целей не означает, что каждая программа `.rpr` уже компилируется в самостоятельный исполняемый файл.

## Документация

- [Руководство по языку](LANGUAGE.md)
- [Начало работы](GETTING_STARTED.md)
- [Архитектура](ARCHITECTURE.md)
- [Контракт Flow-First конвейера](PRODUCT_CORE_V1.md)
- [Интерактивный атлас модулей](PROJECT_ATLAS.md)
- [Фреймворк SPIT](docs/SPIT_V1.md)
- [Локальный процесс ImageForge](docs/IMAGEFORGE_V1.md)

- [Licensing and collaboration](LICENSING_AND_COLLABORATION.md)
- [Release history](https://github.com/Ivan-VHS/Reaper/releases)

## Ведущий проекта

[ Ivan-VHS ](https://github.com/Ivan-VHS) · [Лицензия](LICENSE)

## Архитектура Reaper-first

Reaper (`.rpr`) — канонический язык прикладной логики, предметных правил, оркестрации, тестов и собственных инструментов. Нативный код сохраняется для ABI, системных интерфейсов и ограниченных runtime-целей. Переход выполняется по поведению и conformance-тестам; старые реализации не удаляются до подтверждения эквивалентности. См. [архитектуру Reaper-first](docs/REAPER_FIRST_ARCHITECTURE_V1.md).

## Визуальная айдентика и доказательства

Обложка — редакционный бренд-материал, а не снимок продукта. Ранее добавленный `assets/screenshots/reaper-studio.png` показывает рабочий стол Windows с логами runner, а не Reaper Studio, поэтому он намеренно исключён из визуальной презентации. Настоящий снимок должен быть сделан из конкретной сборки и связан с её коммитом, платформой и условиями захвата.

---

> 以简驭繁，以法成形。
