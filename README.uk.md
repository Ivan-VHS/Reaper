# Reaper — мова програмування Flow-First та набір інструментів

![Reaper — Ivan-VHS portfolio hero](docs/uiux/hero.svg)

**IVAN-VHS / IMPERIAL NOIR & GLASS.** Проєкти портфеля мають спільну візуальну оболонку; призначення, технічні межі, зрілість і власна ідентичність кожного продукту залишаються визначальними.

![Reaper — Ivan-VHS portfolio hero](docs/uiux/hero.svg)

**IVAN-VHS / IMPERIAL NOIR & GLASS.** Проєкт є частиною інженерного портфеля зі спільною візуальною оболонкою; ідентичність мови Reaper, технічні межі та фактична зрілість залишаються визначальними. [Стандарт бренду портфеля](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_BRAND_STANDARD_V1.md).

**Мова програмування з потоковою композицією, семантичним ядром і багаторівневим toolchain.**

[English (US)](README.md) · **Українська** · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

Reaper — це мова програмування та набір інструментів для опису намірів програми у структурованому вихідному коді `.rpr`. Редактор, frontend, runtime, командні інструменти й інтеграції є окремими етапами єдиної системи з контрактами. Проєкт робить акцент на зрозумілих процесах, чітких межах і діагностиці, яка зберігає корисний контекст.

## Можливості мови та інструментального ланцюжка

- **Frontend мови:** розбір і перевірка Reaper-коду, типізовані структури та стабільні діагностичні коди `RPR-E####` там, де їх визначено.
- **CLI та Studio:** перевірка вихідного коду через командний рядок і настільне середовище.
- **RPR File Editor:** багатодокументне редагування `.rpr`, підсвічування синтаксису, канонічна діагностика, безпечне збереження та форматування. Відкриття й збереження файлу не запускає його.
- **NEKO v2:** пакування, перевірка, аналіз і розпакування індексованого контейнера без втрати даних через API Reaper та CLI `reaper-neko`.
- **Hyter:** перетворення обмежених описів фреймворків на детерміновані плани з прив’язкою до digest і явними знімками promotion/rollback. Це не універсальне злиття вихідного коду різних мов.
- **.SPIT:** аналіз .NET workspace, транзитивних залежностей проєктів, розбіжностей версій NuGet та формування детермінованих планів розвитку через інструмент C# 14 / .NET 10.
- **ImageForge:** необов’язковий локальний сервіс генерації зображень, який встановлюється окремо. Ваги моделей і сумісні inference-backend не входять до комплекту.

## Швидкий старт

Вимоги залежать від сценарію. Документований пакет мови використовує Python; необов’язкові сервіси й інтеграції мають окремі передумови.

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
python -m reaper --check examples/flow.rpr
python -m reaper --help
```

Необов’язкові компоненти встановлюються та налаштовуються окремо. Успішна перевірка вихідного коду не означає, що встановлено кожен runtime, нативний компілятор або зовнішній provider.

## Поточний стан і межі

У проєкті працюють frontend мови, діагностика, CLI, Studio та безпечне редагування RPR. Паритет компілятора й runtime, ширше conformance-покриття, зрілість нативного toolchain та self-hosting є окремими цілями розвитку. Reaper не заявляє компілятор без залежностей або повністю самодостатнє завантаження.

ImageForge працює лише за наявності сумісного локального backend і встановленої моделі. План Hyter або звіт .SPIT — це дані для перевірки; вони не запускають код проєкту та не змінюють workspace непомітно.

## Документація та навігація

- [Огляд мови](LANGUAGE.md)
- [Архітектура](ARCHITECTURE.md)
- [Початок роботи](GETTING_STARTED.md)
- [Візуальний довідник](VISUAL_HELP_ATLAS.md)
- [Специфікація NEKO v2](docs/NEKO_V2.md)
- [Специфікації Hyter та .SPIT](docs/)
- [Релізи](https://github.com/Ivan-VHS/Reaper/releases)
- [Участь у розробці](CONTRIBUTING.md) · [Безпека](SECURITY.md) · [Ліцензія](LICENSE)

## Пошукові теми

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
