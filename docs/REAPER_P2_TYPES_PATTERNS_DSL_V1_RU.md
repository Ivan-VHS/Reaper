# Reaper P2 — типы, Hollow, Result/Option, pattern matching, generics и DSL

**Status:** consolidated language design and integration plan. Several user-visible operations already exist in the reference runtime; complete static typing, native parity and general DSL authoring are not implied.

## 1. Фактическая исходная точка

В репозитории уже зафиксированы:

- runtime варианты `Ok`, `Err`, `Some` и `nothing`;
- helpers `ok/err`, map/zip operations для Result и bounded stream APIs;
- `ResultValue` / `OptionValue` и Result helper APIs в reference runtime с тестами;
- `match` / `case` / `if` подключены к lexer и parser; tree-walk runtime исполняет literal, binding, wildcard, list, map и встроенные `Some` / `None` / `Ok` / `Err` patterns; type checker проверяет bindings, guards и ограниченную exhaustiveness для Bool / Option / Result;
- parser частично сохраняет generic parameters/bounds в метаданных, а `selfhost/generics.rpr` содержит отдельные unification helpers; общего source-to-IR generic pipeline пока нет;
- syntax-profile registry, canonical parser и shared AST path.

Это не означает, что все конструкции входят в frozen Grammar v1 или проверяются полным compile-time type system. Pattern matching поставлен отдельным additive extension `reaper.pattern-matching/v1`; VM и native C17 lowering пока не заявлены. Поведение и ограничения зафиксированы в `docs/REAPER_PATTERN_MATCHING_V1.md` и `language/pattern_matching.v1.json`.

## 2. Hollow — объяснимое отсутствие

Hollow предназначен для ситуаций, когда отсутствие данных само является значимым результатом: поле не было задано, значение отфильтровано, ресурс недоступен, запись истекла или понятие неприменимо.

Целевой runtime contract:

```text
Hollow<T> =
    Present(value: T)
  | Vacant(reason: MissingReason, origin: Optional<SourceOrigin>)
```

`MissingReason` — закрытый набор стабильных причин, например `missing`, `omitted`, `unavailable`, `filtered`, `expired`, `not_applicable`. Пользовательские детали передаются отдельно как bounded metadata, а не как произвольный новый variant.

Инварианты:

- Hollow value не может содержать одновременно payload и vacancy reason.
- `0`, `false`, пустой текст и пустая коллекция являются обычными present values.
- `Option<T>` — лёгкое Some/None; Hollow — объяснимое отсутствие.
- преобразование в Option явно теряет reason/provenance;
- reason не даёт права на retry, сеть, файл или иной эффект;
- сериализация сохраняет variant и версию схемы.

До появления type checker и runtime adapter Hollow остаётся specified. Его нельзя маскировать под новый смысл существующего `nothing`.

## 3. Option и Result

Канонические типы:

```text
Option<T>       = None | Some(T)
Result<T, E>    = Ok(T) | Err(E)
```

Правила:
- извлечение payload проверяет вариант;
- map/and_then применяются только к успешному варианту;
- ошибка сохраняется без преобразования, пока программа явно её не изменит;
- объединение нескольких Result имеет документированный порядок выбора первой ошибки;
- отсутствие Option не является runtime crash;
- Diagnostic не сериализуется как пользовательская Result error без явного adapter.

Текущие runtime helpers уже дают исходную точку, но generic parameter enforcement и native C17 parity ещё требуют gates.

## 4. Pattern matching

Целевая реализация должна подключить match statement к основному parser dispatcher, затем обеспечить interpreter/VM execution и только после этого маркировать синтаксис исполняемым. Следующие требования проходят через Typed AST:

- исчерпывающие варианты tagged union;
- проверка unreachable arms;
- проверка binding scope;
- guards только с явным порядком вычисления;
- coverage report для non-exhaustive match;
- стабильная диагностика для отсутствующего case.

Нельзя молча трактовать неизвестный variant как wildcard. `case _` — явный catch-all; без него компилятор должен доказать exhaustiveness или потребовать явную обработку остатка.

## 5. Generics и constraints

Generic checker должен поддерживать:
- type parameters и substitution environment;
- occurs check против бесконечных типов;
- constraints/traits и проверку каждого constraint;
- вывод типов из аргументов и контекста возврата;
- однозначность overload/coherence;
- ограниченную глубину вывода и понятные diagnostics;
- deterministic monomorphization с ограничением количества инстанцирований и роста кода.

Наличие generic unification helper не равно generic source-language compiler. Следующий вертикальный срез: generic function → resolve constraints → substitute types → Typed AST → verified IR → VM corpus.

Динамический `Any` не является заменой generic type checking.

## 6. DSL и смысловые словари

DSL создаётся как явный SyntaxProfile + parser adapter + lowering в canonical AST. Каждый профиль объявляет:
- ID/version/extensions и точные aliases;
- parser entry point и grammar;
- collisions/precedence;
- canonical node mapping;
- effects/capabilities (без расширения прав);
- diagnostics, formatter и LSP rules;
- conformance fixtures и migration policy.

Семантические синонимы остаются поисковым словарём/документацией. Они не становятся автоматическими исполняемыми aliases: никакого fuzzy matching, морфологии или угадывания.

Уже существующая PolySyntax Architecture является основой профилей. General user-defined DSL engine остаётся отдельной задачей, а не скрытым парсером внутри строк.

## 7. Последовательность поставки

1. P0 type model + SourceMap + typed binding IDs.
2. Завершить Result/Option static checking поверх текущего runtime.
3. Ввести Hollow как bounded runtime type и serialization.
4. Завершить exhaustiveness и unreachable-arm diagnostics.
5. Расширить generic constraints и monomorphization.
6. Открыть безопасный DSL adapter API после стабилизации AST/IR.
7. Для каждой возможности провести runtime/VM/native parity только там, где backend её реально поддерживает.
