# Reaper conformance corpus

This directory contains versioned, machine-readable fixtures governed by `reaper.semantic-core/v1`.

The normative source-language rules live in [Semantic Core v1](../docs/REAPER_SEMANTIC_CORE_V1.md) and `language/semantic_core.v1.json`. The source-language corpus verifies only declared fixture support; it is not a whole-language coverage percentage or a claim of full native parity.

## Source-language seed suite

Validate requirement-to-fixture links and exercise the validator itself:

```sh
node tools/validate_conformance_traceability.mjs
node --test tests/conformance-traceability.test.mjs
```

Run the executable source-language seed corpus:

```sh
python -m unittest tests.test_conformance -v
```

The existing harness runs fixtures on the tree-walk compatibility implementation and bytecode VM, checks normalized AST/IR golden snapshots, and compiles/runs only fixtures whose manifest explicitly marks native support. The Game Forge registry, 101-stage roadmap catalog, game-logic fixtures and game-native-mechanisms fixture are native-unsupported because their imported list/catalog surface is outside the current scalar AOT subset. The System Runtime host-operation registry has a separate native C17 regression; its fake adapter does not access physical devices. These fixtures verify only their Reaper contracts, not native platform execution.

## Plan IR v1 suite

The policy/planning interchange contract is separate from the source-language grammar and from `reaper.ir.v1`.

```sh
node tools/plan_ir_conformance.mjs
node --test tests/plan-ir-conformance.test.mjs
```

The Plan IR corpus covers valid plans, dependency identity/references/cycles, lifecycle transitions, ABI consistency, no-allocation budgets, stable diagnostics, deterministic canonical JSON and stable topological ordering.

## Fixture policy

- IDs are stable and descriptive; do not recycle an ID for a different behavior.
- Every behavior has positive and negative cases where meaningful.
- Native support is explicit per fixture. Unsupported cases must include a reason; unsupported is not a test failure.
- AST/IR snapshots deliberately omit token objects in the first source-language seed. Source-span and typed-AST golden formats require their own versioned contract.
- A behavior change requires a specification update and an intentional golden update in the same reviewed change.
- The source-language Python harness remains a migration tool. The long-term source-language suite must be runnable from Reaper-authored tooling without requiring Python.
