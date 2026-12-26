# Reaper Toolforge

**A deterministic operations workbench for the Reaper ecosystem.**

Toolforge replaces the deleted system-tool layer with one coherent Reaper-owned control plane. It does not recreate one script per former file. It composes the underlying responsibilities into versioned domains and a single execution model.

## The interesting parts

- **WorkGraph** turns multi-step work into a bounded dependency DAG, produces a deterministic topological order, exposes readiness layers, calculates conservative budgets and propagates change impact only to downstream nodes.
- **Authority Broker** calculates the capabilities a plan needs and validates host-issued, time-bounded approval receipts. A plan cannot mint its own authority.
- **TxnGuard** moves changes through inspect → plan → authorize → stage → verify → commit. Compensations are mandatory for destructive work.
- **Capsule Resolver** validates versioned package manifests, verifies dependency constraints and derives a dependency-first install order before a trusted host touches artifacts.
- **Compat Radar** evaluates PE metadata, runtime/graphics compatibility, hardware requirements and Wine/Proton profiles without claiming to execute binaries.
- **Image Composer** validates partition maps, alignment, overlap, boot-partition identity and image bounds before an image writer is invoked.
- **Workspace Studio** solves deterministic window tiling, validates theme/window state and routes only allowlisted argv commands. It never constructs shell strings.
- **Evidence Ledger** admits ordered, provenance-bound verification events only after a trusted host verifies their hash chain.

## Source tree

- `registry.rpr` — domain registry and 66-entry migration provenance map.
- `workflow.rpr` — operation catalog, WorkGraph validation, stable topological order, readiness layers and impact analysis.
- `authority.rpr` — capability minimization and trusted approval receipt checks.
- `transaction.rpr` — transaction and compensation state machine.
- `packages.rpr` — semantic versions, package admission and dependency resolution.
- `free_sdk_registry.rpr` — license-aware third-party SDK intake, candidate status and Qt-shaped coverage map; it never downloads or links dependencies.
- `compatibility.rpr` — PE/runtime/game/hardware/image/ABI policy.
- `workspace.rpr` — desktop geometry, workspace tiling, theme and command routing.
- `evidence.rpr` — evidence-chain and quality-gate validation.
- `include/reaper/toolforge_*.h`, `src/toolforge_*.c` — bounded C17 graph planner and System Host bridge.

## Free SDK adoption

The reviewed seed registry is documented in [`docs/FREE_SDK_ADOPTION_V1.md`](../../docs/FREE_SDK_ADOPTION_V1.md). Candidate registration is not installation: every SDK must be pinned to an exact upstream release, file-level license and NOTICE materials audited, and its owning host/application tests passed before it is linked or distributed. Unknown and commercial terms fail closed; copyleft requires a separate review.

The Qt-shaped coverage table records current maturity only. It does not claim Qt 6 source, API, ABI, multimedia, SQL, networking or Test compatibility.

## Run and verify

```sh
reaper applications/toolforge/main.rpr
reaper tests/toolforge_contracts.rpr
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Execution contract

Toolforge creates plans and checks admission. It does not execute a plan merely because validation returned OK. File, process, network, crypto and desktop effects go through the existing Reaper System Host ABI with host-issued capabilities and bounded buffers. The C17 graph planner is allocation-free and bounded. The host adapter owns operating-system effects.

Readiness layers express graph dependencies only. They do not prove that two effectful operations can run concurrently. A future executor must also resolve resource conflicts, ownership, cancellation, backpressure and target-specific scheduling before enabling parallel effects.

## Migration provenance

The registry classifies all 66 deleted `DAK/tools` source paths into Toolforge domains and replacement APIs. This is a traceable migration map, not a claim that all deleted host mechanisms are already qualified. Native desktop presentation, physical hardware probes, PE byte acquisition, image writing, game launching and release publication remain adapter work with separate evidence gates.
