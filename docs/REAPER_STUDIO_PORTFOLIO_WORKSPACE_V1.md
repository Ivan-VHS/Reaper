# Reaper Studio Portfolio Workspace v2 — 13-repository gateway

**Canonical catalogue:** `frameworks/studio_portfolio.rpr`  
**Gateway contract:** `ecosystem/portfolio_gateway.v1.rpr`  
**Single Reaper entrypoint:** `applications/portfolio_gateway/main.rpr`  
**Machine-readable schema:** `schemas/portfolio-gateway.v1.schema.json`  
**Conformance:** `tests/ecosystem/portfolio_gateway_v1_tests.rpr` and `applications/studio_experience/portfolio_checks.rpr`

## Purpose

The Portfolio Workspace and gateway expose one Reaper-owned index for the 13 repositories visible through the connected GitHub account. Reaper owns cross-project discovery, capability navigation, command policy and orchestration. Each repository remains the canonical owner of its own data, native engine, device access and domain behavior; the gateway calls documented entrypoints rather than copying those implementations into Reaper.

## Current repository roster

| Repository | Domain available through the catalogue | Execution boundary |
|---|---|---|
| Reaper | Language, compiler, modules, developer tools and portfolio | Reference runtime; native C17/self-hosting partial |
| DAK | Boot, kernel, DABI64, services, Mora and system policy | C11 kernel, C++20/Qt desktop and privileged capability gates |
| HopeYouRise | Reusable deterministic game engine, renderer, collision, animation and replay foundations | C17 engine runtime; C# editor and optional Zig |
| Potreby | Fighter/arena data, tactical round planning, combat and replay | C++20 game runtime; Reaper validation and policy |
| VentuSample | Beat/sample generation, chopping, groove, DSP, arrangement and export | Native C++20/C11 audio engine; offline workflow |
| Pytyliki | Processor discovery, benchmarks, memory primitives, diagnostics and C ABI | Native C11 mechanisms; read-only and bounded |
| OPlague | Device inventory, package/signature inspection, hardware matching and evidence | Rust/Slint and Windows device APIs; privileged operations gated |
| SAM | Fleet, merge eligibility, queue, GitHub actuator, reconciliation and audit | SAM-owned remote transport; GitHub rules remain authoritative |
| Kaskad | K3 notation, exact arithmetic, claims, proof obligations and finite experiments | Research corpus; finite computation is not a proof |
| Kungen | Handbook, curriculum, practice, teaching and safeguarding | Canonical Markdown; Reaper reader and host filesystem/presentation |
| DIND | Brief, timeline, assets, motion, render plans and delivery evidence | Reaper planning; media providers execute renders |
| Noi | Offline playback, image review, LUTs, lens profiles and motion review | C++20 media kernel and FFmpeg/FFplay |
| Builder-UPT | Project discovery, toolchains, build plans, execution receipts and packaging | Native process adapter and external toolchains |

The previous nine-repository catalogue is superseded. Ynifed and MEMENTO are not in the current connected GitHub roster snapshot; their older registry records must not be silently treated as live checkout targets.

## Single entrypoint

Run commands from an environment with the Reaper CLI and a common parent directory containing the peer checkouts:

```sh
reaper applications/portfolio_gateway/main.rpr --program-args-json '["list"]'
reaper applications/portfolio_gateway/main.rpr --program-args-json '["inspect","potreby"]'
reaper applications/portfolio_gateway/main.rpr --program-args-json '["plan","pytyliki","test","/workspace"]'
```

The `plan` operation resolves a repository ID and documented action (`check`, `test`, or `run`) to a fixed checkout path and ordered `argv` steps. The action catalogue is explicit: unsupported actions return `action_not_available`; unknown repositories and malformed requests fail closed.

## Execution contract and current limitation

Gateway v1 emits invocation plans only. It does not claim that a command was launched, that tests passed, or that a native application is running. Every plan records the checkout directory, an argv array per step, timeout, effects, required confirmation, output limit and executor ABI. Shell strings, implicit shell interpolation and arbitrary commands are not accepted.

This restriction is deliberate. Reaper's current `rpr_proc_run_capture` host call invokes a system shell; it is not an acceptable universal executor for user-selected repository paths or portfolio actions. Full in-process execution requires a versioned native `reaper.native.argv.v1` host adapter with argument-vector process creation, explicit working directory, timeout/cancellation, bounded stdout/stderr, exit status and capability admission. Until that adapter is implemented and tested on the supported host platforms, the gateway reports `execution_performed: false`.

No command plan bypasses the owning repository's security model. OPlague device operations remain capability-gated, DAK privileged system actions remain native DAK authority, VentuSample owns audio implementation, SAM owns remote GitHub actuation, and rendering/building are not represented as complete until their providers return evidence.

## Verification

With Reaper installed:

```sh
reaper applications/studio_experience/portfolio_checks.rpr
reaper tests/ecosystem/portfolio_gateway_v1_tests.rpr
reaper tests/ecosystem/test_github_fleet.rpr
```

These tests validate the 13-entry inventory, capability discovery, route coverage, deterministic checkout mapping, argv-only plans, and fail-closed handling. They do not replace each repository's native build, product tests or runtime parity suite.
