# Ecosystem reconstruction backlog v1

**Reconstructed:** 2026-12-22  
**Coordinator:** Ivan-VHS/Reaper  
**Scope:** ten connected repositories and cross-repository product initiatives  
**Status:** consolidated requirements; implementation state must be verified per repository

## Provenance and limits

This backlog is reconstructed from the conversation context and durable project decisions retained by the assistant, then reconciled against the current repository portfolio and checked-in ownership profiles. It is **not a verbatim export of every historical chat**. Where an earlier request has multiple interpretations, the wording below preserves the intent and marks implementation as an audit item rather than inventing a definitive technical design.

The repository contents and CI results remain the source of truth for implementation status. A request, design note, roadmap or Reaper contract is not evidence that a native backend, product workflow or runtime is complete.

## Historical repository names not in the current connected portfolio

A GitHub owner search during this reconstruction returned the ten repositories listed above. Older context also mentioned **SAMBU, ToolNG, ReaperCripple, Kloz, CO, SaintSI, Klipot, NUN, NUNLauncher, Fragile-Baby, Luci, Hellduck, BlopScore, 9circ and Jungelist-Massive**. These names are not present in the current connected owner-repository result and are therefore not included in today's inventory or modified by this change. Their current status (renamed, archived, private, transferred or unavailable) is unresolved; do not recreate or migrate them from memory alone.

Other named initiatives such as **CineForge, DuckStory, UTKA, Modniy, BAV and Weelzevul** are preserved as product/initiative context, not assumed to be independent GitHub repositories. Weelzevul-era security work is grouped under the requested BAV consolidation for future auditing.


## Global invariants

1. The operating-system project is named **DAK**. The programming language is named **Reaper**. Keep those spellings exact in product copy, source identifiers, documentation and UI.
2. Reaper is the shared language, semantic, policy and orchestration layer. It does not replace every repository's native implementation.
3. Keep each repository's domain ownership and versioned adapter boundary. Port a behavior only after positive, negative, malformed-input, boundary and deterministic-replay tests; keep the old host/native path until parity and target execution are demonstrated.
4. Audio-domain modules belong in **VentuSample**. Other repositories should not accumulate duplicate audio products or DSP engines.
5. Remove day-budget and monetary-budget calculations from product flows where previously requested, specifically checking VentuSample; do not reintroduce them as generic dashboards or monetization logic.
6. Apply the shared **Future Luminous Functionalism UI** design direction—material depth, tactile controls, layered surfaces, deliberate light/shadow and clear spatial hierarchy—while preserving each product's own palette and all semantic status/data colors. The black/white/yellow treatment is a product-specific direction, not permission to overwrite every product palette.
7. Prefer idiomatic, hand-authored code: clear names, direct control flow, small functions, explicit input guards, useful comments and no decorative boilerplate. Keep empty-input/invalid-state guards and predictable failure paths.
8. Security, privacy, user consent and human approval remain fail-closed. Do not bypass repository protections, force-push, silently merge, mutate hardware, write drivers or perform privileged OS actions from read-only inspection flows.

## Repository ownership and reconstructed work

