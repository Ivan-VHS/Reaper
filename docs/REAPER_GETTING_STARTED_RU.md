# Reaper — первые 30 минут

Этот маршрут использует текущий исполняемый `.rpr` reference runtime. Он не требует package manager, установки IDE или знания внутреннего compiler pipeline.

## 1. Установка

Из корня checkout:

```sh
python -m pip install -e .
python -m reaper --help
```

Проверь готовый пример:

```sh
python -m reaper --check examples/flow.rpr
python -m reaper examples/flow.rpr
```

## 2. Первое значение

Создай `hello.rpr`:

```reaper
make language := "Reaper"
emit "Hello, " ++ language
```

Проверка без исполнения:

```sh
python -m reaper --check hello.rpr
```

Запуск:

```sh
python -m reaper hello.rpr
```

`make` создаёт неизменяемую привязку, `emit` отправляет значение в настроенный output sink, `++` соединяет текст.

## 3. Функции и поток данных

```reaper
craft double(value) {
    yield value * 2
}

make values := [1, 2, 3, 4]
make doubled := values :: map(double)
emit doubled
```

Оператор `::` передаёт значение слева первым аргументом операции справа. Это композиция данных, не shell pipe и не автоматический запуск процесса.

## 4. Фильтрация и свёртка

```reaper
craft positive(value) {
    yield value > 0
}

craft add(total, value) {
    yield total + value
}

make values := [-2, 1, 3, -1, 5]
make total := values :: keep(positive) :: fold(0, add)
emit total
```

Функции остаются обычными именованными функциями. Они легко тестируются и могут переиспользоваться в других pipeline.

## 5. Изменяемое состояние и цикл

```reaper
vary total := 0

each value in range(1, 5) {
    change total := total + value
}

emit total
```

`vary` объявляет mutable binding; `change` явно меняет его. Неизменяемые и изменяемые данные визуально различаются.

## 6. Ошибки и проверка

Используй `--check` до запуска:

```sh
python -m reaper --check hello.rpr
```

Structured diagnostics имеют стабильные коды. В терминале сначала найди code и source location, затем прочитай подсказку. Не считай текст сообщения программным API: для автоматизации используй JSON output и коды ошибок, доступные текущей CLI-версии.

## 7. Следующий шаг

- [Исполняемые примеры](../examples/README.md)
- [Точная грамматика v1](REAPER_LANGUAGE_GRAMMAR_V1.md)
- [Семантическое ядро](REAPER_SEMANTIC_CORE_V1.md)
- [IDE, LSP и DAP](REAPER_IDE.md)
- [Feature matrix](FEATURES.md)

## 8. Важное различие

Команда `python -m reaper FILE.rpr` запускает текущую совместимую reference implementation. Успешное выполнение на ней не доказывает, что тот же код поддержан каждым native backend. Проверяй матрицу возможностей и указывай backend в benchmark или release report.
