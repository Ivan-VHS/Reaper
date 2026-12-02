![Ivan-VHS / Reaper](assets/ivan-vhs-brand.svg)

# Reaper

**Системна мова із семантикою, яку можна перевірити.**

Reaper — мова системного програмування та локальна toolchain із власним форматом `.rpr`. Вона поєднує спеціалізований frontend, діагностику вихідного коду, нормативне Semantic Core, bytecode VM та експериментальний шлях нативної компіляції на C17. Значення програми визначає контракт мови, а не окремий runtime.

**Для кого:** інженери компіляторів, системні програмісти й розробники інструментів, яким потрібні явні типи, ефекти, межі виконання та відтворювана поведінка.

**Основний цикл:** `Писати → Перевіряти → Виконувати → Підтверджувати`

[Можливості мови](docs/FEATURES.md) · [Semantic Core v1](docs/REAPER_SEMANTIC_CORE_V1.md) · [Корпус відповідності](conformance/README.md) · [Архітектура](docs/ARCHITECTURE.md) · [Studio / IDE](docs/REAPER_IDE.md)

[English](README.md) · [Русский](README.ru.md) · [Українська](README.uk.md) · [简体中文](README.zh-CN.md)

---

## Що дає Reaper

- **Власна вихідна мова.** Пишіть програми `.rpr` з окремими lexer, parser і діагностикою, прив’язаною до вихідного коду.
- **Визначена семантика.** Semantic Core v1, машиночитаний контракт, профіль граматики та conformance corpus є нормативними джерелами для підтримуваного зрізу мови.
- **Окремий bytecode-шлях.** Досліджуйте й виконуйте програми через віртуальну машину Reaper.
- **Практичний локальний цикл.** Використовуйте CLI, REPL та основу Windows Studio; LSP і DAP через стандартний ввід/вивід забезпечують інтеграцію з редакторами.
- **Нативний системний напрям.** Шлях C17 AOT охоплює чітко визначену підмножину. Це ще не повноцінний backend із підтвердженим паритетом.

## Стан реалізації

| Напрям | Статус | Що це означає |
|---|---|---|
| Семантична база, підтримуване reference-виконання, bytecode VM, завантаження модулів та обмеження ресурсів | `DONE` | Перевірено лише для документованого зрізу мови |
| Native C17 AOT, спільний Typed AST → verified IR pipeline, self-hosting і повна семантична інтеграція LSP/DAP | `PARTIAL` | Підмножини або структурні контракти; повного паритету немає |
| Детермінований package manager і повний self-hosted compiler pipeline | `MISSING` | Не постачаються |

Python tree-walk runtime — сумісна/reference-реалізація та differential oracle, а не визначення семантики Reaper. VM і нативний компілятор — окремі шляхи виконання. Успішний seed corpus не підтверджує повноту мови або еквівалентність backend. Див. [план міграції](docs/REAPER_SEMANTIC_CORE_MIGRATION_ROADMAP.md).

## Запуск збереженого reference harness

Команди нижче запускають збережену Python tree-walk compatibility-реалізацію підтримуваного зрізу мови. Це тимчасовий differential oracle, а не семантичний авторитет, production runtime чи основа нових функцій Reaper. Шлях native C17 AOT поки частковий, тому репозиторій не заявляє про готовий production-ready native runtime.

Семантику мови визначають версіоноване Semantic Core і conformance corpus. Нова робота над runtime/compiler має розвивати нативну реалізацію Reaper та її перевірювані інтерфейси, а не розширювати Python reference harness.

Вимоги до збереженого harness: Python 3.10–3.12. Для нативного compiler track: CMake 3.16+ і компілятор C17. Додаткові compatibility-інструменти: Node.js 22/24. Основа Windows Studio потребує Tkinter.

```sh
python -m venv .venv
python -m pip install -e .
python -m reaper --check examples/flow.rpr
python -m reaper examples/flow.rpr
```

Запуск REPL або основи Studio:

```sh
python -m reaper --repl
python reaper_desktop.py
```

Тести reference runtime:

```sh
python -m unittest discover -s tests -v
```

Ці команди перевіряють поточний reference workflow і не означають паритет native AOT.

## Мова й архітектура

Почніть із [карти можливостей](docs/FEATURES.md), потім прочитайте [Semantic Core](docs/REAPER_SEMANTIC_CORE_V1.md) і [conformance corpus](conformance/README.md). [Compiler pipeline](docs/COMPILER_PIPELINE_V1.md), [dependency-first flow](docs/DEPENDENCY_FIRST_FLOW_V1.md), [hardware language](docs/HARDWARE_LANGUAGE.md) та [індекс документації](docs/README.md) пояснюють ширшу архітектуру.

[Stream Processing profile](docs/REAPER_STREAM_PROCESSING_V1.md) — специфікована пропозиція, а не твердження, що всі запропоновані примітиви вже постачаються.

## Поширені запитання

**Що визначає поведінку Reaper?** Версіоноване Semantic Core, граматика та контракт conformance. Runtime має їм відповідати.

**Нативний компілятор завершений?** Ні. C17 AOT підтримує обмежену підмножину; повний паритет backend і спільний verified IR pipeline ще потрібно реалізувати.

**Reaper — це оболонка для скриптів?** Ні. Він визначає власну вихідну мову та семантичний контракт. Compatibility-інструменти — шляхи реалізації, а не визначення мови.

## Інженерні принципи

Явна семантика. Перевірюване виконання. Версіоновані інтерфейси. Обмежені ефекти. Жодних заяв без свідчень.

Перед внеском прочитайте [CONTRIBUTING.md](CONTRIBUTING.md). Повідомлення про безпеку надсилайте через [SECURITY.md](SECURITY.md). Reaper поширюється за [Apache-2.0](LICENSE).
