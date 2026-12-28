# Reaper

<p align="center"><strong>Мова системного програмування загального призначення та інструментарій розробника.</strong></p>
<p align="center">[English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)</p>

<p align="center"><img src="assets/screenshots/reaper-studio.png" alt="Прев’ю настільного середовища Reaper Studio" width="100%"></p>

## Про проєкт

Reaper — мова та набір інструментів для читабельного системного й прикладного коду. Репозиторій об’єднує фронтенд мови, reference runtime, розробку компілятора й toolchain, діагностику, тести та Reaper Studio.

## Можливості

- Явний синтаксис мови й типізовані структури програм.
- Діагностика та conformance-тести поведінки мови.
- Командні сценарії та настільне середовище Studio.
- Спільні контракти й інтеграції в екосистемі Ivan-VHS.
- **Reaper Vision:** C#/.NET 10 GUI- та медіарушій з Avalonia-плеєром і NativeAOT-мостом до наявного C17 ABI Reaper; [інструкція з інтеграції](integrations/reaper-vision/README.md).

## Швидкий старт

Встанови пакет із вихідного коду та перевір приклад:

~~~sh
python -m pip install -e .
python -m reaper --check examples/flow.rpr
~~~

## Статус

Зрілість компілятора, runtime, самохостингу й настільних пакетів відстежується окремо. Перед використанням можливостей і завантаженням бінарних збірок перевір документацію функцій і розділ Releases.

**Докладніше:** [Огляд мови](LANGUAGE.md) · [Архітектура](ARCHITECTURE.md) · [Початок роботи](GETTING_STARTED.md) · [Релізи](https://github.com/Ivan-VHS/Reaper/releases) · [Ліцензія](LICENSE)
