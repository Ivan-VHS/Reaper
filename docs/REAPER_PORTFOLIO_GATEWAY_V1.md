# Reaper Portfolio Gateway v1

**Status:** IMPLEMENTATION_IN_PROGRESS  
**Owner:** Ivan-VHS/Reaper  
**Scope:** all 13 currently accessible portfolio repositories as observed on 2027-01-01  
**Canonical ingress:** `backend/portfolio_gateway.v1.rpr`  
**Contract:** `reaper.portfolio-gateway/v1`

## Decision

Reaper is the single logical entry point for discovering repository capabilities, validating operation requests, checking explicit capability grants and resource budgets, producing execution plans, correlating receipts, and reporting integration maturity.

The gateway is federated, not a source-code merger. Every repository retains one authoritative owner for its domain state, implementation, native engine, serialized formats and system privileges. Reaper owns shared contracts, ingress policy, routing decisions and cross-domain orchestration.

## What “fully through Reaper” means

A capability is available through the gateway only when it has a stable operation ID, an owner, a versioned input/output contract, declared effects, explicit capability requirements, resource bounds, stable failure codes, a local adapter, and positive/negative/boundary evidence. The gateway distinguishes:

- `reference_runtime_contract`: Reaper can validate and plan the operation in its reference runtime; this is not proof of native execution.
- `native_adapter_required`: the operation needs a verified local ABI, IPC or native host adapter.
- `provider_owned`: execution remains with the peer's authenticated provider (for example, GitHub operations in SAM).
- `contract_only`: the interface is recorded but no executable route is claimed.
- `documentation_only`: the repository contributes searchable, attributed content and governance, not a backend runtime.

A successful plan is never reported as a completed operation. A receipt must come from the authoritative peer/provider and be reconciled before completion is claimed.

## Common operation contract

Each operation carries:

- repository ID and immutable repository identity;
- stable operation ID and contract version;
- effect class and required host capability;
- integration maturity and authoritative local entry point;
- bounded payload and resource budget;
- provider receipt identity and stable error vocabulary.

The first gateway slice supports discovery, admission and deterministic plan construction. It does **not** claim that every native peer action is already callable in-process. Missing adapters fail closed as unavailable/unsupported; the Reaper layer cannot mint OS, device, filesystem, process, network, GitHub, media or privileged capabilities.

## Ownership matrix

| Repository | Domain authority | Gateway responsibility | Preserved boundary |
|---|---|---|---|
| Reaper | Language/compiler/runtime/toolchain | Canonical ingress, contracts, policy, orchestration | Native C17 and self-host maturity remain evidence-gated |
| Pytyliki | Processor/memory inspection and C11 native mechanisms | Hardware request validation and bounded workload plans | C11/ABI and host-measurement authority |
| OPlague | Windows devices and driver-package evidence | Read-only inspection admission and evidence contracts | Windows PnP/driver operations require OPlague host approval |
| VentuSample | Beats, samples, DSP and offline audio | Generation/session/pack planning | DSP and real-time audio stay in VentuSample |
| DAK | OS kernel, services, IPC and privileged platform | Service and capability request planning | Kernel, driver, syscall and device authority stays in DAK |
| Kaskad | K3 mathematics, claims and proofs | Exact-record validation and reproducible research plans | Reaper metadata/finite tests do not prove theorems |
| SAM | GitHub delivery policy and actuator | Merge eligibility, queue and receipt plans | Only SAM's authenticated actuator requests GitHub changes |
| Kungen | Karate curriculum and handbook | Attributed lookup and learning-record validation | No artificial runtime dependency or automated training qualification |
| Potreby | Tactical game state and C++20 simulation | Match-plan, catalogue and replay-contract validation | Live combat simulation remains game-owned |
| DIND | Video/animation production model | Scene/shot/job planning and render admission | Native media/render providers remain external |
| Noi | Offline media review and look-development | Asset/look/playback request contracts | FFmpeg/FFplay and native media kernels remain Noi-owned |
| Builder-UPT | Build planning and release orchestration | Build graph, toolchain and artifact evidence contracts | Process execution requires the reviewed OS adapter |
| HopeYouRise | Reusable C17 game engine | Engine configuration and replay integration contracts | Deterministic simulation/rendering remain in HYR |

