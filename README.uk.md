# Reaper: потоково-орієнтована мова програмування

<!-- README_LANGUAGE_SWITCHER -->
**Мови:** [English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)
<!-- /README_LANGUAGE_SWITCHER -->
> Мапа проєктів: [єдиний каталог проєктів Ivan-VHS](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_INDEX.md).

[English](README.md) · **Українська** · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

![Знімок настільного застосунку Reaper Studio](assets/screenshots/reaper-studio.png)

> Попередній перегляд Reaper Studio; наявність desktop-дистрибутива перевіряйте окремо в GitHub Releases.

**IVAN-VHS / IMPERIAL NOIR & GLASS.** Проєкт є частиною інженерного портфеля зі спільною візуальною оболонкою; ідентичність мови Reaper, технічні межі та фактична зрілість залишаються визначальними. [Стандарт бренду портфеля](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_BRAND_STANDARD_V1.md).

- Лексер, парсер, профілі синтаксису й структуроване середовище виконання для файлів .rpr.
- Статичний аналіз і діагностика через командний рядок.
- Явні імпорти модулів, ізольовані області видимості, кешовані експорти та діагностика циклів залежностей.
- Canonical IR із можливістю вибору Python bytecode VM; tree-walk interpreter зберігається як шлях сумісності.
- REPL, JSON-вивід, ліміти виконання та необов'язкові hash-chained журнали аудиту.
- Інструменти й інтеграції для редакторів, фреймворків і локальних робочих середовищ.

## Стан реалізації

Python reference runtime є основною виконуваною реалізацією мови. Нативні бібліотеки та інтеграції на C17 розвиваються паралельно, але це ще не означає повної відповідності нативного компілятора, self-hosting або підтримки native AOT для кожної можливості мови.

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

Makefile також надає стандартні цілі:

~~~sh
make build
make test
~~~

## Основні параметри CLI

| Команда або опція | Призначення |
|---|---|
| python -m reaper FILE.rpr | Виконання через reference runtime |
| --check / --lint | Парсинг і статичний аналіз без виконання |
| --syntax-only | Лише lexer і parser |
| --engine treewalk / --engine vm | Вибір reference execution engine |
| --json | Структурований результат і діагностика |
| --profile | Час і кількість кроків інтерпретатора |
| --steps N, --items N, --text-length N | Обмеження ресурсів reference runtime |
| --emit-c PATH | Генерація підтримуваної частини C17 |
| --native PATH | Збирання підтримуваного native subset |
| --capsule-root PATH | Локальне сховище Capsule |

Повний список: python -m reaper --help. Завантаження native FFI вмикається явно через --allow-native-ffi; підключайте лише довірені бібліотеки.

## Архітектура та документація

- [Semantic Core](docs/REAPER_SEMANTIC_CORE_V1.md)
- [Матриця функцій](docs/FEATURES.md)
- [Compiler pipeline](docs/COMPILER_PIPELINE_V1.md)
- [Архітектура](docs/ARCHITECTURE.md)
- [Conformance corpus](conformance/README.md)
- [Профіль KA](docs/KA_UKRAINIAN_CODING_PROFILE_V1.md)
- [Reaper Studio](docs/REAPER_IDE.md)
- [Індекс документації](docs/README.md)
- [Участь](CONTRIBUTING.md) · [Безпека](SECURITY.md)

Під час змін зберігайте контракти синтаксису, семантики, IR, runtime і backend. Ліцензія: [Apache-2.0](LICENSE).

## Матеріали для нових учасників

- [Початок роботи](GETTING_STARTED.uk.md)
- [Поширені запитання](FAQ.uk.md)

## Повнота інженерної організації репозиторію
Карта приймання проєкту за шкалою 0→100: [профіль інженерної повноти](docs/REPOSITORY_ENGINEERING_COMPLETENESS_V1.md). Машинний контракт шляхів і workflow: [repository-completeness.v1.json](repository-completeness.v1.json). Перевірка запускається командою `python tools/verify_repository_completeness.py`.

## Reaper Studio, desktop build та інсталятор

Reaper Studio — Tk desktop IDE для файлів `.rpr` і `.ka`. Workflow desktop build налаштовано на створення окремого ZIP застосунку та універсального Python runtime wheel для version tags `v*`.

