# Offline Content Suite — Reaper domain contract v1

This domain defines the backend boundary for five independent offline-first applications. The canonical application catalog is contract.rpr; feature_matrix.rpr maps every source tool to stable feature IDs; backend_records.rpr defines the shared record validators; the three conformance files provide positive, negative and boundary fixtures.

**Current maturity: product catalog and shared record contracts only.** No full replacement engine is claimed by this increment. Each application remains planned until its operation contracts, processing engines, adapters, persistence, UI integration and feature-parity tests are implemented.

## Five application domains

| ID | Application | Replaces the source tools in the supplied catalog |
|---|---|---|
| publish | Publishing and Typography | FontForge, BirdFont, Glyphr Studio, Typeface.js, OpenType.js, LibreOffice Writer, Scribus, LaTeX / TeX Live / MiKTeX, Obsidian, Vim, Emacs, Pandoc |
| visual | Graphics and 3D | GIMP, Krita, Darktable, RawTherapee, Inkscape, Graphviz, Dia, Blender, FreeCAD, OpenSCAD |
| audio | Audio Production | Audacity, Ardour, LMMS, MuseScore, Pure Data, SuperCollider, LADSPA and LV2 plugins |
| motion | Video, Animation and VFX | DaVinci Resolve, Kdenlive, Shotcut, Olive, Blender animation/compositing, Synfig Studio, OpenToonz, Natron, FFmpeg |
| foundry | Development, Knowledge and Utilities | VS Code Portable, JetBrains Community IDEs, Sublime Text, XAMPP, Laragon, SQLite, Docker Desktop, Hugo, Jekyll, Eleventy, Kiwix, Zeal, Dash, Anki, 7-Zip, Total Commander, Double Commander, VeraCrypt, KeePassXC |

Blender is intentionally cross-listed: its modeling and CAD-adjacent creative workflows belong to Visual; animation and compositing workflows belong to Motion. FFmpeg and Pandoc are shared conversion foundations even though each has one primary product home.

## Feature-level coverage matrix

feature_matrix.rpr is the machine-readable source-tool ledger. It contains exactly 59 unique tool records, grouped as Publish 12, Visual 10, Audio 7, Motion 9 and Foundry 21. Each row contains the exact source-tool label and stable feature IDs derived from the supplied encyclopedia's described functionality. Its validator checks the total, per-app counts, unique source-tool names, non-empty unique feature IDs, and exact set equality with each application's replacement_targets in contract.rpr. This prevents a listed source program from silently disappearing between the catalog and the detailed parity plan.

The matrix is a parity planning baseline, not proof that the feature IDs have functioning implementations.

## Canonical application record

Each catalog row has seven positional fields:

1. application ID;
2. display name;
3. domain owner;
4. maturity (planned, partial or implemented);
5. adapter/integration policy;
6. stable feature IDs;
7. source software covered by the parity target.

The catalog is a Reaper-native domain inventory, not an execution dispatcher. A future request must resolve through the existing Reaper backend envelope and declare its contract version, effects, capabilities, budget, deadline and typed payload.

## Shared backend records

backend_records.rpr owns deterministic validation for six versioned records. schemas/reaper.content-suite-records.v1.schema.json defines the corresponding positional JSON wire shapes. schemas/reaper.content-suite-feature-matrix.v1.schema.json pins the 59-tool matrix.

| Record | Contract | Main invariants |
|---|---|---|
| Project | reaper.content.project/v1 | one of the five app IDs, non-negative generation, bounded workspace token, unique setting keys |
| Asset | reaper.content.asset/v1 | bounded kind/size/format, 64-character content digest, unique tags, bounded metadata and provenance |
| Operation | reaper.content.operation/v1 | app/contract version, input IDs, optional expected generation, allowlisted effects, explicit capabilities, monotonic deadline and finite resource budget |
| Job | reaper.content.job/v1 | bounded state machine, 0–100 progress, optional checkpoint, bounded diagnostics |
| Plugin | reaper.content.plugin/v1 | publisher/version/ABI, declared capabilities, content digests, explicit trust state and sandbox policy |
| Snapshot | reaper.content.snapshot/v1 | project generation, manifest digest, bounded asset references and monotonic creation value |

The record fixtures reject negative generations, unknown application and asset kinds, malformed metadata, unlisted effects (including network), empty budgets, unknown job/trust states and malformed snapshot digests. The validator requires an explicit effect list and does not grant the corresponding capability; the host must issue each capability independently. Privileged effects also require their mapped host capability: filesystem_read → host.fs.read, filesystem_write → host.fs.write, process_launch → host.process.spawn, container_control → host.container.manage, secret_access → host.secret.access, audio_device → host.audio.device, and gpu_compute → host.gpu.compute. The fixture includes a negative filesystem-write request without host.fs.write.

## Ownership and boundaries

- Reaper owns application contracts, deterministic domain policy, feature admission, job orchestration, adapter selection and diagnostics.
- Heavy document, typography, image, vector, CAD, video and rendering engines must be real, independently qualified local engines. Reaper must not present a catalog entry or adapter manifest as an implemented processor.
- Audio device handling and creative DSP remain outside Reaper. The supplied repository states that VentuSample owns creative audio production.
- Audio federation is deliberately gated: the project federation matrix says VentuSample has no Reaper runtime interface, while the newer backend federation registry describes a VentuSample adapter. Do not enable a live adapter until those canonical references are reconciled.
- OS-facing file operations, containers, storage and privileged actions require explicit DAK/DuckOS host capabilities. No ambient filesystem, process, shell, device or network access is introduced.
- The default mode is local-first and offline. There is no hosted account system, cloud sync, remote control plane or external API dependency in this contract.

## Shared runtime foundations still required for parity

Beyond the records, a complete implementation needs project/workspace lifecycle; durable content and metadata stores; content hashing and duplicate detection; safe import/export; format identification and conversion; preview/cache management; versioned snapshots and undo/redo; bounded background jobs with cancellation and checkpoints; plugin loading, trust verification and isolation; local search; backup/restore; audit and diagnostics; localization and accessibility.

These shared services do not replace application-specific engines. Every product must own its domain operations and prove them independently.

## Verification

From the repository root:

    python -m reaper --check domains/content_suite/conformance.rpr
    python -m reaper domains/content_suite/conformance.rpr
    python -m reaper --engine vm domains/content_suite/conformance.rpr
    python -m reaper --check domains/content_suite/backend_records_conformance.rpr
    python -m reaper domains/content_suite/backend_records_conformance.rpr
    python -m reaper --engine vm domains/content_suite/backend_records_conformance.rpr
    python -m unittest tests.test_content_suite_contract tests.test_content_suite_records -v

A passing fixture verifies only record shapes and declared boundaries. It does not verify file codecs, DTP layout, graphics processing, CAD geometry, audio DSP, video rendering, IDE behavior, storage security or parity with the listed programs.
