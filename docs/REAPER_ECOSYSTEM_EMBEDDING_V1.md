# Reaper ecosystem embedding v1

**Snapshot:** 2026-12-30  
**Canonical language:** Reaper `.rpr`  
**Pinned upstream:** `feb5293fcedcd3c987ce2ec32b7ffb8259902f6e`  
**Consumer scope:** 11 connected repositories plus this canonical Reaper repository.

## Decision

Reaper is the canonical language, source toolchain and semantic contract for repository-owned executable behavior across the 12 repositories visible to the connected GitHub account on this snapshot. Each project receives the **complete Reaper repository**, not a copied subset of its runtime files, plus a versioned project-specific integration contract and a conformance workflow.

The implementation remains repository-owned: game simulation, audio DSP, hardware access, OS kernel code, media decoding and other domain mechanisms stay behind their owner's versioned ABI. Reaper owns application policy, orchestration, workflows, validators, generators, tests and CLI/GUI behavior as those slices are migrated and verified.

## Full repository attachment

The complete upstream source tree is pinned to the exact commit above at the logical path `ecosystem/Reaper`.

Two Git object formats are present in the current repository set:

- **SHA-1-compatible consumer repositories:** Pytyliki, OPlague, VentuSample, DAK and Kaskad use a Git submodule gitlink at `ecosystem/Reaper`, pinned to the Reaper commit.
- **SHA-256 object-format consumer repositories:** Kungen, Potreby, DIND, Noi, SAM and Builder-UPT cannot safely store the Reaper SHA-1 commit as a same-format gitlink. Their workflow performs a second, pinned `actions/checkout` of the complete `Ivan-VHS/Reaper` repository into `ecosystem/Reaper`. Do not coerce object IDs or fabricate submodule commits to make these formats appear compatible.

For the checkout-based repositories, `ecosystem/Reaper` is present in the CI workspace, not committed as a vendored copy in the superproject tree. This preserves upstream ownership and avoids an unreviewable fork. A developer who needs the toolchain locally can clone the same pinned commit into that path.

## Repository matrix

| Repository | Reaper domain surface | Current integration |
|---|---|---|
| Reaper | `std.core`, `std.compiler`, `std.application` | Canonical source, runtime, compiler and ecosystem registry |
| Pytyliki | `std.hardware`, `std.native` | Full submodule checkout; read-only hardware policy and explicit native ABI |
| DAK | `std.system`, `std.process`, `std.device` | Full submodule checkout; user-space policy separated from privileged kernel ABI |
| VentuSample | `std.audio`, `std.music` | Full submodule checkout; offline audio adapter, real-time path separately gated |
| OPlague | `std.inspect`, `std.security.inspect` | Full submodule checkout; bounded read-only package/device evidence |
| Kaskad | `std.math.k3`, `std.math.exact` | Full submodule checkout; exact arithmetic and evidence records |
| Kungen | `std.knowledge`, `std.learning`, `std.reference` | Complete pinned CI checkout; curriculum and source-attributed knowledge records |
| Potreby | `std.game`, `std.content`, `std.asset` | Complete pinned CI checkout; deterministic simulation and renderer remain native |
| DIND | `std.media`, `std.animation`, `std.pipeline`, `std.generation` | Complete pinned CI checkout; existing Reaper app entrypoints and acceptance programs are checked |
| Noi | `std.media`, `std.image`, `std.color`, `std.workspace` | Complete pinned CI checkout; playback stays on its qualified media host |
| SAM | `std.merge_queue`, `std.neuro` | Complete pinned CI checkout; fail-closed admission policy and separately gated provider writes |
| Builder-UPT | `std.build`, `std.delivery`, `std.repository` | Complete pinned CI checkout; plans and artifact checks precede approved host execution |

The `std.*` identifiers are namespace contracts. They become importable only when a corresponding source module, resolver entry, effect declaration, runtime adapter and conformance fixtures exist. A manifest does not create an executable API by itself.

## Build and conformance workflow

Each consumer branch adds `reaper-ecosystem.integration.v1.json` (defined by [the integration manifest JSON Schema](../schemas/reaper-ecosystem-integration.v1.schema.json)) and `.github/workflows/reaper-toolchain-conformance.yml`. The workflow:

1. obtains the complete pinned Reaper source tree at `ecosystem/Reaper`;
2. installs its current Python reference package without resolving unpinned optional dependencies;
3. checks the canonical Reaper example;
4. checks and executes the Repository Fabric v1 conformance program;
5. for DIND, additionally checks `DIND.rpr` and `dind_studio.rpr`, runs `tests/test_dind_studio.rpr` and `tests/test_dind_imageforge.rpr`, and validates the prompt-to-video plan;
6. for Builder-UPT, checks `reaper-ops/build_graph.rpr` and `reaper-ops/china_build_profile_v1.rpr`, then executes `reaper-ops/test_build_graph.rpr` and `reaper-ops/test_china_build_profile_v1.rpr`.

The workflow intentionally labels the installed package as the **reference toolchain**. Reaper's current Python runtime is the compatibility implementation; the C17 native backend and full self-hosted toolchain remain partial. This integration does not claim a clean-host, no-Python or native compiler bootstrap.

## Migration contract

Every repository migrates in vertical slices:

1. inventory owner-authored executable files, embedded workflow scripts and generated/vendor material;
2. freeze observable behavior, errors, data formats, ABI, ordering, timing, numerical tolerance and side effects;
3. implement the Reaper source slice and versioned adapter;
4. compare the legacy and Reaper implementations over shared golden, boundary, malformed and randomized fixtures;
5. switch CLI, GUI, automation and test consumers only after differential checks pass;
6. preserve a migration receipt, CI evidence and rollback path;
7. retire legacy source only after clean builds, dependency audits, ABI checks and owner review.

Do not mechanically copy every domain subsystem into Reaper. Do not rewrite third-party dependencies. Do not delete legacy code just because an equivalent `.rpr` file parses.

## Safety and ownership boundaries

- Default Reaper policy is pure. Filesystem, process, network, database, hardware, media and provider effects require an explicit bounded host adapter.
- A read-only inventory never grants write access to hardware, drivers, firmware, devices or kernel state.
- Reaper orchestration does not move time-critical DSP, fixed-step game simulation, media playback or kernel paths into an unqualified interpreter.
- A build/render/merge plan is not execution. Host mutation stays separately authorized and produces evidence.
- Hashes prove byte identity only; they do not establish signer trust or a security verdict.
- Preserve third-party licenses, external tool ownership, ABI layouts and persistent formats.

## Rollout status

The integration branches were prepared from each repository's `main` snapshot under the name `integration/reaper-toolchain-2026-12-30`; this document is part of the separate Reaper integration branch `integration/all-repositories-reaper-2026-12-30`. Branch preparation is not a merge. CI results and migration parity remain pending until the pull requests run and their gates pass.

The cross-repository namespace and capability inventory is maintained in [`language/ecosystem-domain-map.v1.json`](../language/ecosystem-domain-map.v1.json). The migration gates are specified in [Reaper-only source migration v1](REAPER_ONLY_SOURCE_MIGRATION_V1.md).
