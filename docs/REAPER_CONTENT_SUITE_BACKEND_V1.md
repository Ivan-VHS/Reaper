# Reaper Offline Content Suite Backend v1

**Contract:** reaper.content-suite/v1  
**Shared records:** reaper.content-suite-records/v1  
**Owner:** Reaper  
**Source of truth:** domains/content_suite/contract.rpr and domains/content_suite/backend_records.rpr  
**Status:** executable application catalog and shared record validators; five replacement applications are not yet implemented.

## 1. Target outcome

Deliver five separate local applications whose feature sets cover the full functional scope attributed to the software in the supplied offline-tools encyclopedia. The goal is functional replacement, not a launcher that merely opens the existing tools and not a bundle of unverified wrappers.

The five domains are Publishing and Typography, Graphics and 3D, Audio Production, Video/Animation/VFX, and Development/Knowledge/Utilities. Exact source-tool coverage and stable feature IDs are in the Reaper-native catalog, domains/content_suite/feature_matrix.rpr and domains/content_suite/README.md. The feature matrix contains 59 unique source-tool/edition records, with per-app allocation 12/10/7/9/21.

## 2. Reaper backend role

Reaper is the contract and orchestration layer:

- canonical typed domain contracts and feature identifiers;
- request validation, effect declarations and capability admission;
- project/workspace metadata and deterministic operation plans;
- bounded job scheduling, cancellation, deadlines and resource budgets;
- adapter discovery, version negotiation and stable error mapping;
- snapshots/generation checks for mutations;
- diagnostics, audit events and conformance reporting.

The existing local Reaper HTTP service is a developer/runtime boundary for parse, type-check and restricted execution. It is not an application API for five content products. This work does not add routes, a database, a public server, CORS, remote sessions or cloud infrastructure.

## 3. Application backends

### Publish — Publishing and Typography

Parity scope: editable fonts and glyph outlines; curves, layers and tracing; font tables and export; word-processing documents, styles, layout, references and footnotes; professional page composition, color management, bleed and print-ready output; scientific typesetting, equations and bibliography; local Markdown knowledge graphs and backlinks; modal/keyboard-driven text editing; and bidirectional document conversion.

Source programs: FontForge, BirdFont, Glyphr Studio, Typeface.js, OpenType.js, LibreOffice Writer, Scribus, LaTeX distributions, Obsidian, Vim, Emacs and Pandoc.

### Visual — Graphics and 3D

Parity scope: layered raster editing, masks, filters and retouching; digital painting, brush stabilization and frame animation; non-destructive RAW development and batch workflows; vector paths, SVG text and illustration; textual graph/diagram generation and engineering diagrams; 3D modeling, sculpting, rigging, simulation, rendering and compositing; parametric CAD, dimensioned technical drawings and code-driven solid modeling.

Source programs: GIMP, Krita, Darktable, RawTherapee, Inkscape, Graphviz, Dia, Blender, FreeCAD and OpenSCAD.

### Audio — Audio Production

Reference/planning scope only: waveform editing, recording, cleanup and conversion; multitrack sessions, routing, MIDI, automation, mixing and mastering; sequencing, samplers and synthesis; notation and interchange; visual patching; real-time DSP; and plugin workflows. This list describes the external feature landscape; it is not a Reaper implementation target.

Source programs: Audacity, Ardour, LMMS, MuseScore, Pure Data, SuperCollider and LADSPA/LV2 plugins.

Boundary: Reaper does not implement audio-device services, audio rendering or DSP kernels. VentuSample is the exclusive audio engine owner. The Reaper catalog row and feature matrix are metadata/requirements-planning only; no Reaper WAV renderer remains. The separate `RPR-FED-005 / ventusample.audio` contract is specified and has a narrow existing-tested path through VentuSample's audio contract fixtures. This is not full runtime parity: enable only the operations covered by the pinned contract and evidence, with Reaper limited to orchestration and capability admission.

### Motion — Video, Animation and VFX

Parity scope: multi-track non-linear editing, multi-camera workflows, proxy media, transitions and effects; color grading; compositor and node graphs; tracking, keying, rotoscoping and VFX; vector/skeletal 2D animation, morphing and deformation; frame-by-frame animation; 3D animation; and deterministic offline media transcode/render pipelines.

Source programs: DaVinci Resolve, Kdenlive, Shotcut, Olive, Blender animation/compositing, Synfig Studio, OpenToonz, Natron and FFmpeg.

Boundary: codecs and rendering must be real local engines with format-specific tests. The catalog does not claim that an FFmpeg wrapper is equivalent to an NLE or compositor. Motion engine ownership remains unassigned.

### Foundry — Development, Knowledge and Utilities

Parity scope: project editing, language tooling, navigation, refactoring, diagnostics, debugging and Git; isolated local web stacks; embedded SQL storage; container lifecycle and image management; static-site generation; offline encyclopedia and API-document search; spaced-repetition cards and scheduling; two-pane file operations, archives, metadata and batch rename; safe document/media conversion; encrypted volumes and a local encrypted password vault.

Source programs: VS Code Portable, JetBrains Community IDEs, Sublime Text, XAMPP, Laragon, SQLite, Docker Desktop, Hugo, Jekyll, Eleventy, Kiwix, Zeal, Dash, Anki, 7-Zip, Total Commander, Double Commander, VeraCrypt and KeePassXC.

