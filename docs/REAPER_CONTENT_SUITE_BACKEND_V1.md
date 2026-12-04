# Reaper Offline Content Suite Backend v1

**Contract:** reaper.content-suite/v1  
**Owner:** Reaper  
**Source of truth:** domains/content_suite/contract.rpr  
**Status:** executable product-scope catalog and conformance fixture; five replacement applications are not yet implemented.

## 1. Target outcome

Deliver five separate local applications whose feature sets cover the full functional scope attributed to the software in the supplied offline-tools encyclopedia. The goal is functional replacement, not a launcher that merely opens the existing tools and not a bundle of unverified wrappers.

The five domains are Publishing and Typography, Graphics and 3D, Audio Production, Video/Animation/VFX, and Development/Knowledge/Utilities. Their exact source-tool coverage is listed in domains/content_suite/README.md and in the executable catalog.

## 2. Reaper backend role

Reaper is the contract and orchestration layer:

- canonical typed domain contracts and feature identifiers;
- request validation, effect declarations and capability admission;
- project/workspace metadata and deterministic operation plans;
- bounded job scheduling, cancellation, deadlines and resource budgets;
- adapter discovery, version negotiation and stable error mapping;
- snapshots/generation checks for mutations;
- diagnostics, audit events and conformance reporting.

The existing local Reaper HTTP service is a developer/runtime boundary for parse, type-check and restricted execution. It is not an application API for five content products. This increment does not add routes, a database, a public server, CORS, remote sessions or cloud infrastructure.

## 3. Application backends

### Publish — Publishing and Typography

Parity scope: editable fonts and glyph outlines; curves, layers and tracing; font tables and export; word-processing documents, styles, layout, references and footnotes; professional page composition, color management, bleed and print-ready output; scientific typesetting, equations and bibliography; local Markdown knowledge graphs and backlinks; modal/keyboard-driven text editing; and bidirectional document conversion.

Source programs: FontForge, BirdFont, Glyphr Studio, Typeface.js, OpenType.js, LibreOffice Writer, Scribus, LaTeX distributions, Obsidian, Vim, Emacs and Pandoc.

### Visual — Graphics and 3D

Parity scope: layered raster editing, masks, filters and retouching; digital painting, brush stabilization and frame animation; non-destructive RAW development and batch workflows; vector paths, SVG text and illustration; textual graph/diagram generation and engineering diagrams; 3D modeling, sculpting, rigging, simulation, rendering and compositing; parametric CAD, dimensioned technical drawings and code-driven solid modeling.

Source programs: GIMP, Krita, Darktable, RawTherapee, Inkscape, Graphviz, Dia, Blender, FreeCAD and OpenSCAD.

### Audio — Audio Production

Parity scope: waveform editing, recording, cleanup and conversion; non-destructive multitrack sessions, routing, MIDI, automation, mixing and mastering; pattern/step sequencing, sampler and synthesis workflows; notation, playback and interchange; visual patching for synthesis and effects; algorithmic real-time DSP; and a locally hosted, permission-checked LADSPA/LV2-compatible plugin path.

Source programs: Audacity, Ardour, LMMS, MuseScore, Pure Data, SuperCollider and LADSPA/LV2 plugins.

Boundary: Reaper does not implement audio-device services or copy DSP kernels. VentuSample remains the audio engine owner. The repository currently contains conflicting federation statements: docs/PROJECT_FEDERATION_MATRIX.md says no Reaper runtime interface, while docs/REAPER_BACKEND_FEDERATION_V1.md and backend/federation.v1.rpr describe an adapter. This application is catalogued but runtime integration is blocked until the canonical ownership decision is reconciled and tested.

### Motion — Video, Animation and VFX

Parity scope: multi-track non-linear editing, multi-camera workflows, proxy media, transitions and effects; color grading; compositor and node graphs; tracking, keying, rotoscoping and VFX; vector/skeletal 2D animation, morphing and deformation; frame-by-frame animation; 3D animation; and deterministic offline media transcode/render pipelines.

Source programs: DaVinci Resolve, Kdenlive, Shotcut, Olive, Blender animation/compositing, Synfig Studio, OpenToonz, Natron and FFmpeg.

Boundary: codecs and rendering must be real local engines with format-specific tests. The catalog does not claim that an FFmpeg wrapper is equivalent to an NLE or compositor.

### Foundry — Development, Knowledge and Utilities

Parity scope: project editing, language tooling, navigation, refactoring, diagnostics, debugging and Git; isolated local web stacks; embedded SQL storage; container lifecycle and image management; static-site generation; offline encyclopedia and API-document search; spaced-repetition cards and scheduling; two-pane file operations, archives, metadata and batch rename; safe document/media conversion; encrypted volumes and a local encrypted password vault.

Source programs: VS Code Portable, JetBrains Community IDEs, Sublime Text, XAMPP, Laragon, SQLite, Docker Desktop, Hugo, Jekyll, Eleventy, Kiwix, Zeal, Dash, Anki, 7-Zip, Total Commander, Double Commander, VeraCrypt and KeePassXC.

Boundary: filesystem, process, container and secret operations are explicit OS capabilities. Reaper language syntax or a plugin manifest cannot grant privileges.

## 4. Shared backend contracts

The following domain records are required before the products become feature-complete:

- Project: stable ID, schema version, application ID, generation, workspace root token, settings and recovery metadata.
- Asset: stable ID, media/document kind, content hash, size, declared format, metadata, tags and provenance.
- Operation: operation ID, contract ID/version, input references, expected generation, effect set, capability requirements and deadline.
- Job: job ID, queued/running/cancelled/failed/completed state, bounded progress, checkpoint reference and diagnostic list.
- Plugin: publisher identity, version, target ABI, declared capabilities, file hashes, signature/trust state and sandbox policy.
- Snapshot: project generation, manifest hash, asset references and recovery compatibility.

All persisted formats require explicit versions and migrations. Writes must use atomic replacement or the owning storage transaction; stale generations return conflict. Importers must bound file size, archive depth, entry count, decompressed size and path traversal. Long operations must have queue bounds, cancellation semantics, deadlines, checkpoints where safe and deterministic failure outcomes.

## 5. Engine adapter contract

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

## 6. Completion gates

A product may be marked implemented only after every feature ID has an operation contract, a working engine path, a supported-format matrix, user-visible interaction, persistent project behavior, resource and security limits, and tests on the advertised platforms.

Parity evidence must be feature-based, not line-count-based. Compare observable outputs and workflows against documented behavior of each source program. Include malformed files, large inputs, conversion fidelity, crash recovery, undo/redo, deterministic repeatability, performance budgets, accessibility and offline operation. A wrapper launch, parser pass, registry entry or green catalog test is not parity evidence.

## 7. Current implementation status

Delivered by this increment: five Reaper-native application records; complete source-tool inventory from the supplied list; stable feature IDs; explicit ownership and integration gates; positive, negative, duplicate-ID and unknown-ID contract checks; and a CI workflow that exercises the catalog on the tree-walk and VM engines.

Not delivered by this increment: the five application UIs, full engines, format codecs, persistent content store, plugin sandbox, renderer/DSP hosts, real external adapters or feature parity. Those remain implementation work and must not be described as complete.
