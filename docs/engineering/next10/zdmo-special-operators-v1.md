# ZDMO Special Operators — NEXT-10 Forecast

**Task:** `zdmo-special-operators-v1`  
**Repository:** `Ivan-VHS/Reaper`  
**Branch:** `feat/zdmo-special-operators`  
**Primary workstream:** Language Engineering  
**Status:** Implementation committed in branch; automated verification and CI evidence still pending.

## Known / Inferred / Unknown

**Known**
- Reaper has a Python lexer/parser, reference tree-walk runtime, canonical stack IR and bytecode VM.
- Reaper also has an independently scoped C17 lexer and expression parser, a native AOT scalar subset, and a tracked heap ledger.
- The grammar already treats reserved catalogue tokens as non-executable until a parser/runtime contract is added.
- The repository builds its C17 core through CMake and registers C tests with CTest.

**Inferred**
- ZDMO's correct shared boundary is four typed operator contracts with declared effects/ownership, not an unrelated language subsystem per glyph.
- Tree-walk and VM can share one implementation kernel while the C17 core exposes a separate bounded ABI.

**Unknown**
- Whether the current CI matrix passes the branch on all supported platforms and C compilers.
- Whether formatter, LSP and debugger metadata need explicit ZDMO registrations beyond the parser spans and VM member opcode.
- Whether native AOT should later add general managed wrapper values or keep medal/Obscura operations on the managed runtime.

## Ten-stage horizon

| # | Outcome | Dependency / reason | Acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Inspect grammar, lexer, IR, VM, runtime, memory ledger and native backend | Establish real implementation boundaries before editing | Existing source and API contracts read; branch created from `main` | Repository file movement; refetch exact paths | High | Verified |
| 2 | Freeze ZDMO semantics and common-denominator contract | Avoid ambiguous operator meanings | Four rules, types, effects, ownership, backend coverage documented in JSON and Markdown | Semantics may collide with reserved prefix `--`; preserve infix/prefix distinction | High | Implemented; review pending |
| 3 | Add atomic lexemes, grammar productions, map literals and member access in Python | Required before AST/runtime execution and valid ZDMO metadata specs | Lexer/parser tests recognize all glyphs, list/map literals and `value.member` | Three-character sigil may be swallowed by catalogue logic; explicit match precedes it | High | Implemented; CI queued |
| 4 | Implement reference runtime, VM lowering and tracked wrapper lifetimes | Runtime must be deterministic across engines | Tree-walk/VM parity; bounded pool releases on expiry/run teardown | Root-tracing or cleanup mistakes; add negative and heap tests | Medium | Implemented; CI queued |
| 5 | Add C17 lexer/parser and independent C17 semantic core | Native implementation anchor and explicit allocator boundary | C17 tests cover numeric, medal record, quota, TTL and release paths | Strict compiler warnings and integer overflow corner cases | Medium | Implemented; CI queued |
| 6 | Lower numeric operators through native AOT | Preserve exact semantics in the supported scalar subset | Generated C17 compiles and returns expected i64 results | Wrapper values are outside the current native representation; reject them explicitly | Medium | Implemented; CI queued |
| 7 | Run focused Python and native tests, then full CMake/CTest suite | Turn source changes into executable evidence | `python -m unittest tests.test_zdmo tests.test_engine_parity tests.test_native_compiler`; CMake build and CTest pass | Existing unrelated baseline failures; isolate regressions and report them | Medium | Running in GitHub Actions; results pending |
| 8 | Repair diagnostics, formatter/LSP support and conformance manifests | Make the syntax discoverable and predictable in tools | Source spans, completion/format round-trips and conformance metadata updated | Tooling APIs may not expose operator tables centrally | Medium | Implemented; CI queued |
| 9 | Review ABI, heap ownership, overflow, compatibility and backend rejection behavior | Harden before merge | Sanitizer or strict-warning native build; no silent backend fallback | Cross-platform allocator differences; keep contract bounded and testable | Medium | Predicted |
| 10 | Inspect final diff, CI runs and produce the merge-ready change | Close the implementation loop | PR checks green; changed paths and unsupported features listed accurately | CI permissions or required checks may block; report blocker evidence | Medium | Predicted |

## Execution evidence

The branch now contains the semantic contract, Python frontend/runtime/VM and typechecker changes, map-literal support, LSP/formatter integration, C17 frontend and core API, native i64 lowering, tests and documentation. GitHub Actions has queued Python CI, native C17 build/tests and PR preflight for the current branch head. No completed test result has been reported yet; the next gate is to diagnose any CI failures and rerun the affected checks.
