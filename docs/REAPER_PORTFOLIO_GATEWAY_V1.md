# Reaper portfolio gateway v1

## Purpose

Reaper is the single orchestration and language entry point for the 13-repository Ivan-VHS portfolio. The domain engines remain in their owning repositories. Reaper resolves an operation to exactly one owner, validates its declared effects, and coordinates an explicit adapter. It does not copy foreign engines into the language runtime or infer that remote repository access equals local execution.

## Entry points

- Canonical coordinator manifest: `ecosystem/reaper-participant.v1.json`
- Shared participant descriptor schema: `ecosystem/participant.v1.schema.json`

- Registry: `ecosystem/portfolio.v1.json`
- Registry schema: `ecosystem/portfolio.v1.schema.json`
- Reaper routing contract: `reaper/portfolio_gateway.rpr`
- Conformance fixture: `tests/portfolio_gateway_v1.rpr`
- Peer endpoint in each repository: `integrations/reaper/participant.v1.json` and `integrations/reaper/adapter.rpr`

## Portfolio

| Repository | Canonical responsibility | Main capability families |
|---|---|---|
| Pytyliki | C11 processor and systems workbench | hardware inventory, bounded measurements, source diagnostics, memory experiments |
| Reaper | language, compiler, runtime and coordinator | parse, check, compile, run, debug, portfolio discovery |
| OPlague | Windows device and driver workbench | device inventory, package inspection, compatibility, approved management |
| VentuSample | audio, DSP, beat and sample-pack production | beat generation, packs, offline render, audio analysis |
| DAK | operating system, DABI64, services and Mora | OS inventory, package plans, services, kernel builds, desktop launch |
| Kaskad | K3 mathematics and research corpus | exact computation, claim validation, research evidence, theory bridges |
| SAM | GitHub delivery and repository fleet | fleet audit, PR evaluation, merge plans, guarded merge requests |
| Kungen | karate handbook and curriculum | curriculum search, practice plans, safeguarding, provenance |
| Potreby | tactical fighting game | content, combat simulation, replay validation, balance analysis |
| DIND | video and animation production | project planning, shot validation, render planning, delivery audit |
| Noi | offline media workstation | playback, frame inspection, look development, LUT review |
| Builder-UPT | build and release orchestration | project inspection, build plans, controlled execution, artifact verification |
| HopeYouRise | reusable game engine | deterministic simulation, replay, CPU rendering, assets, collision |

## Invocation lifecycle

1. Reaper resolves the repository and operation from the registry.
2. The peer checkout must exist locally and its participant manifest must match the exact repository identity.
3. The peer adapter must pass its conformance fixture and declare the same protocol version.
4. Reaper validates the request envelope, argument budget and required effects.
5. The user/host grants only the effects needed for the selected operation.
6. A host adapter invokes the peer's native or Reaper-owned implementation with a fixed argument vector or a qualified in-process API.
7. The peer returns a bounded, versioned receipt with result identity, provider build, revision and verification evidence.
8. Reaper reconciles the receipt and records the final state. A planned operation is never reported as executed.

## Security rules

- Discovery is metadata-only; it never executes peer code.
- Default access is deny. A capability must be explicitly selected.
- No ambient filesystem, process, network, device, GPU, audio or GitHub authority.
- Privileged device/service operations, remote GitHub writes, build execution and artifact writes require explicit grants and operator approval.
- Subprocesses use a fixed executable plus argv array, no shell interpolation, bounded time and output.
- Cross-repository writes are not enabled by the protocol. Each repository remains the authority for its own files and release state.
- Native boundaries remain native: C11/C17, C++20, Rust, Qt, FFmpeg, DABI64 and platform APIs are called through qualified adapters; they are not falsely claimed to have been converted to Reaper.
- VentuSample remains the exclusive audio/DSP owner. HopeYouRise remains the reusable engine; Potreby remains the consuming game.

## Current implementation status

This change introduces the 13-repository registry, strict schema, Reaper-side routing/conformance logic and reciprocal peer descriptors. Peer adapters start in `contract-only` state. This is deliberately not labelled full runtime federation: execution becomes enabled only after each local adapter is bound to its real implementation, passes the owning repository's native tests, and produces a reconciled receipt. The existing nine-peer language/backend federation remains a narrower, separate federation; this 13-peer registry is the full portfolio view.
