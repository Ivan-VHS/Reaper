# NEXT-10 — Reaper lexer C17 integrity recovery

**Task:** `reaper-lexer-c17-integrity`  
**Repository:** `Ivan-VHS/Reaper`  
**Base revision:** `76a8f0a9de321790546bca47cc335a4c846586f6`  
**Branch:** `fix/reaper-lexer-c17-integrity-2026-12-20`  
**Primary workstream:** Language Engineering  
**Primary language:** Reaper; C17 implementation anchor  
**Status:** implementation staged for CI validation

## Ten-stage rolling forecast

| # | Stage / outcome | Dependency and reason | Evidence / acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Inspect the lexer, token ABI, tests, build target and mandatory repository policy. | Establish the actual contract before changing source. | Read `AGENTS.md`, Continuity Doctrine, language profile, workstream router, C17 bridge, lexer header, CMake target and lexer tests. | A local failure may be pre-existing on the protected base; compare exact source revisions. | High | Verified |
| 2 | Consolidate the lexer implementation helpers to one definition per responsibility. | The current source contains duplicate helper definitions and obsolete implementations. | Exactly one C17 definition remains for append, error, identifier and operator helpers; strict compile has no redefinition errors. | Preserve the newer bounded-token implementation and the public token ABI. | High | Ready |
| 3 | Align every token append call with the current byte-span API. | The word-form RFS operator uses an obsolete argument list; duplicate offset parameters are not part of `ReaperToken`. | All calls match the bounded helper signature; byte ranges remain source-relative and decoded string payloads remain unchanged. | String payload length differs from source byte span for escaped strings; preserve separate payload and source-span lengths. | High | Ready |
| 4 | Remove dead string bookkeeping and duplicate public function bodies. | The lexer has a dangling assignment and duplicate exported definitions. | One `reaper_tokens_free` and one `reaper_token_kind_name`; no undeclared `string_end`. | Do not change exported names or token-kind mapping. | High | Ready |
| 5 | Consolidate the native lexer test translation unit and restore its actual token-span field names. | The test file contains duplicate functions and two `main` definitions, plus stale member names. | One main, unique test functions, `byte_start/byte_end` assertions, all existing coverage retained. | Keep the unique surface-syntax and RFS operator regression cases. | High | Ready |
| 6 | Run the strict C17 lexer target on Linux and Windows. | Compilation is the first post-change gate. | GitHub Actions native configure/build succeeds on supported runners. | If another source failure appears, isolate it without weakening warning or test policy. | Medium | Predicted |
| 7 | Run focused lexer tests and the full CTest suite. | A clean compile is not sufficient evidence of behavior. | `native-lexer` passes; full required test suite returns exact status. | Large token-boundary fixtures may expose runtime or time-budget issues; retain finite test limits. | Medium | Predicted |
| 8 | Re-run the broader Reaper language checks and inspect the failing CI lineage. | Verify parser/IR/VM compatibility beyond the lexer unit. | Syntax, source-span, IR/VM parity and Python checks pass on the new head. | Other pre-existing failures may remain unrelated; report them separately. | Medium | Predicted |
| 9 | Review the final diff, ownership boundary and evidence record. | Required before requesting maintainer review. | Task manifest and this NEXT-10 record are present; no ABI/schema or semantics change is introduced. | If tests require a contract change, split that work into a separate proposal. | High | Predicted |
| 10 | Keep the PR reviewable and refresh the next ten stages from CI results. | Main is protected; review and checks remain authoritative. | Focused PR is open, current-head CI is green, and remaining blockers are explicit. | Do not merge, bypass checks or claim a platform pass without current evidence. | High | Predicted |

## Known / Inferred / Unknown

### Known
- The Reaper token structure exposes `byte_start` and `byte_end`; the lexer header is the source of truth for this ABI.
- The default build uses C17 with strict warning flags and compiles `src/lexer.c` into the native frontend.
- The existing base revision contains duplicate helper/public function definitions, an undeclared `string_end` assignment and an obsolete argument list for the `<-root` / `^core` lexer path.
- The current lexer test file contains duplicate test functions and two `main` functions, and accesses removed token-span member names.
- A Reaper #991 C17 run exposed the lexer compilation failure; its branch's lexer blob SHA was compared with `main` and was identical.

### Inferred
- Removing the stale duplicate blocks and aligning calls to the existing token ABI should restore compilation without changing lexical semantics.
- Existing lexer fixtures should retain the intended language behavior once the test harness compiles.

### Unknown
- Whether Linux and Windows runners reveal additional errors after the initial compiler failures are removed.
- Whether all parser/IR/VM and Python checks pass on the corrected revision.
- Whether unrelated Reaper #991 checks remain red after this focused repair is available for review.

## Delivery and evidence rule

Do not mark the work fully verified until current-head native C17 build, lexer tests, and the required repository checks have completed. Report the exact commit and check results; keep unrelated failures separate.
