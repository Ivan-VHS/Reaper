# Reaper — application consolidation standard v1

**Status:** repository-specific integration contract and implementation gate. This document records the current application shape and defines how existing working parts become one coherent product without inventing backend parity.

## Product boundary

Reaper is the unified programming-language workbench: canonical .rpr semantics, compiler/front-end pipeline, reference execution, IR/VM, tooling and first-party applications.

Consolidation means one user journey, shared contracts and clear module ownership. It does not mean merging unrelated repositories, rewriting working subsystems, or creating a generic `utils` layer.

## Unified application model

- **Source and language core:** `.rpr`/`.ka` → lexer → parser → semantic checks → typed representation / IR. Keep one canonical semantic path.
- **Application fabric:** Use the existing `reaper/apps/manifest.json`, `app_run` and `python -m reaper apps ...` registry for bounded first-party JSON applications. Do not create a second registry or dispatch mechanism.
- **Execution surfaces:** The Python reference runtime is the behavioral reference; VM and C17/native paths qualify only the subsets explicitly covered by their conformance tests.
- **User surfaces:** CLI/REPL, Reaper Studio, LSP and DAP are adapters over shared language services, not independent implementations of language behavior.
- **Evidence and release:** Conformance corpus, diagnostics, build/test outputs and feature matrix decide what is supported.

## Canonical user workflows

1. Discover: `python -m reaper apps list` / `apps describe <id>`.
2. Validate: `python -m reaper --check FILE.rpr` and application input validation.
3. Execute: `python -m reaper FILE.rpr` or the registered `apps run` path.
4. Inspect: diagnostics, profile and structured JSON result are returned through the same command envelope.
5. Promote: add conformance cases before enabling a construct in another backend.

## Shared contracts

- One canonical grammar and semantic core; profiles change spelling/file selection only.
- Stable `RPR-*` diagnostics with source identity and spans; no free-form per-tool error styles.
- Versioned JSON request/result envelopes; bounded input/output and deterministic error behavior.
- Explicit effects and capabilities; native FFI remains opt-in and trusted-library only.
- No invented grammar or second app runtime.

## Entry points

- `python -m reaper` — canonical CLI and REPL entry.
- `python -m reaper apps ...` — first-party app suite (already implemented).
- `reaper-studio` / `python reaper_desktop.py` — desktop front end.
- `python -m reaper lsp` and `python -m reaper dap` — editor protocols.

## State and lifecycle

Compiler caches are content-addressed and invalidated by source/semantic revisions. User workspace state remains separate from compiler state. App handlers receive explicit inputs and must not read ambient state unless their declared contract allows it.

## Error and diagnostic contract

Keep lexer/parser/semantic/runtime/app errors in the diagnostic catalog. A single failure envelope carries stable code, phase, source span, severity, message, help and cause; human and JSON renderers consume that record.

## Security and side-effect boundary

No app handler may silently gain network, shell, filesystem traversal, native loading or hardware access. Capability acquisition is explicit, bounded and auditable. Preserve existing safe file-output and resource-limit rules.

## Verification baseline

- `python -m unittest tests.test_apps -v`
- `python -m reaper apps list`
- `python -m reaper --check examples/flow.rpr`
- `make verify-all`
- Run backend-specific conformance tests before claiming parity.

## Explicit non-goals and unqualified capabilities

- Full C17 parity for the complete .rpr language.
- Self-hosting compiler/toolchain.
- General dynamic plugin loading through app_run.
- Runtime semantics inferred from syntax that merely parses.

## Implementation sequence

1. Inventory current app handlers, manifests, front ends and tests; map each public action to one owner.
2. Consolidate duplicated validation/rendering behind existing diagnostics and JSON boundaries without changing app semantics.
3. Add workflow-level conformance scenarios spanning CLI, app_run and Studio service calls.
4. Add differential tests for Python reference, VM and each qualified native subset.
5. Retire redundant wrappers only after invocation and output parity are proven.

## Acceptance gate

The application is consolidated only when every advertised operation has one owner, one versioned request/result contract, deterministic error behavior, an explicit state/side-effect policy, tests at the module and end-to-end workflow boundaries, and documentation generated from the actual supported entry points. A manifest or architecture document alone is not evidence that a runtime feature has been implemented.