## Executable reference checks through the central ingress

The gateway exposes `reference_check_v1(repository_id, operation_id, payload)` for peer operations that already have a pure Reaper reference validator. This is a real function call through Reaper, not merely a route lookup, and it is deliberately limited to deterministic validation/planning functions with no host side effects.

The v1 reference dispatch currently includes:

| Peer | Operation IDs | Existing Reaper-owned validator |
|---|---|---|
| Pytyliki | `processor.profile.validate`, `benchmark.plan` | Processor profile and bounded measurement planner |
| OPlague | `device.snapshot.validate` | Read-only device snapshot validator |
| VentuSample | `audio.session.validate`, `sample_pack.manifest.validate` | Deterministic session and pack manifest validators |
| DAK | `service.contract.validate`, `capability.request.plan` | OS system-request and capability-request contract validation |
| Kaskad | `research.claim.validate`, `rational.exact.validate` | Research-claim and exact-rational validators |
| SAM | `merge.eligibility.evaluate`, `merge.queue.plan` | PR gate and plan-only auto-merge preview |
| Kungen | `learning.record.validate` | Practice-session record validation |

The dispatch returns a `reference_result` envelope containing the peer validator's actual result. Unsupported/native/provider operations return `PF-E0201`; unknown operations return `PF-E0102`. A successful validation envelope does not imply that a benchmark ran on real hardware, a device was inspected, audio was rendered, a kernel action was executed, a theorem was proved, or a GitHub PR was changed. Those outcomes still require the relevant native or provider receipt.

## Reciprocal integration

Every peer exposes a Reaper gateway profile and conformance test in its own repository. The profile declares local entry points, operation ownership, supported effects, denied effects and the central ingress contract. Reaper validates the profile against its portfolio registry. Peer code calls back into Reaper for shared policy and plan validation; Reaper delegates domain execution only to that peer's verified adapter.

This prevents a one-way catalogue in Reaper and prevents generic wrappers from becoming fake implementations.

## Safety and consistency invariants

1. One owner per capability and one canonical source of truth per domain artifact.
2. No implicit host effects, network calls, shell execution, device writes or privilege inheritance.
3. No direct driver install, firmware write, kernel/syscall action, real-time audio scheduling, GitHub mutation, or media rendering without a verified provider adapter and explicit grant.
4. All budgets, payloads, queue sizes, output sizes and deadlines are bounded.
5. Reaper and peer gateways reject unknown operations and unsupported contract versions.
6. A plan, manifest, API descriptor or source file does not count as runtime evidence.
7. A missing peer, missing adapter or stale peer revision returns an explicit unavailable result.
8. Each peer remains independently buildable and testable.

## Implementation sequence

1. Establish the 13-repository inventory and the fail-closed gateway contract.
2. Add an operation catalogue and deterministic plan/admission functions in Reaper.
3. Add reciprocal peer gateway profiles and local conformance tests in all 12 peer repositories.
4. Add cross-repository CI that validates peer profiles against the pinned Reaper contract.
5. Replace each plan-only/native-required route with a verified process, IPC or ABI adapter in domain-sized increments.
6. Promote each operation independently only after positive, negative, malformed-input, boundary, cancellation, resource-limit and receipt-reconciliation tests pass.

**Completion state:** this v1 establishes the shared ingress and reciprocal contract surface. It does not declare every peer capability fully executable; that promotion is per operation and evidence-gated.

## Reaper command-line entrypoint

The gateway is exposed through the normal Reaper command dispatcher, not as a disconnected library:

```text
reaper portfolio repositories
reaper portfolio operations all
reaper portfolio operations ventusample
reaper portfolio validate
reaper portfolio plan ventusample audio.dsp.render audio.dsp.render 512 1024
reaper portfolio check kaskad rational.exact.validate "[3,4]"
```

The command surface is implemented in `reaper/portfolio_cli.rpr` and dispatched by `reaper/cli.rpr`. It supports discovery, operation lookup, registry validation, capability/budget admission plans and calls to the registered pure reference validators. `plan` returns `plan_only`; `check` returns a `reference_result` or a stable unavailable error. Neither path bypasses native/provider gates.