| Repository | Canonical ownership | Consolidated improvements to implement or audit |
|---|---|---|
| **Reaper** | Flow-first language, grammar and semantics, reference runtime, compiler/IR/VM, LSP/DAP, shared policy and orchestration. | Continue the R7–R14 language/tooling wave: stable diagnostic codes, actionable LSP quick-fixes, formatter and conformance coverage, compiler/runtime invariants, C17 backend parity, reproducible packaging, editor support and verified native execution. Keep `::` as the pipeline operator and avoid unreviewed grammar mutation. Add cross-repository contract coverage rather than copying peer source trees. |
| **DAK** | Experimental x86_64 operating-system foundation, kernel/platform contracts, native desktop shell and system applications. | Advance bootloader, physical/virtual memory, kernel heap, syscall dispatch, VFS, processes and scheduler; build the native compositor/window manager and Mora desktop as one coherent host shell; qualify GPU and driver boundaries; develop package management, DABI64 and native ELF writer/loader/assembler integration with Reaper; assess Windows `.exe` and game compatibility through an explicit DuckBridge/Illidia launch boundary (Wine/Proton/Lutris remain external compatibility layers). Keep kernel claims separate from host UI previews. Audit the DAK naming drift in older artifacts. |
| **Pytyliki** | C11 low-level processor/system diagnostics, bounded measurements, ISA/SIMD and native mechanisms. | Continue P7–P14: stable error registry (for example PYT-E0107), shell completion, self-test, fuzz harness, deterministic measurements, Win32 session/DPI/accessibility work, unified option contracts and reproducible Windows release. Keep inventory and measurements read-only; Reaper consumes bounded evidence, not hardware side effects. |
| **VentuSample** | C11/C++20 audio generation, deterministic offline rendering, DSP, sample/loop/chop generation, stem and pack workflows. | Continue V7–V14: cohesive sample packs, reproducible seeded generation, offline renderer reliability, format/metadata validation, workstation workflow and DSP quality. Preserve the native audio path until Reaper interoperability has measured parity. Keep audio exclusive to this repository and remove monetary/day-budget logic from its product flows. |
| **OPlague** | Read-only hardware/device inventory, driver-package inspection, source-attributed evidence and separately approved lifecycle transactions. | Continue O7–O14 through evidence quality, driver/package provenance, compatibility review, security policy integration, app-guard coverage, release integrity and bounded approval-gated system changes. Inspection alone must never be described as a compatibility verdict or driver installation. |
| **Kaskad** | K3 positional mathematics, exact finite computation, definitions, proof obligations and research provenance. | Preserve the mathematical notation and source citations; strengthen exact arithmetic and reproducible finite-computation fixtures; separate formal proofs from computations, experiments and literature review. Publish immutable math artifacts to Reaper without adding a general runtime dependency. |
| **Ynifed** | YNI federation records, YNQ data contracts, repository graph and engineering decision archive. | Improve versioned repository identities, relationship validation, temporal evidence, deterministic impact traces, import/export integrity and bounded query plans. Reaper owns general policy/plan semantics; Ynifed retains its graph and archive model. |
| **MEMENTO** | Local-first RIFT task/memo/alert records, deterministic projections, persistence, recovery and undo. | Strengthen record lifecycle, append-only history and provenance, deterministic notification projections, local outbox and recovery/undo semantics. Keep all persistence local-first; no second storage owner or implicit cloud sync. |
| **SAM** | Fail-closed pull-request eligibility, speculative merge queue planning and GitHub auto-merge request control plane. | Complete the push → checks → policy evaluation → auto-merge request → post-merge verification chain. Require current head SHA, green required checks, human review, resolved threads and idempotent receipts. Preserve branch protection and never replace auto-merge with force-push or immediate merge. |
| **Kungen** | KUNGEN karate-dō doctrine, curriculum, learning materials, terminology, governance and safe practice. | Keep Kihon/Kata/Kumite and school-specific method distinct; complete the fighter/technique/lesson documentation only where the handbook owns it; improve structured learning records, citations, source distinction, partner consent, supervision and safety checks. Reaper assets are documentation/contract support only—not a general application runtime or unsafe step-by-step instruction engine. |

## Cross-repository initiatives

### Modniy — shared capabilities and product convergence

- Build a cross-repository map of genuinely reusable capabilities: configuration, diagnostics, telemetry, update/release metadata, logging, import/export, validation, accessibility and UI primitives.
- Assign one canonical owner to each shared capability, publish a versioned API/ABI or data contract, and integrate consumers through adapters.
- Do not create duplicate implementations merely to make every repository look identical. Consolidate semantics, not product identity.

### BAV — unified protection and application guard

