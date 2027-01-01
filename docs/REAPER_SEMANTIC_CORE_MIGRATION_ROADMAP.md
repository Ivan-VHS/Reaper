# Reaper Semantic Core migration roadmap

**Baseline:** `reaper.semantic-core/v1`  
**Policy:** Reaper owns language semantics and compiler source; Python/C17 compatibility code is transitional. Pytyliki owns the long-term native execution counterpart and versioned host ABI.  
**Status rule:** a component is complete only when its acceptance evidence passes on a clean checkout.

This ledger maps the fifteen architecture steps to the actual repository state found during the Semantic Core v1 work. It is intentionally conservative: source files and design documents are not completion evidence by themselves.

## 1. Status of the fifteen steps

| # | Workstream | Repository state | Remaining acceptance gate |
|---:|---|---|---|
| 1 | Semantic Core | **Baseline added** in `docs/REAPER_SEMANTIC_CORE_V1.md` and `language/semantic_core.v1.json` | Expand formal rules for all syntax, memory, effects, modules and concurrency; version changes |
| 2 | Python demotion | **Policy corrected**: Python is an executable compatibility oracle, not normative authority | Remove Python from production/build path after Reaper/Pytyliki parity |
| 3 | Reaper IR | **Experimental multi-block/function slice added**: verified `reaper.ir.v1` now carries an optional function table plus array, argument and direct-call instructions; `each`, `match`, `defer`, `break` and `continue` lower into the shared CFG | Expand source identity/spans, typed operand/effect contracts, dominance/SSA and branch-sensitive optimization; qualify VM/native semantics with CI and differential fixtures |
| 4 | Golden tests | **Seed expanded**: AST/IR goldens, tree-walk↔VM outputs/errors, call order, short-circuit and native-subset runs | Expand token/span/typed-AST/IR/diagnostic/resource/side-effect vectors across the grammar |
| 5 | Self-hosting | **Partial, end-to-end v2 slice added**: Reaper-authored `each`/`match`/`defer`/`craft` frontend and semantic checks lower to verified shared IR, then execute in the Reaper VM and emit x86-64 System V assembly | Extend lexical scopes, function values/closures, richer types/effects and canonical source maps; prove bootstrap with clean multi-stage builds |
| 6 | Bootstrap compiler | **Preflight only**: `scripts/bootstrap_check.py` exists; not a self-hosting bootstrap chain | Reaper 0 → Reaper 1 → Reaper 2 clean, deterministic rebuild and stage agreement |
| 7 | Reaper VM | **Partial**: bytecode assembler and stack VM exist | Remove Python runtime-host dependency; own execution, memory, error, resource and scheduling contracts |
| 8 | Type system | **Partial**: conservative typechecker, partial Typed AST producer, generic/trait metadata and v1 source effect inference over known builtins, functions, selected callbacks and pipeline calls | Extend Typed AST/resolution over the grammar; close imports, dynamic dispatch, source ownership/lifetimes and effect/backend parity with conformance evidence |
| 8a | Resource ownership / borrowing | **Partial**: flow checker for registered resource handles and runtime Region/RegionReference scopes; move/release/leak/branch/loop diagnostics | Extend borrow/lifetime analysis through all expressions, calls, imports, exceptional exits, IR and native backends; add proof of resource/backend parity |
| 8b | Refinement / dependent-style contracts | **Partial**: bounded refinement evaluator and value-bound witnesses; no arbitrary dependent type syntax | Version a restricted refinement grammar, normalize predicates, link witnesses to Typed AST/IR and prove bounds through each supported backend; unrestricted dependent types remain out of scope |
| 8c | Dynamic calls | **Partial**: registered symbol/signature/type/result/ownership/effect contracts and fail-closed host registry | Route every host/plugin/FFI entry through a single admission API; resolve imported signatures and prove adapter parity |
| 8d | Imported effect closure | **Partial**: resolved module graph, exported signatures, per-module diagnostics and transitive effect closure | Integrate resolver/cache identities and imported type/effect contracts in Semantic Core, VM and native backend |
| 8e | Native effect enforcement | **Partial**: source-level inference plus DAK kernel operation/right ledger and Pytyliki resource handle ABI | Route every privileged operation on every target through host capability admission; no source annotation may grant authority |
| 9 | Package system | **Not started**: no `reaper.toml`, lockfile or package-manager module found | Deterministic dependency resolution, lockfile, local cache, registry protocol, signature/provenance and offline mode |
| 10 | LSP | **Present, partial**: stdio LSP and language service exist | Semantic Core-backed resolution/types, incremental document model, robust completion/rename/definition and UTF-16/byte-span parity |
| 11 | Pass invariants | **Partial**: the Python stack-IR verifier checks structural constraints | Typed-IR verifier contracts and invariants for every lowering/optimization/backend pass |
| 12 | Multi-backend compiler | **Experimental shared-IR consumers expanded**: C17 source emission, Reaper-authored VM v2 and x86-64 System V GAS source emission share verified `reaper.ir.v1`; assembly still requires a host assembler/linker and is not an object writer | Generalize target-independent machine IR, native object/relocation/link contracts, target ABIs and explicit per-feature conformance; add architectures only after qualification |
| 13 | Formal specification | **Initial v1 added**: Semantic Core plus exact implemented .rpr grammar/lexer profile | Complete normative type/effect, module, memory and concurrency chapters; standardize ASCII-only source identifiers, UTF-8 string/comment handling and integer overflow |
| 14 | Conformance suite | **Seed added**: current tree-walk, VM and native fixture runners are wired into CI | Large feature-complete suite, source-map/diagnostic/side-effect checks and independent implementation certification |
| 15 | Mature ecosystem | **Partial infrastructure exists**: VM, LSP, DAP, formatter, Studio, native AOT and offline-first source package tooling v1 | Runtime package import integration, signed publishing, stable profiler, incremental builds and Reaper-native tooling |

