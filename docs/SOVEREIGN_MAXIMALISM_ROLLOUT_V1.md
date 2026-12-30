# Sovereign Maximalism — Repository Audit and Rollout

**Audit date:** 2026-12-30  
**Scope:** 12 repositories visible through the connected Ivan-VHS GitHub account  
**Primary engineering workstream:** Reaper design-system and ImageForge v2  
**Status:** Initial metadata inventory complete; full recursive asset review and runtime verification pending.

## 1. Audit method and evidence boundary

The initial pass inspected each repository's main root, its visible assets, design-system and ui directories where present, and selected project-specific folders. Representative binary assets were opened for visual review in Potreby and DAK.

This is **not** a full recursive traversal of every branch, tag, release, archived directory or binary asset. The results below distinguish observed files from conclusions that still need an in-context review. No portfolio compliance percentage is claimed.

The connected account exposed 12 active, non-archived repositories in this audit. No separate bboroski owner namespace was returned by the connected repository listing; this report therefore scopes itself to the accessible Ivan-VHS repositories.

## 2. Initial repository inventory

| Repository | Observed visual evidence | Initial priority | Next concrete action |
|---|---|---:|---|
| **Reaper** | assets contains identity, README and several SVG diagrams/heroes; design-system contains 57 entries; ImageForge v2, AESTHETICA, visual-canon validator and frontend inventory already exist. | P0 — governance | Make this constitution canonical; reconcile overlapping visual standards; use the existing ImageForge and audit contracts. Review the actual hero/identity exports before replacing them. |
| **Potreby** | Full-body character PNGs, character atlases, sprite concepts, an 8K impact contact sheet and an impact GIF. assets/fighters/README.md documents six current fighter sprites. | P0 — artwork | Inspect all six sprites at native size; preserve the current pixel-art direction where intentional. Convert concept-only atlases into runtime frame assets only through a separate extraction, validation and mapping pass. |
| **Kungen** | assets currently exposes only identity; training contains Reaper source policies and tests; ui/2027 is present. | P0 — instructional art | Create an approved technique/pose asset inventory. Develop biomechanically reviewed kata and training illustrations from the actual curriculum; do not invent techniques to fill an art quota. |
| **DAK** | assets/illustrations/porog, screenshot assets, README hero/overview visuals and a large design-system collection. dak-desktop.webp shows the current dark desktop composition. | P1 — product surfaces | Review Mora desktop, launcher, quick settings and application-window screenshots as one surface family. Preserve semantic shell tokens and label host/demo evidence honestly. |
| **Noi** | noi-cinema-atmosphere.png, noi-cinema-placeholder.png, design/lookdev manifests, material files, shaders and UI contracts. | P1 — placeholder risk | Open and classify both raster assets; confirm whether the file named placeholder is still referenced. Replace or retire it only after checking actual use. |
| **Pytyliki** | Architecture/banner/hero SVGs, shared design tokens and UI source under ui/2027. | P1 — identity | Review hero and architecture diagrams in their real README/workbench context; add material detail only where it explains hardware or workflow. |
| **VentuSample** | ventusample-wavefield.svg, screenshot directory, product palette, sovereign-depth assets and native UI source. | P1 — creative workspace | Review browser, waveform, timeline, mixer and export states. Preserve audio-domain colors and waveform truth; do not turn data into decoration. |
| **OPlague** | Identity assets, UI asset directory, Slint surface and a local visual system. | P2 — device workbench | Inventory assets/ui and both Slint entry surfaces. Make device evidence readable and materially polished without implying unimplemented device actions. |
| **Kaskad** | Design-system adapters, screenshot directory and a Reaper claim-graph scene contract. | P2 — technical visualization | Review proof graphs and research surfaces for accurate topology, evidence provenance and legible layered composition. |
| **SAM** | Identity/native asset directories, design-system and control-room/dashboard source. No root-level raster/vector hero was observed in the inspected listing. | P2 — data surfaces | Audit queue, receipt, history and CLI/TUI/Control Room presentation; keep measured or host-supplied state distinct from fixture data. |
| **DIND** | DIND_PRODUCTION_FLOW.svg; media, motion-studio, render, story and timeline directories. | P2 — media workspace | Audit viewer/timeline/render surfaces and the actual media source catalog. Preserve frame-accurate semantics and VentuSample audio ownership. |
| **Builder-UPT** | BUILDER_UPT_PIPELINE.svg, native desktop and design-system directories. | P2 — workflow presentation | Replace or extend pipeline-only presentation with truthful project, toolchain, plan, log and release-receipt views. |

