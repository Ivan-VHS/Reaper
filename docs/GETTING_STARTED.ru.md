# Reaper — начало работы

Краткое руководство по языку Reaper, эталонной среде выполнения и инструментам разработки.

## 1. Что такое Reaper

Reaper — язык программирования и компиляторный инструментарий с последовательной композицией потоков данных. Основные исходные файлы имеют расширение .rpr; украинский профиль KA использует .ka и сохраняет те же канонические семантические правила. Оператор :: соединяет преобразования в явном порядке.

Эталонная семантика поддерживаемого среза языка задаётся Python runtime. Нативный компилятор C17 поддерживает ограниченное проверяемое подмножество: работа конструкции в reference runtime не означает её поддержку каждым backend.

## 2. Требования

- Python 3.10 или новее.
- Git.
- CMake 3.16+ и компилятор с поддержкой C17 для нативных целей.

## 3. Установка из рабочей копии

Из корня репозитория:

~~~sh
python -m pip install -e .
python -m reaper --help
~~~

## 4. Проверка и запуск программы

Проверить исходный файл без выполнения:

~~~sh
python -m reaper --check examples/flow.rpr
~~~

Запустить его через Python reference runtime:

~~~sh
python -m reaper examples/flow.rpr
~~~

Минимальный пример:

~~~rpr
craft double(value) {
    yield value * 2
}

make values := [1, 2, 3, 4, 5]
make doubled := values :: map(double)
emit doubled
~~~

Полный список параметров доступен через python -m reaper --help. Перед запуском незнакомого кода сначала используйте --check.

## 5. Запуск Reaper Studio

Из корня репозитория:

~~~sh
python reaper_desktop.py
~~~

После установки пакета также можно попробовать команду:

~~~sh
reaper-studio
~~~

Возможности редактора, LSP, DAP и backend отслеживаются отдельно; наличие функции IDE не гарантирует паритет backend.

## 6. Проверка изменений

~~~sh
make verify-all
make build
make test
~~~

См. [Semantic Core](docs/REAPER_SEMANTIC_CORE_V1.md), [Compiler Pipeline](docs/COMPILER_PIPELINE_V1.md), [руководство Studio](docs/REAPER_IDE.md) и [CONTRIBUTING.md](CONTRIBUTING.md).

## Первый вклад

Сохраняйте контракты парсера, семантики, IR, runtime и backend. Добавляйте conformance-тесты для изменений языка, явно документируйте неподдерживаемый синтаксис и указывайте проверенный backend.
