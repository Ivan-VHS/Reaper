# NEXT-10: Semantic Obligations v1

**Primary stream:** Language Engineering (Reaper owns language semantics and compiler admission policy).  
**Secondary boundary:** C17 native validation anchor; no new language or ABI execution path is claimed.

## Known / Inferred / Unknown

- **Known:** Reaper already has a Plan IR effect declaration/grant check, typed semantic graphs, canonical Typed IR, DABI64 metadata and bounded resource facilities.
- **Known:** Plan IR does not compute transitive effects over resolved function-call graphs or verify resource ownership traces.
- **Known:** The Python tree-walk runtime remains a compatibility/reference implementation; native execution is separately gated.
- **Inferred:** Frontends and lowering passes can provide stable function IDs, call edges, effects, target descriptors, regions and ownership-event traces.
- **Unknown:** No existing canonical producer currently emits a complete CFG-wide ownership trace for every native target and function exit.
- **Unknown:** Target/backend availability and real runtime resource usage cannot be proven by this static contract.

## Rolling forecast

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect language ownership, effect, IR and native-test boundaries | Read AGENTS, workstream/language profiles, Plan IR, Typed IR and CMake target structure | Existing contracts overlap; preserve their ownership | High | Verified — repository sources inspected |
| 2 | Define a bounded versioned semantic-obligation contract | Effect set matches Plan IR; target, budgets, regions and trace semantics are explicit | Avoid claims of full borrow checking or capability minting | High | Verified — API/docs drafted |
| 3 | Implement Python reference verifier | Fixed-point call-graph closure; deterministic summaries; malformed and negative input rejected | Treat recursion and bool/int confusion explicitly | High | Verified — focused unittest suite passes |
| 4 | Implement C17 native verifier | No VLA; bounded arrays; overflow-safe allocation; warning-clean compile | Preserve ABI isolation and bounded table sizes | High | Verified — GCC C17 `-Werror -Wvla` tests pass |
| 5 | Integrate package exports and CMake test target | Imports resolve; CMake builds dedicated static library and CTest target | Do not couple to incomplete native codegen | High | Implemented and inspected in branch; full repository configure pending |
| 6 | Add cross-language fixture parity | Python and C accept/reject equivalent valid and invalid cases | Their diagnostic detail differs intentionally; compare outcome/category | Medium | Equivalent scenarios covered in both suites; shared fixture format remains open |
| 7 | Run focused Python suite and native CTest target | New tests pass in repository context; no existing test regressions in touched seams | Full checkout may expose unrelated baseline failures | High | Focused local Python (16 tests) and C17 (12 groups) pass; ASan/UBSan clean |
| 8 | Run relevant full semantic, native and repository checks | `verify-all` or a precisely scoped subset records results | Toolchain availability may limit full run | Medium | GitHub Actions started; full-repository CMake/CTest not run locally; checks pending |
| 9 | Review ABI, docs index, naming and complete diff | Public header contract, package exports, CMake, tests and docs are mutually consistent | Keep trace/CFG distinction prominent | High | Reviewed 11-file change; no mainline edits; proof boundary documented |
| 10 | Commit to focused branch and open reviewable PR | Branch starts from inspected main SHA; commit contains only task files; CI status recorded | Do not merge or bypass required checks | High | Committed on `feat/semantic-obligations-v1`; PR #806 open and ready for review; not merged |

## Reforecast rule

After CMake/package integration and after each verification milestone, refresh this horizon from observed results. If no canonical CFG producer is found, keep CFG-wide checking as a separate future stage rather than weakening the verifier or describing a linear trace as a global proof.
