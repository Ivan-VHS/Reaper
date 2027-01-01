# Архитектурная карта — Reaper

Flow-first programming language with a semantic core, Python reference runtime, compiler toolchain and editor surfaces.

The Python reference runtime defines behavior for the supported language slice. Parser/IR/native targets do not prove full language, ABI or runtime parity; record backend-specific support explicitly.

| Область | Назначение |
|---|---|
| language/ | Language definition and frontend areas. |
| reaper/ | Reference language package and runtime. |
| backend/ | Compiler/backend implementation. |
| include/ | Public native interfaces. |
| freestanding/ | Freestanding/native runtime targets. |
| editors/ | Editor and protocol integrations. |
| applications/ | Applications and tooling surfaces. |
| examples/ | Runnable examples. |
| tests/ | Unit and regression tests. |
| conformance/ | Cross-surface language conformance. |
| docs/ | Language, architecture and user documentation. |

## Сквозной путь
Source (.rpr/.ka) → lexer/parser → semantic analysis → canonical representation → reference runtime или конкретный backend → diagnostics/output → conformance tests.

## Владение и границы
- Семантический контракт принадлежит языковому ядру, а не конкретному backend.
- Reference runtime — поведенческий эталон только для поддерживаемой части языка.
- Native C17/VOLT и другие backend surfaces имеют отдельные матрицы совместимости.
- Studio, LSP и DAP показывают только реально реализованные возможности.
- Рекурсивное расширение синтаксиса сопровождается примерами, диагностиками и conformance cases.