## 3. Representative visual findings

### 3.1 Potreby: preserve concept/runtime boundaries

The inspected fighter atlas is labelled **concept reference only**; backgrounds and labels remain, RGBA frames are not extracted, and the sheet is not runtime-mapped. The fighter asset README separately documents six full-body character sprites and states that the complete frame-by-frame animation sets have not yet been authored.

The sprite artwork has an intentional, readable pixel-art style. Sovereign Maximalism does not require repainting it as photorealistic PBR. The correct work is to verify each character's pose and silhouette, improve only the assets that fail the role-specific review, and treat animation extraction/runtime mapping as a separate engineering task.

### 3.2 DAK: screenshots are evidence, not implementation proof

The inspected desktop image communicates the current dark shell and navigation direction. It is a useful composition reference, but a screenshot alone cannot prove that all windows, settings, focus states, native surfaces or system functions are implemented. Review each applicable surface and label mock/demo telemetry.

### 3.3 Noi: a filename is a risk signal, not a verdict

noi-cinema-placeholder.png is flagged for human review because the filename contains placeholder. The initial pass does not assert that its pixels are crude or that the application currently displays it. Confirm references and runtime use before replacing or removing it.

## 4. Priority waves

### Wave 0 — Canonical governance

- Publish this constitution from Reaper as the ecosystem art-direction authority.
- Keep SOVEREIGN_APPEARANCE_STANDARD_V1, VISUAL_QUALITY_STANDARD_V2, COMPLETE_SURFACE_VISUAL_STANDARD_V1, SCREEN_SURFACE_MASTER_STANDARD_V1 and DESIGN_REVIEW.md as supporting interaction/quality contracts, clarifying that their minimal ornament rules do not ban meaningful detail or product-specific editorial art.
- Keep existing palette validators and product adapters; do not create another global color system.
- Use ImageForge v2 for generation work orders and provenance, and AESTHETICA only as an explainable evidence framework—not an automatic beauty oracle.

### Wave 1 — One accepted reference per product identity

- **Reaper:** Flow Foundry hero/identity treatment; demonstrate layered technical structure, material credibility and product-specific composition.
- **Kungen:** one curriculum-accurate kata or movement illustration reviewed for biomechanics.
- **Potreby:** one approved character/sprite sheet that proves the role-specific pixel-art standard without pretending concept frames are runtime frames.
- **DAK:** one fully reviewed Mora desktop/launcher surface with native behavior and real state evidence.

### Wave 2 — High-visibility asset repair

- Resolve the Noi placeholder-name review.
- Audit Pytyliki and OPlague identity/architecture assets.
- Review VentuSample's creative surfaces and DIND's viewer/timeline/render views.
- Verify Kaskad and SAM technical visualizations against underlying evidence.

### Wave 3 — Documentation and remaining repository coverage

- Produce truthful README hero images, architecture plates, annotated screenshots, diagrams and localized documentation assets.
- Inventory less visible settings, dialogs, empty/error states, CLI/TUI output, onboarding and release media.
- Preserve historical material as archived_preserved or concept_only; do not delete it to improve the visual score.

## 5. Review states and reporting

Use the states from design-system/SOVEREIGN_MAXIMALISM_CONSTITUTION_V1.md:

- inventory_observed
- human_review_pending
- concept_only
- integration_pending
- approved_candidate
- verified_in_product
- archived_preserved

The initial inventory is metadata-based except for the representative images described above. Do not mark a repository compliant until its in-scope assets have been inspected and the priority surfaces have been opened in the real product/runtime. No full compliance percentage is available yet.

## 6. Verification still required

- Complete recursive asset inventories for all 12 repositories, including relevant nested folders and archived material.
- Human visual review of each in-scope asset at native and intended display scale.
- Runtime screenshots for applicable primary and secondary surfaces.
- Domain review for martial-arts techniques, game-combat frames, architecture diagrams, measured telemetry and audio visualization.
- License/provenance check for every externally sourced or generated asset.
- Build, test and visual-regression runs in each owning repository before marking changes verified_in_product.

## 7. Ownership and integration

Reaper owns the shared art-direction contract, ImageForge generation work-order model and reusable audit rules. Each repository remains the owner of its product assets, domain accuracy, runtime mapping, native renderer and final acceptance evidence.

Do not clone a second asset generator, global palette, UI shell or audit framework into every repository. Publish one source of truth and consume it through the existing local design-system adapters and Reaper integration contracts.
