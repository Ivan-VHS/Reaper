# NEXT-10 — Prism / Base / Delocator runtime integration

**Task:** prism-delocator-runtime-v1  
**Repository:** Ivan-VHS/Reaper  
**Primary workstream:** Language Engineering

## Known / Inferred / Unknown

- **Known:** Reaper owns source semantics and the Python reference runtime; module imports, maps, lists and exported craft functions are part of the existing language.
- **Known:** PLAGUE v1 is an executable Reaper policy slice, but its documentation explicitly says it does not discover repositories, authenticate grants, load external code, write patches or execute repository mutations.
- **Known:** the existing C17 compiler/backend is partial and is not a full Reaper backend.
- **Inferred:** a bounded deterministic dependency planner is a useful native primitive shared by Prism plans and later compiler/host integrations.
- **Unknown until CI:** current branch build/test result and exact behavioral parity between the Reaper planner and C17 planner.
- **Explicit boundary:** v1 constructs and validates plans only. It does not fetch Delocator repositories, authenticate manifests, sandbox functions, resolve concrete filesystem paths, execute saturators, commit patches or roll back a repository.

## Ten-stage rolling horizon

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect language ownership, PLAGUE contracts, compiler/runtime and native build boundaries | AGENTS, workstream map, semantic docs, source and CMake inspected | Large repository; keep scope within PLAGUE and deterministic DAG planning | High | Verified |
| 2 | Define Prism, Delocator manifest, plan and Base lifecycle contracts | Versioned descriptors and explicit unsupported host effects | Avoid claiming dynamic loading or path authorization | High | Verified |
| 3 | Implement Reaper-native descriptor validation, lazy dependency closure and deterministic plan generation | Positive/negative .rpr fixture runs through Interpreter | Parser/runtime compatibility is the main risk | Medium | In progress |
| 4 | Implement Base run-state transition validation | Valid and invalid transition-history fixtures | Do not imply durable transaction execution | High | In progress |
| 5 | Implement bounded C17 dependency-first ordering API | C17 build, fixed bounds, lexical tie-break, no partial output on failure | Keep stack and CPU bounded | High | In progress |
| 6 | Add Reaper/C regression tests for cycles, missing IDs, capability denial, ABI mismatch, scope and deterministic repeat | Python unit and CTest | Resolve any language/backend parity mismatch | Medium | Ready |
| 7 | Integrate the native target into CMake and add the task language manifest | CMake configure/build and language-gate CI | Preserve reaper_core link contract | High | Ready |
| 8 | Document maturity and host responsibilities | Docs state no remote fetch, trust, sandbox, concrete path enforcement or mutation | Avoid duplicating PLAGUE v1 | High | Ready |
| 9 | Run focused and full verification on the PR head | Python test, CMake build/CTest and verify-all CI | Local checkout unavailable here; use exact PR CI evidence | Medium | Ready |
| 10 | Review the complete diff and open a reviewable PR | PR targets main; no merge or release | Main remains untouched; unresolved checks stay explicit | High | Ready |

## Update rule

Update stage statuses and regenerate the next ten stages after every implementation milestone or failed check. Forecast entries are not evidence of completion; only source changes, test output and CI results can move a stage to Verified.
