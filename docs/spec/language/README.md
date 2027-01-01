# Reaper language contract schemas

Machine-readable schemas for the staged P0–P4 compiler and language work.

| File | Contract | Purpose | State |
|---|---|---|---|
| `source_map.v1.schema.json` | `reaper.source-map.v1` | UTF-8 byte spans and source identity | specified |
| `types.v2.schema.json` | `urn:reaper:types:v2` | recursive canonical type expressions | specified |
| `diagnostic.v2.schema.json` | `reaper.diagnostic.v2` | stable compiler/editor diagnostic interchange | specified |
| `typed_ast.v2.schema.json` | `reaper.typed-ast.v2` | binding/type/effect/source-aware AST | specified |
| `canonical_ir.v2.schema.json` | `reaper.canonical-ir.v2` | typed SSA-style cross-backend IR | specified |
| `stream_graph.v1.schema.json` | `reaper.stream-graph.v1` | bounded typed flow graph | specified |
| `macro_expansion.v1.schema.json` | `reaper.macro-expansion.v1` | macro expansion provenance and hygiene | specified |
| `incremental_build.v1.schema.json` | `reaper.incremental-build.v1` | content-addressed build dependency graph | specified |
| `hollow_value.v1.schema.json` | `reaper.hollow-value.v1` | reason-carrying absence value | specified; reference library module added |
| `task_scope.v1.schema.json` | `reaper.task-scope.v1` | structured task scope and bounded channel descriptors | specified; scheduler not implemented |

## Contract discipline

- These schemas are additive successor contracts. They do not replace Semantic Core v1, Typed AST v1 or `reaper.ir.v1`.
- JSON Schema checks shape only. Reaper-owned validators must enforce cross-record invariants, CFG dominance, type/effect consistency, resource ceilings and deterministic ordering.
- A contract becomes implemented only after producer, consumer, verifier, fixtures and CI are present.
- Keep source identity and spans intact through AST, lowering, macro expansion, diagnostics and debugger events.
- Use one semantic rule across reference runtime, VM and every backend that advertises support.
