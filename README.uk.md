# Reaper

<!-- README_LANGUAGE_SWITCHER -->
**Мови:** [English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)
<!-- /README_LANGUAGE_SWITCHER -->
> Мапа проєктів: [єдиний каталог проєктів Ivan-VHS](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_INDEX.md).

![Reaper — Ivan-VHS portfolio hero](docs/uiux/hero.svg)

![Знімок настільного застосунку Reaper Studio](assets/screenshots/reaper-studio.png)

> Попередній перегляд Reaper Studio; наявність desktop-дистрибутива перевіряйте окремо в GitHub Releases.

**IVAN-VHS / IMPERIAL NOIR & GLASS.** Проєкт є частиною інженерного портфеля зі спільною візуальною оболонкою; ідентичність мови Reaper, технічні межі та фактична зрілість залишаються визначальними. [Стандарт бренду портфеля](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_BRAND_STANDARD_V1.md).

**Мова програмування з потоковою композицією, семантичним ядром і багаторівневим toolchain.**

Reaper призначений для опису послідовних перетворень даних, типізованих контрактів і явних меж ефектів. Основний формат вихідного коду — .rpr. Український профіль KA використовує .ka та ті самі канонічні семантичні правила.

[![CI](https://github.com/Ivan-VHS/Reaper/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Reaper/actions/workflows/ci.yml)
[![Desktop build](https://github.com/Ivan-VHS/Reaper/actions/workflows/desktop-build.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Reaper/actions/workflows/desktop-build.yml)
[![CodeQL](https://github.com/Ivan-VHS/Reaper/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Reaper/actions/workflows/codeql.yml)

## Модель мови

- **Потокова композиція:** оператор :: задає порядок перетворень.
- **Контракти:** підтримувані конструкції описують передумови, післяумови та інваріанти стану.
- **Ефекти:** введення-виведення, зміни стану й привілейовані операції мають явні межі.
- **Діагностика:** стабільні коди та координати джерела використовуються CLI й редакторними інструментами.
- **Виконання:** Python reference runtime визначає еталонну поведінку підтримуваної мовної частини.
- **KA:** українські ключові слова й Unicode-ідентифікатори відображаються на канонічну семантику.

Приклад:

~~~rpr
craft double(value) {
    yield value * 2
}

make values := [1, 2, 3, 4, 5]
make doubled := values :: map(double)
emit doubled
~~~

Підтримка конструкції залежить від конкретного backend. Парсинг в одному інструменті не означає, що інший backend уміє її виконувати.

## Стан реалізації

| Поверхня | Призначення | Межа зрілості |
|---|---|---|
| Lexer, parser і semantic checks | Frontend підтримуваної частини | Визначається семантичними тестами й conformance corpus |
| Python runtime | Еталонна семантика виконання | Основний behavioral reference |
| CLI і REPL | Перевірка, запуск і звіти | Python package entry points |
| Reaper Studio | Tk desktop IDE для .rpr і .ka | Наявність IDE не означає паритет backend |
| LSP і DAP | Редакторні протоколи | Можливості обліковуються окремо |
| Native C17 compiler | Перевірений IR і обмежений lowering | Часткова реалізація без повного паритету мови, ABI та runtime |
| VOLT//15 backend | Native subset з обмеженими intrinsics | Не є універсальним native backend |

Успішне native-збирання підтверджує лише реально зібрані targets і перевірені випадки. Воно не доводить повну сумісність із .rpr або паритет із Python reference runtime.

## Український синтаксис KA

Для програм українською мовою використовуйте розширення `.ka`. Воно автоматично
вибирає профіль `ka`, активує точні українські ключові слова та українську
локалізацію діагностики. Окремий `@locale uk` не потрібен.

```ka
функція подвоїти(значення) {
    повернути значення * 2
}

нехай результат := подвоїти(21)
вивести результат
```

KA не створює окремої семантики: код проходить тим самим parser, типізатором,
IR і runtime Reaper. Перелік ключових слів, сумісність і межі нативної
підтримки описано в [профілі KA v1](docs/KA_UKRAINIAN_PROFILE_V1.md).
Приклад, який виконується, розташовано в `examples/ka/hello.ka`.
## Збирання та перевірка

- Python 3.10+ для пакета й reference runtime.
- CMake 3.16+ і компілятор C17 для native targets.
- Git.

Встановлення з кореня репозиторію:

~~~sh
python -m pip install -e .
~~~

Перевірка без виконання:

~~~sh
python -m reaper --check examples/flow.rpr
~~~

Запуск через reference runtime:

~~~sh
python -m reaper examples/flow.rpr
~~~

Запуск Reaper Studio:

~~~sh
reaper-studio
~~~

Або безпосередньо з checkout:

~~~sh
python reaper_desktop.py
~~~

## Перевірка репозиторію

~~~sh
make verify-all
~~~

Основна точка входу перевірки — [scripts/verify-all.sh](scripts/verify-all.sh). Перелік перевірок визначається її виводом і CI workflow поточного commit.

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
