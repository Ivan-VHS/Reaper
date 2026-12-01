# Reaper conformance corpus

This directory contains versioned, machine-readable fixtures governed by `reaper.semantic-core/v1`.

The normative rules live in [Semantic Core v1](../docs/REAPER_SEMANTIC_CORE_V1.md) and `language/semantic_core.v1.json`. The corpus verifies only declared fixture support; it is not a whole-language coverage percentage or a claim of full native parity.

## Run

Validate requirement-to-fixture links and exercise the validator itself:

```sh
node tools/validate_conformance_traceability.mjs
node --test tests/conformance-traceability.test.mjs
```

Run the executable conformance corpus:

```sh
python -m unittest tests.test_conformance -v
```

The test harness runs every fixture on the tree-walk compatibility implementation and the bytecode VM, checks normalized AST/IR golden snapshots where provided, and compiles/runs fixtures whose manifest explicitly marks native support.

## Fixture policy

- IDs are stable and descriptive; do not recycle an ID for a different behavior.
- Every behavior has positive and negative cases where meaningful.
- Native support is explicit per fixture. Unsupported cases must include a reason; unsupported is not a test failure.
- AST/IR snapshots deliberately omit token objects in the first seed. Source-span and typed-AST golden formats require their own versioned contract.
- The seed suite is not a whole-language coverage percentage. Expand it by semantic feature and boundary, not by counting files.
- A behavior change requires a specification update and an intentional golden update in the same reviewed change.

The Python test harness is a temporary migration tool. The long-term conformance suite must be runnable from Reaper-authored tooling without requiring Python.
