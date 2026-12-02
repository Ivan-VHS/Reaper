
<p align="center"><picture><source media="(prefers-color-scheme: dark)" srcset="assets/readme/hero-banner-dark.svg"><source media="(prefers-color-scheme: light)" srcset="assets/readme/hero-banner-light.svg"><img src="assets/readme/hero-banner-light.svg" alt="Язык системного программирования и среда разработки Reaper" width="880"></picture></p>
<h1 align="center">Reaper — системный язык программирования и среда разработки</h1>
<p align="center"><strong>Flow-first язык с Python reference runtime, CLI, Windows Studio, локальными stdio LSP/DAP и отдельно развиваемой частичной веткой native C17.</strong></p>
<p align="center"><a href="https://github.com/Ivan-VHS/Reaper/actions/workflows/ci.yml"><img alt="Python CI" src="https://img.shields.io/github/actions/workflow/status/Ivan-VHS/Reaper/ci.yml?branch=main&style=flat-square&label=Python%20CI"></a> <a href="https://github.com/Ivan-VHS/Reaper/actions/workflows/desktop-build.yml"><img alt="Windows Studio" src="https://img.shields.io/github/actions/workflow/status/Ivan-VHS/Reaper/desktop-build.yml?branch=main&style=flat-square&label=Windows%20Studio"></a> <a href="LICENSE"><img alt="Apache-2.0" src="https://img.shields.io/github/license/Ivan-VHS/Reaper?style=flat-square"></a></p>

[Быстрый старт](#быстрый-старт) · [Revival](#обновление-документации-revival) · [Визуальный обзор](#визуальный-обзор) · [Архитектура](#архитектура) · [Документация](docs/README.md)

> **Граница реализации:** Python runtime — исполняемая reference-реализация совместимости. Native C17 lexer/parser/IR/lowering реализованы частично и не являются полным компилятором или универсальным backend машинного кода. Studio работает только в Windows. LSP/DAP — локальные stdio-сервисы, а не hosted API.

### Фабрика приложений Jora

**Состояние:** доступны эталонная среда Python, CLI/REPL, основа Windows Studio, службы LSP/DAP через stdio и частичная нативная ветка C17. Паритет нативного компилятора и привилегированные аппаратные службы ещё не завершены.

## Состав

- Исходный язык Reaper, lexer/parser, эталонная среда и диагностика.
- CLI, REPL, основа Windows Studio, службы LSP и DAP.
- Экспериментальная реализация на C17; она пока не равна по возможностям эталонной среде.
- Версионированные нативные контракты системного runtime для операций 111–130 с проверками границ и адаптерами для привилегированных эффектов.
- NOO TAH передаёт выполнение JavaScript официальному Node.js.
- Генерация каркасов Jora и композиция возможностей; пакеты каталога пока являются спецификациями, а не устанавливаемыми редакторами.
- Восемь нативных модулей Reaper: планирование зависимостей, callbacks, слои параметров, алиасы МОСТ, версионированное состояние, конечные автоматы и преобразование кода.
- Начальный срез фундаментального runtime ДОМ на Reaper: контракты подсистем, бюджеты, жизненный цикл, манифесты и единая композиция runtime; нативный паритет пока не заявляется.

Документы: [Фреймворки](docs/FRAMEWORKS_V1.md) · [ДОМ Foundation](docs/DOM_FOUNDATION_IMPLEMENTATION.md) · [Портфель фреймворков](docs/FRAMEWORK_PORTFOLIO_EXPANSION.md) · [Возможности](docs/FEATURES.md) · [Архитектура](docs/ARCHITECTURE.md) · [Hardware Language](docs/HARDWARE_LANGUAGE.md) · [Фабрика Jora](docs/JORA_APPLICATION_FACTORY.md) · [Studio](docs/REAPER_IDE.md) · [NOO TAH](docs/NOO_TAH.md).

## Быстрый старт

**Требования:** Python 3.10+, Git. Для Studio нужен Tkinter. CMake 3.16+ и компилятор C17 нужны только для частичной native-ветки. Node.js необязателен для NOO TAH.

~~~sh
git clone https://github.com/Ivan-VHS/Reaper.git
cd Reaper
python -m venv .venv
# Windows PowerShell: .venv\Scripts\Activate.ps1
# Linux/macOS: source .venv/bin/activate
python -m pip install --upgrade pip
python -m pip install -e .
python -m reaper --check examples/flow.rpr
python -m reaper examples/flow.rpr
python -m reaper examples/frameworks_smoke.rpr
python -m reaper examples/dom_foundation_smoke.rpr
```

Запуск Windows Studio:

~~~sh
python reaper_desktop.py
~~~

Тесты:

~~~sh
python -m unittest discover -s tests -v
~~~

## Обновление документации Revival

| Было | Стало |
|---|---|
| Один статичный баннер | Парные SVG-баннеры для светлой и тёмной тем |
| Сложно отличить Python runtime от native compiler | Явно разделены Python reference и частичный native C17 |
| Скриншот Studio смешан со схемой данных | Реальный снимок Windows Studio и отдельно обозначенная схема |
| Обобщённые описания функций | Конкретные ограничения сервисов, платформ и language tooling |
| Длинная навигация | Тематические хабы, карта документации и стандарт публикации |

- [План реализации](docs/IMPLEMENTATION_ROADMAP.md)
- [Библиотека Kora](docs/KORA.md)
- [Индекс документации](docs/README.md)
- [Общие стандарты экосистемы](https://github.com/Ivan-VHS/DuckOS/blob/main/docs/SHARED_STANDARDS.md)
- [Лестница эволюции проекта](docs/PROJECT_LADDER.md) · [Текущий уровень](.github/project-ladder.v1.json)

[Вклад в проект](CONTRIBUTING.md) · [Безопасность](SECURITY.md) · [Apache-2.0](LICENSE)
