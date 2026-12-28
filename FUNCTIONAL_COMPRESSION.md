# Functional Compression Contract — Reaper

**Target:** Reaper compiler and language runtime  
**Status:** Target architecture added; implementation refactor remains gated on caller/dependency audit and parity tests.

Свести внешнюю оркестрацию компилятора и runtime к четырём стабильным стадиям; семантика языка, IR, diagnostics, ABI и host-разделение остаются самостоятельными владельцами.

## Four public orchestration mechanisms

| Mechanism | Responsibility | Existing operation families absorbed |
|---|---|---|
| `resolve` | Нормализовать исходный текст, профиль .rpr/.ka, импорты, модули и контекст компиляции; вернуть AST/диагностику и проверенные инварианты. | lexer/parser, import/module resolution, syntax validation, source/profile normalization |
| `plan` | Построить типизированный IR и граф компиляции: зависимости, lowering, оптимизации и выбор backend с учётом target/resource budget. | type/semantic passes, IR lowering, dependency graph, optimization selection, backend selection |
| `execute` | Выполнить выбранный compile/runtime plan специализированными pass/host/backend handlers без повторения выбора форматов в каждом алгоритме. | codegen, runtime dispatch, host adapters, optimization passes, execution handlers |
| `commit` | Зафиксировать артефакты и согласованные выходы: бинарники, source maps, diagnostics, metadata и build telemetry. | emit/write artifacts, diagnostics publication, source maps, package metadata, telemetry |

## Implementation owners

- `reaper/`
- `language/`
- `language-fabric/`
- `stdlib/`
- `contracts/`
- `compiler/`
- `.architecture/`
- `runtime/`
- `hosts/`
- `native/`
- `build/`
- `tools/`
- `diagnostics/`
- `tests/`
- `release/`

## Non-negotiable guards

- Языковая семантика и стабильные коды диагностики не меняются при переносе orchestration.
- .rpr и .ka остаются разными поверхностями над канонической семантикой.
- Host, privilege и realtime границы не схлопываются в общий backend.
- Существующие функции становятся leaf handlers; удаление возможно только после caller graph и parity tests.

## Migration order

1. Inventory exported functions and real call sites; separate wrappers, data/config and leaf algorithms.
2. Move repeated formats, presets, thresholds, units and profiles into typed registries.
3. Route public operations through the four mechanisms while keeping specialized handlers behind them.
4. Add old/new parity tests for normal, boundary, failure, determinism and compatibility cases.
5. Delete a duplicate public implementation only after proving it has no remaining callers and CI passes.

**Important:** This contract does not claim that the source-code migration is already complete. It defines the safe target and the exact migration gate; existing implementation files are intentionally untouched in this first commit.
