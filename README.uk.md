# Clo Reaper — платформа мови програмування Reaper

<p align="center"><strong>CLO REAPER / ЯДРО МОВИ / TOOLCHAIN / STUDIO</strong></p>
<p align="center">[English (US)](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)</p>
<p align="center"><sub>SOVEREIGN EDITION 2027 · CLO REAPER</sub></p>

[English](README.md) · **Українська** · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

Clo Reaper — інтегрована платформа, побудована навколо мови програмування Reaper: редактор, компілятор, runtime та інтеграції утворюють єдиний контрактний toolchain.

- Лексер, парсер, профілі синтаксису й структуроване середовище виконання для файлів .rpr.
- Статичний аналіз і діагностика через командний рядок.
- Явні імпорти модулів, ізольовані області видимості, кешовані експорти та діагностика циклів залежностей.
- Canonical IR із можливістю вибору Python bytecode VM; tree-walk interpreter зберігається як шлях сумісності.
- REPL, JSON-вивід, ліміти виконання та необов'язкові hash-chained журнали аудиту.
- Інструменти й інтеграції для редакторів, фреймворків і локальних робочих середовищ.

## Стан реалізації

- **.SPIT:** єдина збірка C# 14 / .NET 10 із головною можливістю **Project Compass & Impact Radar**. Вона будує статичну карту .NET workspace, показує прямий і транзитивний радіус впливу проєктів, виявляє розбіжності NuGet-версій, відсутні посилання та цикли, а потім формує digest-прив'язаний план перевірки. Команди: `spit doctor`, `spit impact`, `spit plan`. Аналіз read-only: код не запускається, файли не змінюються. [Специфікація](docs/SPIT_V1.md).
- **Пакування NuGet:** підготовлено `Reaper.SPIT` (C# бібліотека) та `Reaper.SPIT.Tool` (глобальна команда `spit`). Публікація очікує перевіреного релізу, вільних ідентифікаторів пакетів та секрету `NUGET_API_KEY` у GitHub Actions. [Інструкція релізу](docs/SPIT_NUGET.md).

## 3. 🩸 СПЕЦИФІКАЦІЯ КРИВАВОГО ПАКТУ

## Швидкий старт

Потрібен Python 3.10 або новіший. Виконуйте команди з кореня репозиторію:

~~~bash
python -m reaper --version
python -m reaper --repl
~~~

Перевірити файл без його виконання:

~~~bash
python -m reaper --check path/to/program.rpr
~~~

Запустити програму Reaper:

~~~bash
python -m reaper path/to/program.rpr
~~~

## Нативні компоненти

Репозиторій також містить компоненти на C17 та конфігурацію CMake. Нативні цілі можна зібрати компілятором із підтримкою C17:

~~~bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
~~~

## Платформи

Reference runtime орієнтований на Windows, Linux і macOS. Графічне робоче середовище наразі зосереджене на Windows.

## Документація

- [Посібник із мови](LANGUAGE.md)
- [Початок роботи](GETTING_STARTED.md)
- [Контракт проєкту](docs/UNIFIED_PROJECT_CONTRACT.md)
- [Приклади](examples/README.md)

## Участь і ліцензія

Дивіться [CONTRIBUTING.md](CONTRIBUTING.md), [SECURITY.md](SECURITY.md) та [LICENSE](LICENSE).
