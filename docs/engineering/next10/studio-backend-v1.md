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
| 2 | Add versioned Reaper-native Studio backend domain contracts | Existing shell and experience modules | Reaper checks cover schemas, relative path validation, operation admission, execution capability, job states and stale results | RPR contract execution awaits CI | High | **Implemented and wired into host adapter; CI pending** |
| 3 | Implement bounded local project/document host adapter | Stage 2 contract | Safe path, symlink, UTF-8/size, atomic-write and optimistic-conflict tests | Single-process lock only; no cross-process coordination | Medium | **Implemented; CI pending** |
| 4 | Integrate existing bounded language service through one Studio facade | Existing BackendService | Check works; execution remains disabled unless both config and call confirmation allow it | Restricted reference runtime is not an OS sandbox | High | **Implemented; CI pending** |
| 5 | Add positive, negative, boundary and regression tests | Stages 2–4 | Focused unit suite and Reaper contract checks | Tests are authored but not executed locally; CI must establish pass/fail | Medium | **Authored; CI pending** |
| 6 | Add Studio service composition and explicit capability reporting | Stable facade | Desktop supports managed create/open/read/save, async live-buffer checks and confirmed restricted run; unsupported debugger/build/test/window services stay not_bound | Tk is still a transition UI, not native Windows host | Medium | **Integrated foundation** |
| 7 | Validate project/session/document concurrency and failure recovery | Service composition | Stale-write, malformed-manifest, atomic-write, size and revision-ceiling tests; cross-process/crash cases still open | No cross-process lock or crash-recovery proof | Medium | **Partially covered** |
| 8 | Run repository CI and repair regressions | All implementation stages | Relevant GitHub Actions checks pass on feature branch | At last poll all main checks were queued/pending; no pass claimed | Medium | **Running / queued** |
| 9 | Document runtime boundary, startup and maturity ledger | Verified behavior | Docs match implementation and preserve unbound native gates | Keep Python adapter marked transitional | High | **Implemented** |
| 10 | Review complete diff and open reviewable PR | Verified implementation | PR targets protected main; no automatic merge/deploy | Human review and CI still required | High | **Draft PR #619 open** |

## Execution boundary

The task does not authorize changing the protected main branch, merging a PR, publishing a release, enabling remote access, adding cloud infrastructure, launching arbitrary subprocesses, or performing privileged hardware operations. The branch now contains the first service foundation and a draft PR (#619). It has not been merged or released. Native build/debug/test and DABI64 desktop integration remain separate gates until executable host adapters and evidence exist. CI status at the time of this update is queued/pending; no green result is claimed. Source checking was moved off the UI thread, supports all Reaper source profiles, and validates the active buffer digest before publishing diagnostics; revision counter exhaustion is explicitly rejected. Reaper backend policy is executed before host operations, and Studio restricted-run now receives a positive pure-builtin allowlist that excludes MAZA and host effects.
