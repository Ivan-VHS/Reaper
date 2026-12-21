# Reaper P4 — hygienic macros, incremental compilation и self-hosting

**Status:** architecture and acceptance contract. Macro expansion is not implemented; current native build cache is single-source; self-hosted compiler is a partial bootstrap pipeline.

## 1. Hygienic AST macros

Макрос получает типизированный syntax input и возвращает syntax tree. Он не выполняет произвольную подстановку строк и не получает ambient filesystem/network/clock/process authority.

Каждое раскрытие сохраняет:
- macro definition span и invocation span;
- stable expansion ID и parent expansion;
- deterministic hygiene mark;
- exposed/captured name sets;
- digest результата;
- expansion depth/node/step budgets.

Идентификаторы, созданные внутри макроса, по умолчанию не захватывают имена вызывающего кода. Intentional capture доступен только через явный reviewed API и отражается в metadata.

Expansion pipeline:
1. parse macro declaration and call;
2. validate input syntax kind and declared capabilities;
3. expand immutable syntax nodes under quotas;
4. assign hygiene marks and source origins;
5. resolve names and types after expansion;
6. verify generated AST before lowering.

Нельзя выполнять макрос при обычном parser recovery или передавать непроверенное дерево backend. Compile-time evaluation ограничивается pure deterministic operations с fuel/memory budget; доступ к внешней среде запрещён по умолчанию.

Schema: `spec/language/macro_expansion.v1.schema.json`.

## 2. Incremental compilation

Кэш должен быть content-addressed. В идентичность артефакта входят:
- compiler digest/version;
- Semantic Core, schema and syntax-profile versions;
- exact source digest and imported dependency digests;
- target triple, ABI, data layout and feature profile;
- flags, optimization level and relevant toolchain identities;
- pass version and canonical configuration.

Временные метки, процессные адреса, случайные map iteration и абсолютные локальные пути не являются cache identity.

Build graph — DAG стадий lex → parse → resolve → typecheck → lower → verify → optimize → codegen → link. Изменение content digest инвалидирует только зависимых потомков. Повторное использование возможно после проверки digest, manifest и артефакта; повреждённый элемент карантинируется и строится заново.

Текущий `NATIVE_BUILD_CACHE_V1` — полезный opt-in cache single-source C17; он не является project-wide module dependency graph. Новая схема `incremental-build.v1` фиксирует цель расширения и не переименовывает существующий кэш.

## 3. Self-hosting compiler

Нужна воспроизводимая bootstrap-цепочка:

- **Stage 0:** проверенный seed compiler/toolchain, собранный из pinned sources.
- **Stage 1:** Reaper-authored compiler, собранный Stage 0.
- **Stage 2:** тот же исходный Reaper compiler, собранный Stage 1.
- **Stage 3:** независимый clean build для подтверждения воспроизводимости.

Сравниваются не только binary digests:
- одинаковые parsed/typed contracts и diagnostics;
- одинаковые canonical IR snapshots;
- одинаковые public artifacts/exports;
- одинаковые conformance corpus results;
- одинаковая target/ABI metadata и toolchain identity.

Допускаемые различия бинарных файлов должны быть объяснены (например, build-id или timestamp sections) и нормализованы детерминированным способом. Хэш сам по себе не доказывает semantic parity.

Существующий `selfhost/compiler.rpr` already covers a bounded subset: lexer/parser, top-level resolver/type pass, Typed AST producer, one-block IR, CFG projection, constant folding and DCE. Расширение до полного scope/function/control-flow semantics и clean multi-stage bootstrap остаётся незакрытым.

## 4. Порядок реализации

1. P0 SourceMap, bindings, Typed AST v2, canonical IR verifier.
2. Полная parser/resolver/typechecker parity на текущей грамматике.
3. Macro system поверх immutable syntax tree и source origins.
4. Content-addressed module build graph и cache invalidation.
5. Reaper-authored compiler passes и независимые backend consumers.
6. Stage 0 → Stage 1 → Stage 2 clean bootstrap.
7. Снять Python bootstrap только после полной parity и воспроизводимого clean build.
