# Reaper — расширение пяти концепций из исходного наброска

**Профиль:** reaper.line-concepts/v1  
**Статус:** исполняемые библиотеки reference runtime и независимые примеры; native C17 parity не заявляется.  
**Принцип:** каждая строка получает отдельный модуль, контракт и пример. Новая пунктуация и скрытое состояние не добавляются.

## Разбор исходных строк

### 1. Failure (error;) — политика отказов

Модуль: stdlib/failure_flow.rpr  
Пример: examples/advanced/failure_policy.rpr

Failure — не просто текст исключения, а запись с версией схемы, стабильным прикладным кодом, сообщением, этапом, признаком повторяемости и номером попытки.

API:
- failure_make(code, message, stage, retryable, attempt);
- failure_validate(value);
- failure_policy(value, maximum_attempts);
- failure_advance(value, maximum_attempts);
- failure_to_outcome(value).

Модуль принимает решение retry или surface, но **не запускает повторную операцию**. Планирование, задержки и повторные внешние действия остаются ответственностью вызывающего приложения.

### 2. Error(failure) — структурированная ошибка

Модуль: stdlib/error_envelope.rpr  
Пример: examples/advanced/error_envelope.rpr

Error envelope хранит schema, code, message, source, severity и список контекста. Контекст добавляется созданием новой записи, исходная запись остаётся неизменной.

API:
- error_make(code, message, source, severity, context);
- error_validate(value);
- error_add_context(value, context_item);
- error_to_outcome(value);
- error_render(value).

Это прикладной формат данных. Он не подменяет compiler/LSP diagnostics RPR-E*, не меняет исключения runtime и не заявляет новую синтаксическую форму Error(...).

### 3. Concept > Hollow(0, dust, zero) — модель Hollow

Модуль: stdlib/hollow_concept.rpr  
Пример: examples/advanced/hollow_concept.rpr

Hollow(0, "dust", "zero") трактуется как начальный концептуальный state: нулевая масса, метка остатка dust, терминальная политика zero. Это детерминированная data model, а не физическая симуляция.

API:
- hollow_make(mass, residue, terminal_policy);
- hollow_validate(state);
- hollow_fill(state, amount);
- hollow_erode(state, fraction);
- hollow_settle(state, tolerance);
- hollow_measure(state).

Все переходы возвращают новые значения, проверяют диапазоны и увеличивают revision. Они не мутируют внешний ресурс или глобальный объект.

### 4. Go to#scene_01 — явный граф сцен

Модуль: stdlib/scene_flow.rpr  
Пример: examples/advanced/scene_navigation.rpr

Reaper уже имеет Scenario Flow, но глобального UI-командного оператора навигации нет. Здесь сцены представлены версионированными узлами с явными разрешёнными рёбрами и курсором.

API:
- scene_make(scene_id, title, next_ids);
- scene_graph_validate(scenes);
- scene_cursor_make(scenes, start_id);
- scene_go_to(cursor, target_id, scenes);
- scene_back(cursor, scenes).

Переход проверяет существование сцены и ребро графа, сохраняет ограниченную историю и возвращает новый cursor. Он не переключает экран сам по себе и не создаёт скрытое глобальное состояние. Для запуска сценарного кода используется уже существующий scenario construct.

### 5. Calling(Calculate) +++ g(5) — композиция вычислений

Модуль: stdlib/calculation_flow.rpr  
Пример: examples/advanced/calculation_flow.rpr

Встроенная операция calculate(left, right, operation) уже присутствует в runtime. Новый слой добавляет предварительную проверку, Result-подобный результат, ограниченное число шагов и трассу промежуточных значений.

API:
- calc_apply(value, operand, operation);
- calc_pipeline(initial, steps).

g(5) остаётся обычным вызовом пользовательской craft-функции. Последовательность вычислений задаётся данными, а для единичных преобразований используется канонический ::. Оператор +++ не объявляется исполняемым синтаксисом Reaper.

## Общие контракты

- Все пять модулей используют обычные .rpr функции и списочные versioned records.
- Ошибки валидации возвращаются в форме ["err", code, message, ...]; успешные результаты — ["ok", value, ...].
- Пределы коллекций и чисел ограничены; новые операции не получают файловые, сетевые, процессные или device capabilities.
- Модули используют reference runtime. Наличие .rpr-кода не означает автоматической поддержки native C17, selfhost frontend или другого backend.
- Для каждого направления добавлен отдельный исполняемый пример и общий integration test.

## Проверка

Из корня репозитория:

    python -m unittest tests.test_line_concepts -v
    python -m reaper examples/advanced/failure_policy.rpr
    python -m reaper examples/advanced/error_envelope.rpr
    python -m reaper examples/advanced/hollow_concept.rpr
    python -m reaper examples/advanced/scene_navigation.rpr
    python -m reaper examples/advanced/calculation_flow.rpr
