# Reaper — початок роботи

Стислий посібник із мови Reaper, еталонного середовища виконання та інструментів розробки.

## 1. Що таке Reaper

Reaper — мова програмування та набір інструментів компілятора з послідовною композицією потоків даних. Основні вихідні файли мають розширення .rpr; український профіль KA використовує .ka і зберігає ті самі канонічні семантичні правила. Оператор :: поєднує перетворення в явному порядку.

Еталонну семантику підтримуваного зрізу мови визначає Python runtime. Нативний компілятор C17 підтримує обмежену перевірювану підмножину: робота конструкції в reference runtime не означає її підтримку кожним backend.

## 2. Вимоги

- Python 3.10 або новіший.
- Git.
- CMake 3.16+ і компілятор із підтримкою C17 для нативних цілей.

## 3. Встановлення з робочої копії

Із кореня репозиторію:

~~~sh
python -m pip install -e .
python -m reaper --help
~~~

## 4. Перевірка та запуск програми

Перевірити вихідний файл без виконання:

~~~sh
python -m reaper --check examples/flow.rpr
~~~

Запустити його через Python reference runtime:

~~~sh
python -m reaper examples/flow.rpr
~~~

Мінімальний приклад:

~~~rpr
craft double(value) {
    yield value * 2
}

make values := [1, 2, 3, 4, 5]
make doubled := values :: map(double)
emit doubled
~~~

Повний перелік параметрів доступний через python -m reaper --help. Перед запуском незнайомого коду спочатку використовуйте --check.

## 5. Запуск Reaper Studio

Із кореня репозиторію:

~~~sh
python reaper_desktop.py
~~~

Після встановлення пакета також можна спробувати команду:

~~~sh
reaper-studio
~~~

Можливості редактора, LSP, DAP і backend відстежуються окремо; наявність функції IDE не гарантує паритет backend.

## 6. Перевірка змін

~~~sh
make verify-all
make build
make test
~~~

Див. [Semantic Core](docs/REAPER_SEMANTIC_CORE_V1.md), [Compiler Pipeline](docs/COMPILER_PIPELINE_V1.md), [посібник Studio](docs/REAPER_IDE.md) і [CONTRIBUTING.md](CONTRIBUTING.md).

## Перший внесок

Зберігайте контракти парсера, семантики, IR, runtime і backend. Додавайте conformance-тести для змін мови, явно документуйте непідтримуваний синтаксис і зазначайте перевірений backend.