## 2. Execution order

### P0 — semantic stability

1. Freeze lexical, name-resolution, evaluation-order, mutability and error-class rules; the implemented grammar and lexer boundary are now recorded in [Grammar v1](REAPER_LANGUAGE_GRAMMAR_V1.md).
2. Complete source identity and `Span`: UTF-8 byte offsets as canonical coordinates, explicit UTF-16 editor projection, line-index/source-map fixtures.
3. Extend the initial Reaper-native Typed AST producer from the compiler v1 straight-line subset to all supported expressions/statements. Each expression must carry a type; each name a binding identity; effects and source spans remain explicit. Current resolution is top-level only and spans use bootstrap code-point offsets.
4. Extend the existing `reaper.ir.v1` envelope and one-block compiler output with typed operands, multiple functions/blocks, stable source provenance and target-independent operations.
5. Use the shared verifier before and after every optimization/lowering pass and before VM or native consumption; broaden it to SSA use-def, dominance, effects and multi-block CFG invariants.
6. Grow the conformance corpus by semantic feature and edge case. Differential tests compare return/result, stdout, structured diagnostics, deterministic event order and declared side effects.

**Exit gate:** the tree-walk implementation and VM agree on every fixture they claim to support; all IR producers pass the same verifier; native support is explicit per fixture.

### P1 — native execution and developer workflow

1. Refactor native AOT to consume Typed AST / canonical IR instead of duplicating AST semantic checks. The CLI now exposes `--backend=py|native|auto`; `auto` fallback is explicit and does not hide C compiler or native runtime failures.
2. Move the first native execution contract to Reaper + Pytyliki behind a versioned DABI64 boundary.
3. Separate the VM's execution core from Python-owned host services; define allocator, stack/frame, resource, error and scheduler interfaces before implementing a new GC or scheduler.
4. Integrate Semantic Core resolver/type diagnostics into the existing LSP and DAP; preserve current formatter and editor protocols.
5. Extend package v1 with installed-package import resolution, then add trusted registries, signed provenance and native build artifacts. v1 currently uses strict JSON manifests and offline local path dependencies.

**Exit gate:** clean checkout can resolve and lock local packages offline, verify a reproducible bundle and install it to a content-addressed cache. Runtime import-path integration, backend parity and Python independence remain separate gates.

### P2 — self-hosting and additional backends

1. Extend the existing Reaper-authored lexer → parser → top-level resolver/typechecker → Typed AST → one-block IR → verifier path to full grammar and lexical-scope semantics.
2. Build an independently executable bootstrap compiler and compare consecutive deterministic stages.
3. Establish the backend contract and qualify the Reaper/Pytyliki native backend first.
4. Add LLVM or WASM only as separate conforming backends, each with target ABI, feature and runtime contracts.
5. Consider JIT only after deterministic AOT/VM semantics and debug/source mapping are stable.

**Exit gate:** the compiler rebuilds itself from clean sources in two consecutive stages; outputs are reproducible; every supported backend passes the same conformance corpus.

### P3 — ecosystem maturity

- Macro system with hygienic name resolution and expansion spans.
- Incremental compilation and content-addressed build graph.
- Integrated debugger, profiler, symbol/source map and reproducible diagnostics.
- Official standard library, package registry policy, compatibility policy and release process.
- Reaper-native conformance and migration tooling; retire Python/C17 bootstrap parts only after their specific owners and tests have been replaced.

## 3. Architecture decisions

- **No parallel semantics:** Python, VM, native and future backends do not own separate language definitions.
- **No direct AST-to-backend forks:** backend lowering consumes verified Typed AST/IR contracts.
- **No silent fallback:** unsupported native syntax remains a visible error unless an explicitly selected hybrid mode defines and reports the fallback boundary.
- **No optimization before invariants:** every pass has preconditions, postconditions and semantic preservation fixtures.
- **No bootstrap-by-hash shortcut:** hash equality is useful evidence, but bootstrap completion also requires fixed inputs, pinned toolchain/target metadata, clean rebuilds and successful conformance at each stage.
- **No false coverage metric:** fixture count or native-supported fixture ratio is not a language feature-coverage percentage. Report coverage by feature inventory and tested semantic partitions.
- **Reaper is the implementation language:** Python test/compatibility code is temporary migration scaffolding. New compiler semantics and durable toolchain features move into Reaper-authored sources; native primitives remain behind the Pytyliki ABI.

## 4. Immediate next PRs

1. Typed AST expansion: extend the new verified producer from the current straight-line slice to functions, nested scopes, compound types, effects, branches and loops; preserve spans and reject unsupported semantics explicitly.
2. Canonical IR v1: schema, serializer, verifier, stable diagnostics and golden vectors; keep current Python IR as a legacy adapter during migration.
3. Native AOT integration: consume canonical Typed AST/IR; add negative conformance for every unsupported/different semantic path.
4. Reaper bootstrap: complete statement grammar and canonical AST parity, then resolver and typechecker in Reaper source.
5. Package system design/implementation after module identity and source-map contracts are stable.

This roadmap is a work ledger, not a completion claim. Update its status table with test/CI evidence as each gate passes.
