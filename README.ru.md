# Reaper: потоково-ориентированный язык программирования

<!-- README_LANGUAGE_SWITCHER -->
**Языки:** [English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)
<!-- /README_LANGUAGE_SWITCHER -->
> Карта проектов: [единый каталог проектов Ivan-VHS](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_INDEX.md).

[English](README.md) · [Українська](README.uk.md) · **Русский** · [简体中文](README.zh-CN.md)

![Скриншот настольного приложения Reaper Studio](assets/screenshots/reaper-studio.png)

> Превью интерфейса Reaper Studio; наличие дистрибутива проверяйте отдельно в GitHub Releases.

**IVAN-VHS / IMPERIAL NOIR & GLASS.** Проект входит в инженерный портфель с общей визуальной оболочкой; идентичность языка Reaper, технические границы и фактическая зрелость остаются определяющими. [Стандарт портфельного бренда](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_BRAND_STANDARD_V1.md).

- Явный синтаксис языка и типизированные структуры программ.
- Диагностика и conformance-тесты поведения языка.
- Командные сценарии и настольная среда Studio.
- **Reaper Project Hub:** единая офлайн-панель исходников .rpr, графа импортов, диагностики, пакета и целостности lock-файла.
- Общие контракты и интеграции в экосистеме Ivan-VHS.
- **Reaper Vision:** C#/.NET 10 GUI- и медиадвижок с Avalonia-плеером и NativeAOT-мостом к существующему C17 ABI Reaper; [инструкция по интеграции](integrations/reaper-vision/README.md).

## Быстрый старт

Требуется Python 3.10 или новее. Выполняйте команды из корня репозитория:

~~~sh
python -m pip install -e .
python -m reaper --check examples/flow.rpr
python -m reaper loom examples/flow.rpr
~~~

Проверить файл без его выполнения:

~~~bash
python -m reaper --check path/to/program.rpr
~~~

**Подробнее:** [Reaper Loom](docs/REAPER_LOOM_V1.md) · [Обзор языка](LANGUAGE.md) · [Архитектура](ARCHITECTURE.md) · [Начало работы](GETTING_STARTED.md) · [Релизы](https://github.com/Ivan-VHS/Reaper/releases) · [Лицензия](LICENSE)