Boundary: filesystem, process, container and secret operations are explicit OS capabilities. Reaper language syntax or a plugin manifest cannot grant privileges.

## 4. Feature-level coverage matrix

The versioned feature matrix maps each of the 59 individually tracked tools/editions to one of the five applications and to stable feature IDs. Alternative tools and bundled product editions (for example Typeface.js/OpenType.js, Vim/Emacs, and the JetBrains IDE editions) are tracked as separate records. The matrix validator enforces the total, per-app counts, unique tool names and feature IDs, and exact agreement with the catalog's replacement-target lists. A passing matrix fixture confirms inventory consistency only; it does not assert that a mapped feature is implemented.

## 5. Shared backend records

The Reaper source module domains/content_suite/backend_records.rpr validates six stable positional records. Their wire representation is defined in schemas/reaper.content-suite-records.v1.schema.json.

| Record | Positional layout | Invariants |
|---|---|---|
| Project | schema, project_id, app_id, generation, workspace_token, settings, recovery_ref | known app; non-negative integer generation; bounded token; unique key/value settings; optional recovery reference |
| Asset | schema, asset_id, project_id, kind, size_bytes, sha256, format_id, metadata, tags, provenance | allowlisted asset kind; bounded integer size; 64-character content digest; unique metadata keys and tags |
| Operation | schema, operation_id, contract_id, contract_version, app_id, action, input_asset_ids, expected_generation, effects, capabilities, deadline_ns, budget | versioned operation; known app; optional generation; allowlisted effects; explicit capability list; positive monotonic deadline; finite memory/step/queue/payload budget |
| Job | schema, job_id, operation_id, state, progress, checkpoint_ref, diagnostics | bounded lifecycle state; progress 0–100; optional checkpoint; bounded diagnostics |
| Plugin | schema, plugin_id, publisher_id, version, target_abi, capabilities, content_hashes, trust_state, sandbox_policy | publisher and ABI identity; declared capabilities; file hashes; explicit trust state; non-empty sandbox policy |
| Snapshot | schema, snapshot_id, project_id, generation, manifest_sha256, asset_ids, created_monotonic_ns | project generation; manifest digest; bounded unique asset references; monotonic creation value |

The Reaper conformance fixture exercises valid and invalid values, including negative/fractional generations, unknown app/asset values, duplicate metadata keys, malformed hashes, unknown effects, missing host capability grants, zero budgets, unknown job/trust states and malformed snapshots. Privileged effects require mapped capabilities: filesystem_read → host.fs.read, filesystem_write → host.fs.write, process_launch → host.process.spawn, container_control → host.container.manage, secret_access → host.secret.access, audio_device → host.audio.device, gpu_compute → host.gpu.compute. The CI workflow runs the fixture on both the reference tree-walk engine and the bytecode VM. This validates record semantics only; it is not a durable store, queue, snapshot engine or plugin sandbox.

## 6. Engine adapter contract

An adapter is registered only when its implementation and tests exist. It declares:

- stable adapter ID, owner and semantic version;
- supported operations and formats, including exact version ranges;
- transport and ownership/lifetime rules;
- required host capabilities;
- payload, memory, concurrency and time budgets;
- cancellation, crash and shutdown behavior;
- stable error vocabulary and source-aware diagnostics;
- positive, negative, malformed-input, boundary and deterministic replay fixtures.

The default state is unavailable. Unknown adapters fail explicitly as unsupported_operation or unavailable. No ambient filesystem, shell, process, device, network or native-library access is allowed.

## 7. Shared runtime requirements still outstanding

The six records are not a substitute for the following actual runtime services:

- durable local project and asset stores, schema migrations, atomic writes and backup/restore;
- safe media/document import and export, format probes, codecs and conversion fidelity;
- per-app editing/processing engines, UI workflows, undo/redo and autosave;
- bounded job scheduler with queue saturation, cancellation, deadlines, checkpoints and crash recovery;
- plugin discovery, signature/provenance verification, ABI compatibility and OS-enforced isolation;
- local full-text and metadata search, previews and content-addressed caches;
- audit history, localization, accessibility, performance budgets and offline soak tests.

## 8. Completion gates

A product may be marked implemented only after every feature ID has an operation contract, a working engine path, a supported-format matrix, user-visible interaction, persistent project behavior, resource and security limits, and tests on the advertised platforms.

Parity evidence must be feature-based, not line-count-based. Compare observable outputs and workflows against documented behavior of each source program. Include malformed files, large inputs, conversion fidelity, crash recovery, undo/redo, deterministic repeatability, performance budgets, accessibility and offline operation. A wrapper launch, parser pass, registry entry or green catalog test is not parity evidence.

## 9. Current implementation status

Implemented by the current branch increment: five Reaper-native application records; a versioned 59-tool feature mapping; exact catalog-to-matrix completeness checks; shared project/asset/operation/job/plugin/snapshot record validators; versioned JSON Schemas; positive/negative/boundary fixtures; focused unit tests; and a GitHub Actions workflow targeting the reference runtime and bytecode VM.

Not delivered: five application UIs, full engines, format codecs, persistent content store, bounded scheduler implementation, plugin sandbox, renderer/DSP hosts, real external adapters or feature parity. Those remain implementation work and must not be described as complete.
