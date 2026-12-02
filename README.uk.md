
<p align="center"><picture><source media="(prefers-color-scheme: dark)" srcset="assets/readme/hero-banner-dark.svg"><source media="(prefers-color-scheme: light)" srcset="assets/readme/hero-banner-light.svg"><img src="assets/readme/hero-banner-light.svg" alt="Мова системного програмування та середовище розробки Reaper" width="880"></picture></p>
<h1 align="center">Reaper — системна мова програмування та середовище розробки</h1>
<p align="center"><strong>Flow-first мова з Python reference runtime, CLI, Windows Studio, локальними stdio LSP/DAP і окремою частковою native C17 гілкою.</strong></p>
<p align="center"><a href="https://github.com/Ivan-VHS/Reaper/actions/workflows/ci.yml"><img alt="Python CI" src="https://img.shields.io/github/actions/workflow/status/Ivan-VHS/Reaper/ci.yml?branch=main&style=flat-square&label=Python%20CI"></a> <a href="https://github.com/Ivan-VHS/Reaper/actions/workflows/desktop-build.yml"><img alt="Windows Studio" src="https://img.shields.io/github/actions/workflow/status/Ivan-VHS/Reaper/desktop-build.yml?branch=main&style=flat-square&label=Windows%20Studio"></a> <a href="LICENSE"><img alt="Apache-2.0" src="https://img.shields.io/github/license/Ivan-VHS/Reaper?style=flat-square"></a></p>

[Швидкий старт](#швидкий-старт) · [Revival](#оновлення-документації-revival) · [Візуальний огляд](#візуальний-огляд) · [Архітектура](#архітектура) · [Документація](docs/README.md)

> **Межа реалізації:** Python runtime є виконуваною reference-реалізацією сумісності. Native C17 lexer/parser/IR/lowering реалізовані частково й не є повним компілятором або універсальним backend машинного коду. Studio працює лише у Windows. LSP/DAP — локальні stdio-сервіси, не hosted API.

### Фабрика застосунків Jora

**Стан:** доступні еталонне середовище Python, CLI/REPL, основа Windows Studio, служби LSP/DAP через stdio та часткова нативна гілка C17. Паритет нативного компілятора й привілейовані апаратні служби ще не завершені.

## Склад

- Мова Reaper, lexer/parser, еталонне середовище та діагностика.
- CLI, REPL, основа Windows Studio, служби LSP і DAP.
- Експериментальна реалізація на C17; вона ще не має повного паритету з еталонним середовищем.
- Версійовані нативні контракти системного runtime для операцій 111–130 із перевірками меж і адаптерами для привілейованих ефектів.
- NOO TAH делегує виконання JavaScript офіційному Node.js.
- Генерація каркасів Jora та композиція можливостей; пакети каталогу поки є специфікаціями, а не встановлюваними редакторами.
- RAAEF — окрема гілка розробки типізованих естетичних профілів, HIR/MIR/LIR і планування еволюції архітектури, дизайну та коду; виконання й інтеграція із загальним native backend ще потребують перевірки.
- Єдиний [каталог фреймворків](frameworks/README.md) показує відомі сімейства та статус їхніх PR; відкриті PR не вважаються частиною main.

Документи: [Естетика та еволюція архітектури](docs/AESTHETIC_EVOLUTION.md) · [Каталог фреймворків](frameworks/README.md) · [Можливості](docs/FEATURES.md) · [Архітектура](docs/ARCHITECTURE.md) · [Hardware Language](docs/HARDWARE_LANGUAGE.md) · [Фабрика Jora](docs/JORA_APPLICATION_FACTORY.md) · [Studio](docs/REAPER_IDE.md) · [NOO TAH](docs/NOO_TAH.md).

## Швидкий старт

**Вимоги:** Python 3.10+, Git. Для Studio потрібен Tkinter. CMake 3.16+ і компілятор C17 потрібні лише для часткової native-гілки. Node.js для NOO TAH необов’язковий.

    python -m venv .venv
    python -m pip install -e .
    python -m reaper --check examples/flow.rpr
    python -m reaper examples/flow.rpr

Запуск Windows Studio:

    python reaper_desktop.py
    python -m reaper --repl

Тестування:

    python -m unittest discover -s tests -v

## Оновлення документації Revival

| Було | Стало |
|---|---|
| Один статичний банер | Парні SVG-банери для світлої й темної тем |
| Python runtime і native compiler було легко змішати | Чітко розділено Python reference і частковий native C17 |
| Знімок Studio змішувався зі схемою даних | Реальний знімок Windows Studio та окремо позначена схема |
| Загальні описи можливостей | Конкретні обмеження сервісів, платформ і language tooling |
| Довга навігація | Тематичні хаби, карта документації та стандарт публікації |

- [План реалізації](docs/IMPLEMENTATION_ROADMAP.md)
- [Бібліотека Kora](docs/KORA.md)
- [Індекс документації](docs/README.md)
- [Спільні стандарти екосистеми](https://github.com/Ivan-VHS/DAK/blob/main/docs/SHARED_STANDARDS.md)

[Внесок у проєкт](CONTRIBUTING.md) · [Безпека](SECURITY.md) · [Apache-2.0](LICENSE)
