# NEXT-10: Reaper Studio Backend v1

**Task:** Establish a production-oriented, local-first service boundary for Reaper Studio without expanding the existing opt-in HTTP runtime or claiming native desktop services that are not implemented.

**Base:** main at b95bb7a3c04a6decec7e22de6465bdf851cac0fc  
**Working branch:** feat/reaper-studio-backend-v1

## Known / Inferred / Unknown

- **Known:** Studio's executable Reaper shell policy exists in studio/experience_shell.rpr; experience, evolution and view-model contracts exist under frameworks/; the Tk desktop implementation is reaper/desktop.py.
- **Known:** Existing reaper.backend is a separate opt-in loopback HTTP reference-runtime endpoint. It is not the Studio application backend and must remain unchanged.
- **Known:** Reaper owns product/domain workflow and policy. Host adapters own bounded filesystem/process/window operations. Desktop native window, display, input, session and compositor host bindings are recorded as not_bound.
- **Inferred:** A dedicated local Studio project/document service can reuse the existing reference language service while remaining a transition adapter until a Reaper/Pytyliki native host bridge is qualified.
- **Unknown:** No verified native Windows DABI64 Studio host service, crash-safe multi-window session adapter, or native compiler/build/debug/test service is available in the inspected source.

## Ten-stage rolling horizon

| # | Outcome | Dependency / reason | Acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Inspect repository contracts, current Studio, runtime and tests | Task entry | Source-level ownership and maturity map | Large repository; narrow to Studio boundary | High | **Verified** |
| 2 | Add versioned Reaper-native Studio backend domain contracts | Existing shell and experience modules | Reaper checks cover valid/invalid manifests, operation admission, job states and stale results | Runtime syntax mismatch; follow existing .rpr patterns and CI | High | **Ready** |
| 3 | Implement bounded local project/document host adapter | Stage 2 contract | Safe path, symlink, UTF-8/size, atomic-write and optimistic-conflict tests | Cross-platform filesystem semantics; reject ambiguous paths | Medium | **Ready** |
| 4 | Integrate existing bounded language service through one Studio facade | Existing BackendService | Check works; execution remains disabled unless both config and call confirmation allow it | Reference runtime is not an OS sandbox; keep local-only and documented | High | **Ready** |
| 5 | Add positive, negative, boundary and regression tests | Stages 2–4 | Focused unit suite, Reaper contract checks | Cannot execute locally if repository runtime is inaccessible; rely on PR CI evidence | Medium | **Ready** |
| 6 | Add Studio service composition and explicit capability reporting | Stable facade | No UI path claims unsupported build/debug/test/window services | Avoid broad desktop rewrite; keep adapter importable and focused | Medium | **Predicted** |
| 7 | Validate project/session/document concurrency and failure recovery | Service composition | Stale-write and malformed-manifest tests; no partial artifact after failed write | Crash/fault-injection coverage may need platform CI | Medium | **Predicted** |
| 8 | Run repository CI and repair regressions | All implementation stages | Relevant GitHub Actions checks pass on feature branch | External workflow availability; report exact statuses | Medium | **Predicted** |
| 9 | Document runtime boundary, startup and maturity ledger | Verified behavior | Docs match tested API and mark remaining gates | Avoid implying full production completion | High | **Predicted** |
| 10 | Review complete diff and open reviewable PR | Verified implementation | PR targets protected main; no automatic merge/deploy | Human review required; leave promotion to maintainers | High | **Predicted** |

## Execution boundary

The task does not authorize changing the protected main branch, merging a PR, publishing a release, enabling remote access, adding cloud infrastructure, launching arbitrary subprocesses, or performing privileged hardware operations. The initial deliverable is the verified service foundation; native build/debug/test and DABI64 desktop integration remain separate gates until executable host adapters and evidence exist.