У [GitHub Releases](https://github.com/Ivan-VHS/Reaper/releases) зараз зазначено лише `preview-2026-12-04` без прикріплених binary assets. ZIP застосунку та wheel поки недоступні для завантаження. Python reference runtime можна встановити з вихідного коду:

```sh
python -m pip install -e .
python -m reaper --check examples/flow.rpr
python -m reaper examples/flow.rpr
reaper-studio
```

### IVHS-Installer

IVHS-Installer — спільний пакетний інсталятор desktop-застосунків Ivan-VHS. Він визначає ОС та архітектуру хоста, добирає сумісні assets із репозиторіїв застосунків і перевіряє SHA-256 видавця, якщо digest опубліковано. Портативні пакети встановлюються до каталогу користувача. Пакет лише для Windows не пропонується Linux або macOS.

Перший каталог охоплює Reaper Studio, Pytyliki Workbench, OPlague Workbench, VentuSample, DAK Native Desktop, Kaskad Workbench, Ynifed Workbench і MEMENTO Desktop. Фактична доступність визначається опублікованими release assets кожного проєкту. Див. [IVHS-Installer v1](docs/IVHS_INSTALLER_V1.md).

## Neural learning та AutoTeacher

Reaper містить локальний CPU neural-learning engine із вісьмома сімействами моделей: Balam, Chinch Sopio-M, JJUUy, Bell AMI, U men YART, Soni Spros, Pbravanchio та EVANJELLY. Реалізовано локальне automatic differentiation, mini-batch training, Adam/SGD і JSON checkpoints без зовнішніх AI-сервісів.

```sh
reaper-neural catalog
reaper-neural self-test
reaper-neural-teacher train --data dataset.json --model all --task regression --checkpoint-dir models/learned
reaper-neural-teacher self-test
```

API `reaper.neural_teacher.AutoTeacher` виконує preflight набору даних, вибір режиму навчання, детерміноване розділення validation, обмежений training plan, early stopping та опційні JSON checkpoints. Дані залишаються локальними й використовуються лише після явного передавання. Див. [Neural Frameworks v1](docs/NEURAL_FRAMEWORKS_V1.md) та [Neural AutoTeacher v1](docs/NEURAL_AUTO_TEACHER_V1.md).

## HYR / HopeYouRise — самостійний ігровий рушій

HYR у каталозі `hyr/` — незалежно збираний C17 2D runtime. Reaper поєднує його з окремо протестованими бібліотеками combat і sprite presentation; ігрові правила залишаються в Reaper contracts, а не вбудовуються в операційну систему.

Окреме збирання та тестування:

```sh
cmake -S hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
```

DAK використовує HYR через user-space host boundary для введення, прав сесії та відображення поверхонь. HYR не є kernel module. Див. [HYR Engine v1](docs/HYR_ENGINE_V1.md) і [HYR ecosystem adapters v1](docs/HYR_ECOSYSTEM_ADAPTERS_V1.md).

## Перевірка багатофайлового проєкту та ліміти ресурсів

Статична перевірка багатофайлового проєкту:

```sh
python -m reaper project check reaper.project.json
```

Команда перевіряє import closure та effect policy без виконання проєкту. Reference runtime підтримує обмеження `--steps N`, `--items N` і `--text-length N`. Native FFI вмикається лише явно через `--allow-native-ffi`; завантажувати слід тільки довірені бібліотеки.

## Release lifecycle, стандарти якості та внесок

- [Reaper 2027 Language Quality Standard](docs/REAPER_2027_LANGUAGE_STANDARD.md): 300 критеріїв якості та шість acceptance gates.
- [Release lifecycle specification](release/SPEC.md): вимоги Alpha/Beta/RC/GA/LTS, SemVer, відтворювані артефакти та реагування на інциденти.
- [Release controller policy](release/release_lifecycle.rpr) і [policy tests](release/release_lifecycle_tests.rpr).
- [Migration policy](release/MIGRATION.md) та [реєстр відомих проблем і evidence](release/KNOWN_ISSUES.md).
- [Product Core Audit](product-core/PRODUCT_CORE_AUDIT_V1.json): відібрані основні модулі, спостережуваний стан реалізації та productization gates.
- [Єдиний стандарт документації](docs/UNIFIED_DOCUMENTATION_STANDARD.md) і [контроль документації](docs/DOCUMENTATION_CONTROL.md).

Спільна візуальна система дотримується [IVHS Unified Visual System 2027](design-system/IVHS_UNIFIED_DESIGN_SYSTEM_2027.md). Перелік кольорів описано в [IVHS Triad 22](docs/IVHS_COLOR_SYSTEM_V1.md). CSS 2027 залишається прототипом dark mode, а не завершеною production-темою.

Проєкт поширюється за [Apache-2.0](LICENSE). Зміни мають зберігати контракти між синтаксисом, семантикою, IR, runtime, ABI та backend.