- Consolidate antivirus, integrity, application-guard and security-policy work under one BAV policy architecture.
- Maintain one canonical rule registry, explicit severity and evidence models, deterministic policy decisions, and repository-specific enforcement adapters.
- Distribute the appropriate BAV checks across repositories through CI and local guard interfaces. Keep host-specific enforcement in the owning repository.
- Measure coverage with testable rules and clear false-positive handling; do not claim protection from the presence of a policy file alone.

### Mora — consistent native visual experience

- Treat Mora as the coherent DAK desktop shell and align application surfaces with the shared Future Luminous Functionalism design language.
- Standardize window chrome, navigation, input behavior, notifications, command launch and accessibility while preserving each app's distinct identity and status palette.
- Reduce visual noise and unnecessary background work; prioritize fast launch, predictable focus and low idle overhead.

### Games and fighting projects

- Audit all game repositories and the DAK game-launch path.
- For the fighting game, restore the complete intended fighter roster and map each fighter, move set, animation, asset, stage, AI profile and test to a canonical content record.
- Convert relevant fighting-game library materials into versioned content/data and implementation tasks; do not silently omit fighters or treat source documents as executable assets.
- Keep game launch, controller/input, rendering, save data and mod/content boundaries explicit.

### CI/CD and repository fleet

- Unify the safe sequence: change detection → validation → unit/conformance tests → build/package → review/eligibility → auto-merge request → post-merge verification.
- Make every stage SHA-aware and idempotent, preserve per-repository check policies and branch protections, and record a machine-readable receipt.
- Separate push permission, merge eligibility, provider auto-merge request and final provider-side merge. A passing check is not itself permission to merge.

## Reconstructed design and engineering preferences

- Global code quality: explicit ownership, small functions, input validation, deterministic behavior and useful test names; avoid mass rewrites and arbitrary line-count targets.
- Native performance work: keep C/C++/assembly where kernel, ABI, real-time audio, hardware or measured performance requires it. Evaluate Elbrus E2K ideas—VLIW packing, vectorization, cache alignment, fixed-point arithmetic, zero-copy DMA, CPU pinning and LTO—only against a real target and repeatable benchmarks.
- Reaper integration: typed contracts and policy modules are preferred to executable source strings or hidden network/file effects.
- User-facing UI: retain a clear hierarchy and functional controls; no decorative-only controls or fake capabilities.
- Product accounting: avoid unsolicited daily-budget calculations and money dashboards in unrelated applications.

## Prioritized execution sequence

1. **Portfolio and evidence baseline:** maintain the ten-repository registry, current source inventory, ownership profiles and tested CI entry points. (The 2026-12-22 inventory refresh is the first implementation slice associated with this backlog.)
2. **Repository identity and architecture drift:** reconcile DAK/Reaper naming, stale product labels, duplicate modules and domain-boundary violations.
3. **Safe delivery chain:** complete SAM's SHA-bound checks, approval gates, auto-merge requests and post-merge receipts across repositories.
4. **BAV security foundation:** define canonical rules, test harnesses, evidence and per-repository adapters.
5. **Reaper language/toolchain:** prioritize diagnostics, LSP quick-fixes, compiler invariants, native backend qualification and Reaper integration contracts.
6. **DAK platform:** advance boot/memory/process foundations and the Mora compositor/window-manager integration with explicit host/kernel evidence.
7. **Domain product waves:** progress Pytyliki, VentuSample, OPlague, Kaskad, Ynifed, MEMENTO and Kungen under their owners.
8. **Modniy and product surfaces:** consolidate reusable interfaces and UI components after ownership and ABI contracts are stable; then complete game/fighting roster and launch integration.

## Definition of done for every follow-up change

- One primary repository and owner are named; secondary repositories are consumers with versioned boundaries.
- The implementation is grounded in the current source tree, not only in a remembered idea or a design mock.
- Positive, negative, malformed-input, boundary and regression tests exist where applicable.
- Native/runtime parity is tested before replacing an established implementation.
- CI results, target limitations, security effects and rollout/rollback steps are recorded.
- The completion statement distinguishes shipped code, partial integration, contract-only work, roadmap items and unverified assumptions.
