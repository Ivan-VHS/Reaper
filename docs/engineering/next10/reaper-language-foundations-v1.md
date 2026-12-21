# NEXT-10 — Reaper Language Foundations v1

**Task:** `reaper-language-foundations-v1`  
**Primary stream:** Language Engineering  
**Status:** implementation in progress; branch-local evidence only.

## Known / Inferred / Unknown

### Known
- The normative Reaper v1 grammar and semantic core are versioned.
- The repository already contains generic type descriptors, effect/capability validation, ownership/borrow models, typed AST/IR contracts and Reaper-authored compiler stages.
- These modules have different integration and maturity levels; descriptor validation is not equivalent to production enforcement.

### Inferred
- The highest-value next step is to connect reusable finite algorithms to existing contracts without widening source syntax prematurely.
- Bounded formal analysis can be added independently and verified before compiler integration.

### Unknown
- Whether the new module passes the reference interpreter and C17 CI on all supported operating systems.
- Which deeper type features are ready to become canonical Typed AST/IR operations.
- Whether the existing parser/VM can consume the new abstractions without a versioned IR migration.

## Ten-stage rolling forecast

| # | Outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Add a C17 grammar/type/effect foundation API | Bounded contracts; strict C17 compilation | Stack and cardinality limits; keep all arrays bounded | High | In progress |
| 2 | Verify nullable/FIRST/FOLLOW and LL(1) conflict behavior | Grammar API; positive/negative C regression tests | FOLLOW propagation mistakes; test suffix FIRST explicitly | High | In progress |
| 3 | Add Reaper descriptor-level unification and subtype variance | Existing type descriptors; occurs-check and conflict tests | Recursive substitution cycles; bound depth and reject occurs cycles | Medium | In progress |
| 4 | Add finite-state reachability model checking | Explicit finite state graph; violation/safe/budget-exhausted fixtures | State explosion; hard state and step limits | High | In progress |
| 5 | Reuse effect and ownership contracts without duplicating them | Existing `effects.rpr` and `ownership.rpr`; integration fixtures | Contract mismatch; preserve the existing source-of-truth modules | High | In progress |
| 6 | Integrate C source and native test with CMake/CTest | C17 target and existing test helper; native test passes | Compiler-specific warnings; preserve warning policy | High | Predicted |
| 7 | Add Reaper self-host conformance and Python harness | Reference interpreter; deterministic one-line fixture output | Runtime may expose unsupported syntax/builtin; narrow to v1 grammar | Medium | Predicted |
| 8 | Add CI and contract coverage across supported profiles | CTest + self-host test in CI | CI can be delayed or unavailable; report exact observed run state | Medium | Predicted |
| 9 | Map remaining requested language concepts to maturity gates | Semantic Core, grammar, IR, target matrix | Avoid equating vocabulary/catalogue with executable support | High | Predicted |
| 10 | Promote eligible features into canonical Typed AST/IR only after parity | Verified frontend producer, canonical IR, backend consumers, differential fixtures | Scope broadens too quickly; promote feature-by-feature | Medium | Predicted |

## Delivery rule

Do not mark a stage Verified until the relevant test or integration evidence is observed on the branch. Keep general undecidability claims explicit. A follow-on roadmap may cover higher-kinded/dependent/linear/session types, macros, effects/continuations, parallelism, CTFE, AD, proof assistants, LSP/DAP and target-specific optimization, but each requires an independently testable semantic/backend boundary.
