# NEXT-10 — DuckOS cross-platform platform v1

**Task:** turn Reaper's DuckOS desktop/mobile target contracts into executable, portable platform policy and establish the verified path toward a native OS stack.  
**Branch:** feat/duckos-cross-platform-platform-v1  
**Baseline:** Ivan-VHS/Reaper main at task start; branch created from main.  
**Rule:** execute only stages whose dependencies and evidence gates are ready.

## Known / Inferred / Unknown

### Known

- Reaper owns language semantics, compiler, standard library, target profiles and developer tooling.
- DuckOS owns kernel behavior, boot lifecycle, syscalls, VFS, drivers, process isolation, native services and UI runtime.
- The current native C17 path is a limited hosted/scalar slice; it is not a complete freestanding compiler or DuckOS runtime.
- The freestanding x86-64 entry/serial-output stub is a smoke target only.
- The existing DuckOS system-service manifest is contract-only; its 20 operations are planned.
- Desktop boot/session policy contracts existed as design documents without corresponding executable Reaper modules.
- The mobile backend is a local-only lexical service, not a mobile OS backend or native mobile UI.
- MORA is the existing unified visual system; themes are MORA Light and MORA Dark.

### Inferred

- The safest immediate vertical slice is pure, deterministic Reaper policy code that can be executed by both existing reference engines without performing privileged effects.
- Shared surface, input and consent policies should be reused by desktop and mobile modules rather than forked.

### Unknown

- Whether DuckOS currently has a native compositor, process/VM subsystem, syscall dispatcher and device stack in an accessible repository.
- Which target architectures beyond x86-64 are in scope for the first executable image.
- Whether a supported Reaper freestanding backend will land before or after typed aggregates, ownership/effects and the object pipeline.

## Ten-stage rolling horizon

| # | Outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inventory current Reaper/DuckOS ownership, boot and compiler boundaries | Read AGENTS, NEXT-10, target/service/UI contracts, boot stub, build/test manifests; record facts and unknowns | External DuckOS repository unavailable in the connected GitHub installation; use Reaper-side evidence only | High | Verified |
| 2 | Add shared UI/surface/event/consent policy in Reaper | Shared module and fixture cover themes, bounded surfaces, event sequence and consent expiry/revocation | Current source grammar is narrower than proposed typed OS syntax; stay within existing syntax | High | Implemented; CI pending |
| 3 | Add desktop session/window and mobile app/viewport Reaper policy | Desktop/mobile modules validate lifecycle, ownership, geometry and routing; fixture is wired to tree-walk and VM tests | Runtime/VM parity gaps; CI result still required | High | Implemented; CI pending |
| 4 | Harden descriptors with generated edge/property/fuzz fixtures | Add malformed descriptor, disconnected output, stale generation, revocation, invalid quotas, replay and boundary fixtures; test runner reports exact parity | Existing reference engines can differ; keep fixed deterministic fixtures first, add generators only where repeatable | Medium | Ready |
| 5 | Define the Reaper system-service IR/provider boundary | ABI and effect contract distinct from DABI64; unsupported calls are rejected | Requires canonical typed IR and effect/ownership checker progress; do not synthesize privileged handlers | Medium | Predicted |
| 6 | Complete freestanding compiler/object pipeline for x86-64 | Reaper source -> verified object -> linked image; reproducible symbols/relocations/debug map | Requires typed CFG, object emission, linker and runtime work; keep current C smoke path separate | Low | Predicted |
| 7 | Implement native DuckOS boot, memory, process, syscall and IPC integration | QEMU boot, address-space tests, syscall fuzzing and privilege-boundary checks | DuckOS source repository and hardware contracts are not available here | Low | Blocked on provider source |
| 8 | Implement desktop compositor, display/input and MORA shell providers | Real output/surface/input lifecycle, accessibility and portal integration tests | GPU/driver/hardware scope; keep policy-only result distinct from rendering | Low | Predicted |
| 9 | Implement mobile native lifecycle and device providers | Android/mobile target builds, permission tests, touch/sensor/power/network integration | First-class mobile kernel vs mobile companion architecture must be decided by platform owners | Low | Predicted |
| 10 | Package, secure, profile and certify end-to-end images | Reproducible signed images, rollback, upgrade tests, emulator and real-device matrix | Signing keys and device-specific evidence must remain in owner-controlled CI | Low | Predicted |

## Execution update — 2026-12-05

- Stage 1 verified: repository ownership, toolchain boundaries, freestanding smoke scope and current contract-only subsystems were inspected.
- Stages 2–3 implemented as a Reaper-source vertical slice: `targets/duckos/ui_contract_v1.rpr`, `desktop_shell_v1.rpr` and `mobile_shell_v1.rpr`; an integration fixture and a two-engine test were added.
- Boundary review added negative cases for offscreen windows, foreign process/window ownership, stale/replayed desktop and touch events, background-app touch denial, surface budgets, foreign mobile surface ownership and expired portal grants.
- GitHub Actions runs for the branch were created at commit `7811b349235c6df15163a0c16fcd0c98dd5a3f29`; at the last inspection the `Reaper CI` workflow was still queued. No CI success is claimed.
- Draft PR opened: https://github.com/Ivan-VHS/Reaper/pull/636. It remains unmerged.
- No local test run was possible because the GitHub source checkout could not be resolved from the local execution environment; CI is the current verification path.
- This milestone is policy/runtime logic only. No kernel, syscall, driver, compositor, renderer or installable OS has been delivered.
