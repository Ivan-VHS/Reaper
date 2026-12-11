# NEXT-10 — Reaper Semantic Novelty Engine SNE-12 v1

**Task:** introduce twelve bounded, versioned language capabilities as one coherent library and native C17 contract and scoring surface.  
**Branch:** feat/semantic-novelty-engine-v1  
**Base:** main at 5bc613ade5c9d561745d9ced99a6746120b54d11  
**Primary workstream:** Language Engineering  
**Primary language:** Reaper (.rpr); supporting implementation/test languages: C17 and Python.

## Known / Inferred / Unknown

- **Known:** Reaper already has an executable Workframe planner (60 stable kinds, bounded creation and autoscaling) with reference-runtime tests; it is reused rather than duplicated.
- **Known:** DAK desktop/window and process/service operations are host-owned, capability-gated boundaries. A Reaper contract cannot create an OS window or spawn a service by itself.
- **Known:** Reaper's C17 policy requires a meaningful native C implementation anchor, regression coverage and one task manifest for executable-source changes.
- **Known:** the C17 anchor compiles locally with GCC using strict warnings as errors; its focused tests pass.
- **Inferred:** one importable Reaper standard-library module with versioned result records is narrower and safer than adding twelve global reserved words to the grammar.
- **Unknown:** complete interpreter and repository CMake/CTest integration cannot be confirmed until CI runs against the branch; the container could not resolve GitHub for a local clone.
- **Unknown:** DAK host adapters and native Reaper compiler lowering for all new constructs are outside this task and require separate parity evidence.

## Ten-stage rolling horizon

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect AGENTS, language ownership, Workframe, DAK host boundaries and tests | Existing docs/source and branch HEAD recorded | Search excerpts may be stale; branch contents are authoritative | High | Verified |
| 2 | Freeze semantics for the twelve names and define safety boundaries | One versioned catalog; explicit formulas, bounds and rejection behavior | Ambiguous names could invite hidden inference; define only explicit caller-driven behavior | High | Verified |
| 3 | Implement the Reaper reference module and reuse Workframe | 12 unique entries; Workframe calls delegate to its existing module; host actions remain declarative | Import resolution and runtime syntax need CI verification | Medium | Implemented; CI pending |
| 4 | Implement C17 semantic anchor | Window/service lifecycle validators, typed zero, pain/confidence, predicates, stable dedup, fixed-size Suslik cache, persona blend, taste and price stress; no heap or host I/O | Integer overflow/rounding and forged state; bounded input contracts and negative tests | High | Verified locally |
| 5 | Integrate C library, public header and native tests in CMake | Static target linked through reaper_core; C test target appears in CTest | Existing root target graph; verify configure/build/CTest in CI | Medium | Implemented; CI pending |
| 6 | Add Reaper regression suite | Positive, negative, malformed, lifecycle and boundary cases for all 12 features | Interpreter feature gaps may surface; fix module/test behavior, not fake expectations | Medium | Implemented; CI pending |
| 7 | Check determinism, resource ceilings and host capability handling | Stable duplicate ordering, 64-entry Suslik cache, bounded lists, no speculative execution or unapproved effects | Host adapter semantics remain separate; do not widen scope to DAK implementation | High | Implemented; CI pending |
| 8 | Add example, formal contract and maturity notes | Example imports module; docs distinguish reference runtime from native C and host operations | Avoid claiming native compiler parity | High | Implemented |
| 9 | Build, run focused tests and inspect full PR diff | Native test binary passes; Python reference tests and full configured CTest pass in CI | No local clone/network; rely on branch CI, report absent checks explicitly | Medium | Ready |
| 10 | Open focused PR and review CI/evidence before merge | PR targets protected main; no direct main mutation; merge only after normal checks/review | Required checks or reviewer may be pending | High | Ready |

## Execution notes

- The SNE catalog uses stable IDs SNE-01…SNE-12 and schema IDs reaper.*.v1.
- SNE-09 (Suslik) stores completed values supplied by the caller; it does not speculate by running code.
- SNE-10 consumes only an explicit five-axis presentation profile; it does not infer personality or sensitive traits.
- Native window creation and process service control are not implemented in this repository change. Reaper validates request/state contracts and DAK remains the host owner.
- Local C verification command:

  cc -std=c17 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror -Iinclude src/semantic_features.c tests/test_semantic_features.c -o semantic-features-tests && ./semantic-features-tests

- Full CMake and Python integration results must be filled from actual branch CI; do not infer them from the standalone C test.
