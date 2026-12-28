# Reaper 2026 Trends Pack — Adoption Map

**Status:** first adoption increment; not a claim of full trend-pack implementation.
**Owner:** Reaper Language Engineering. **Native implementation anchor:** C17. **Delegated low-level owner:** Pytyliki.

## Intake assessment

The uploaded archive contains 55 `.rpr` files of 200 lines each. They repeat a shared illustrative structure (same imports, state fields, eleven similar flows, policy checks and decorative panel composition). The files are useful as a trend vocabulary, but they do not demonstrate 55 executable Reaper modules, compiler bindings, runtime behavior, ABI compatibility or tests. The repeated bodies were not copied into the language core.

The complete list is preserved in `language/trends-2026-adoption.v1.json` and validated by `schemas/reaper.trends-2026-adoption.v1.schema.json`. A source anchor means related infrastructure exists; it does **not** mean the complete proposal is implemented.

## First executable slice: `codec-var`

This increment adds canonical, allocation-free ULEB128 encode/decode for `uint64_t`:

- public C17 API: `include/reaper/varint.h`;
- implementation: `src/varint.c`, linked as a public static dependency of `reaper_core`;
- native regression coverage: `tests/test_varint.c`;
- strict checks for output capacity, truncation, non-canonical encodings and 64-bit overflow;
- failure leaves output parameters and undersized output buffers unchanged.

This is a native library API, not yet a Reaper source-level standard-library builtin and not a claim that every backend exposes varint operations.

## Ownership and maturity

| Disposition | Count | Meaning |
|---|---:|---|
| Native slice | 1 | `codec-var`: implemented and focused-tested. |
| Integrated slice | 4 | `effect-row`, `cap-affine`, `proof-ir` and `type-solve`: connected through the v1 semantic-security pipeline and C17 admission gate. |
| Foundation only | 17 | Related Reaper infrastructure exists; the named trend is not complete. |
| Delegated | 7 | Reaper owns request/policy boundaries; Pytyliki owns the low-level native mechanism. |
| Planned | 26 | No executable implementation is claimed from the supplied example. |

The four linked trends now have `integrated-slice` status. This means executable Reaper/native contracts exist, while the existing `.rpr` grammar and every backend are not yet promoted to full support.

## Complete 55-trend register

