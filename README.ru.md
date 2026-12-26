# Reaper

<p align="center"><strong>Язык системного программирования общего назначения и инструментарий разработчика.</strong></p>
<p align="center">[English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)</p>

<p align="center"><img src="assets/screenshots/reaper-studio.png" alt="Превью настольной среды Reaper Studio" width="100%"></p>

## О проекте

Reaper — язык и набор инструментов для читаемого системного и прикладного кода. Репозиторий объединяет фронтенд языка, reference runtime, разработку компилятора и toolchain, диагностику, тесты и Reaper Studio.

## Возможности

- Явный синтаксис языка и типизированные структуры программ.
- Диагностика и conformance-тесты поведения языка.
- Командные сценарии и настольная среда Studio.
- Общие контракты и интеграции в экосистеме Ivan-VHS.

## Быстрый старт

Установи пакет из исходников и проверь пример:

~~~sh
python -m pip install -e .
python -m reaper --check examples/flow.rpr
~~~

## Статус

Зрелость компилятора, runtime, самохостинга и настольных пакетов учитывается раздельно. Перед использованием возможностей и загрузкой бинарных сборок проверь документацию по функциям и раздел Releases.

## Единая карта рабочего пространства

Reaper Loom собирает несколько проектов и их `.rpr`-модули в один проверяемый граф с импортами, точками входа, статусами и SHA-256. Он формирует автономную HTML-панель и JSON-отчёт без исполнения исходного кода:

~~~sh
python -m reaper loom build examples/loom-workspace/reaper.loom.json
~~~

**Подробнее:** [Контракт Reaper Loom](docs/REAPER_LOOM_V1.md) · [Обзор языка](LANGUAGE.md) · [Архитектура](ARCHITECTURE.md) · [Начало работы](GETTING_STARTED.md) · [Релизы](https://github.com/Ivan-VHS/Reaper/releases) · [Лицензия](LICENSE)