| # | ID | Owner | Status | Integration note |
|---:|---|---|---|---|
| 01 | `effect-row` | reaper | foundation-only | Current effect registries are coarse; row polymorphism and source-level rollback are not implemented. |
| 02 | `cap-affine` | reaper | foundation-only | Scoped, revocable host grants exist; affine ownership and zero-copy lease semantics do not. |
| 03 | `replay-log` | reaper | foundation-only | Execution tracing exists; deterministic event capture/replay is a separate feature. |
| 04 | `proof-ir` | reaper | foundation-only | Typed IR and type checks exist; refinement proof objects and proof-carrying lowering do not. |
| 05 | `wasm-cell` | reaper | planned | Requires a versioned component adapter, admission policy and sandbox conformance. |
| 06 | `arena-epoch` | reaper | foundation-only | Native memory primitives exist; epoch-tagged source lifetimes are not compiler-enforced. |
| 07 | `actor-lease` | reaper | foundation-only | Actor-oriented host surface exists; lease expiry, credit accounting and supervision bounds need implementation. |
| 08 | `query-fuse` | reaper | planned | Needs a query IR, fusion passes and allocation/semantic parity tests. |
| 09 | `tensor-tile` | pytyliki | delegated | Reaper owns typed requests; ISA/NPU kernels and bank-conflict controls belong to Pytyliki. |
| 10 | `agent-fence` | reaper | foundation-only | Capability and host-dispatch surfaces exist; an agent-specific fence and audit digest are not complete. |
| 11 | `crdt-delta` | reaper | planned | Needs a versioned CRDT model and convergence/property tests. |
| 12 | `txn-saga` | reaper | planned | Needs durable compensation, crash recovery and idempotent retry semantics. |
| 13 | `schema-evo` | reaper | planned | Needs versioned migration plans, compatibility checks and rollback gates. |
| 14 | `trace-span` | reaper | foundation-only | Trace foundations exist; span parenting and bounded attribute contracts do not. |
| 15 | `chaos-fault` | reaper | planned | Needs replayable fault schedules and an executable injection harness. |
| 16 | `sec-taint` | reaper | planned | No source-level taint lattice or refinement gate is currently established. |
| 17 | `gc-pin` | reaper | foundation-only | FFI boundaries exist; pinning leases and relocation guarantees need runtime ownership enforcement. |
| 18 | `simd-lane` | pytyliki | delegated | Reaper owns target policy; lane widths, ISA dispatch and native kernels belong to Pytyliki. |
| 19 | `kv-epoch` | reaper | planned | Needs a key-value storage contract and explicit snapshot conflict semantics. |
| 20 | `net-quic` | reaper | planned | A generic network effect does not provide QUIC transport support. |
| 21 | `auth-paseto` | reaper | planned | Needs token-profile typing, key lifecycle and independent security review. |
| 22 | `cron-drift` | reaper | planned | Needs clock injection, drift rules and deterministic scheduler tests. |
| 23 | `diff-patch` | reaper | foundation-only | AST diff support exists; bounded patch application and conflict-safe writes need implementation. |
| 24 | `cache-sieve` | reaper | planned | Needs workload-defined admission and eviction behavior with benchmarks. |
| 25 | `lock-cohort` | pytyliki | delegated | Native lock algorithms and starvation guarantees belong to Pytyliki. |
| 26 | `pipe-back` | reaper | planned | Needs explicit buffer, cancellation, error and backpressure semantics. |
| 27 | `codec-var` | reaper | native-slice | C17 ULEB128 uint64 encode/decode with canonicality, bounds and overflow checks is implemented in this increment. |
| 28 | `gpu-graph` | pytyliki | delegated | Reaper owns graph/resource contracts; GPU submission and target memory lifetimes are delegated. |
| 29 | `lang-macro` | reaper | planned | A schema anchor is not an expander; hygienic expansion, provenance and recursion bounds remain open. |
| 30 | `type-solve` | reaper | foundation-only | Type foundations exist; complete unification and occurs-check behavior is not claimed. |
| 31 | `lint-rule` | reaper | foundation-only | Diagnostic infrastructure exists; incremental invalidation and suppression scopes need implementation. |
| 32 | `fuzz-seed` | reaper | planned | Needs a deterministic property-testing capsule and minimized-corpus workflow. |
| 33 | `bench-stat` | reaper | foundation-only | Latency ranking exists; reproducible percentile/MAD reports need separate implementation. |
| 34 | `dep-sieve` | reaper | foundation-only | Package tree foundations exist; signed provenance allowlists and resolver enforcement are not established. |
| 35 | `env-hermit` | reaper | foundation-only | Environment configuration exists; hermetic build isolation needs build-system enforcement. |
| 36 | `io-uring` | pytyliki | delegated | Completion-queue I/O is a bounded native mechanism and belongs behind Pytyliki/host contracts. |
| 37 | `mmap-guard` | pytyliki | delegated | Mapping, alignment and host permissions are native mechanisms; Reaper can only request them. |
| 38 | `orch-dag` | reaper | foundation-only | Plan representation exists; durable scheduling, idempotency and crash recovery do not follow from it. |
| 39 | `rag-chunk` | reaper | planned | Needs a versioned chunk format and trust-boundary tests. |
| 40 | `eval-gate` | reaper | planned | Needs explicit metrics, uncertainty handling and evidence-backed threshold semantics. |
| 41 | `prompt-pin` | reaper | planned | Needs content-addressed template records and a reviewed migration policy. |
| 42 | `vec-quant` | reaper | planned | Needs a versioned numeric format and precision/parity tests. |
| 43 | `edge-kv` | reaper | planned | Needs a storage owner, sync cursor rules and conflict semantics. |
| 44 | `stream-cdc` | reaper | planned | Ordering, retention and replay guarantees need a separate event contract. |
| 45 | `sql-plan` | reaper | planned | Needs a relational plan model, cost semantics and a plan verifier. |
| 46 | `ui-signal` | reaper | foundation-only | Native UI runtime exists; fine-grained dependency tracking and invalidation are not claimed. |
| 47 | `layout-flex` | reaper | foundation-only | Layout primitives exist; a responsive constraint solver remains open. |
| 48 | `a11y-tree` | reaper | planned | Needs semantic control metadata and platform accessibility conformance. |
| 49 | `i18n-icu` | reaper | foundation-only | Locale tags exist; ICU message/plural compilation and locale-data packaging do not. |
| 50 | `bin-repro` | reaper | planned | Needs pinned toolchain/input manifests and binary reproducibility checks. |
| 51 | `abi-check` | pytyliki | delegated | Reaper DABI64 framing exists; target-specific layout auditing belongs to Pytyliki. |
| 52 | `ffi-marsh` | reaper | foundation-only | FFI surfaces exist; zero-copy multi-language marshalling is not implemented. |
| 53 | `vm-jit` | reaper | foundation-only | The bytecode VM exists; trace compilation, tiering and native-code safety gates do not. |
| 54 | `pkg-lock` | reaper | planned | Needs a canonical lock format, authenticated artifact metadata and resolver verification. |
| 55 | `doc-graph` | reaper | planned | Needs symbol extraction, cross-reference indexing and incremental graph validation. |

## Promotion gates

1. A catalogue entry or `.rpr` concept does not create a language keyword, builtin, backend or capability grant.
2. Reaper owns language meaning, typed requests and effect/capability policy. Pytyliki owns generic CPU/ISA/memory/device mechanisms. DAK owns OS/kernel/device integration. Domain algorithms stay in their domain repositories.
3. Discovery never executes imported source. External adapters remain disabled until their ABI, resource budget, authorization, negative tests and target evidence are independently qualified.
4. A proposal moves beyond `foundation-only` only after source implementation, positive/negative/boundary tests and fresh CI evidence for its declared target.

## Verification

Focused C17 source-level check:

```sh
cc -std=c17 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror -I include src/varint.c tests/test_varint.c -o test_varint
./test_varint
```

CMake registers `native-reaper-varint-canonical-codec` when `REAPER_BUILD_TESTS=ON`. The focused test does not replace repository-wide `make verify-all` or target-specific backend qualification.
