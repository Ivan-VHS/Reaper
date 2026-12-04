# Offline Content Suite — Reaper domain contract v1

This domain defines the backend boundary for five independent offline-first applications. The canonical executable catalog is contract.rpr; conformance.rpr is its positive, negative and boundary fixture.

**Current maturity: catalog and contract validation only.** No full replacement engine is claimed by this increment. Each application remains planned until its operation contracts, processing engines, adapters, persistence, UI integration and feature-parity tests are implemented.

## Five application domains

| ID | Application | Replaces the source tools in the supplied catalog |
|---|---|---|
| publish | Publishing and Typography | FontForge, BirdFont, Glyphr Studio, Typeface.js, OpenType.js, LibreOffice Writer, Scribus, LaTeX / TeX Live / MiKTeX, Obsidian, Vim, Emacs, Pandoc |
| visual | Graphics and 3D | GIMP, Krita, Darktable, RawTherapee, Inkscape, Graphviz, Dia, Blender, FreeCAD, OpenSCAD |
| audio | Audio Production | Audacity, Ardour, LMMS, MuseScore, Pure Data, SuperCollider, LADSPA and LV2 plugins |
| motion | Video, Animation and VFX | DaVinci Resolve, Kdenlive, Shotcut, Olive, Blender animation/compositing, Synfig Studio, OpenToonz, Natron, FFmpeg |
| foundry | Development, Knowledge and Utilities | VS Code Portable, JetBrains Community IDEs, Sublime Text, XAMPP, Laragon, SQLite, Docker Desktop, Hugo, Jekyll, Eleventy, Kiwix, Zeal, Dash, Anki, 7-Zip, Total Commander, Double Commander, VeraCrypt, KeePassXC |

Blender is intentionally cross-listed: its modeling and CAD-adjacent creative workflows belong to Visual; animation and compositing workflows belong to Motion. FFmpeg and Pandoc are shared conversion foundations even though each has one primary product home.

## Canonical record

Each catalog row has seven positional fields:

1. application ID;
2. display name;
3. domain owner;
4. maturity (planned, partial or implemented);
5. adapter/integration policy;
6. stable feature IDs;
7. source software covered by the parity target.

The catalog is a Reaper-native domain inventory, not an execution dispatcher. A future request must resolve through the existing Reaper backend envelope and declare its contract version, effects, capabilities, budget, deadline and typed payload.

## Ownership and boundaries

- Reaper owns application contracts, deterministic domain policy, feature admission, job orchestration, adapter selection and diagnostics.
- Heavy document, typography, image, vector, CAD, video and rendering engines must be real, independently qualified local engines. Reaper must not present a catalog entry or adapter manifest as an implemented processor.
- Audio device handling and creative DSP remain outside Reaper. The supplied repository states that VentuSample owns creative audio production.
- Audio federation is deliberately gated: the project federation matrix says VentuSample has no Reaper runtime interface, while the newer backend federation registry describes a VentuSample adapter. Do not enable a live adapter until those canonical references are reconciled.
- OS-facing file operations, containers, storage and privileged actions require explicit DAK/DuckOS host capabilities. No ambient filesystem, process, shell, device or network access is introduced.
- The default mode is local-first and offline. There is no hosted account system, cloud sync, remote control plane or external API dependency in this contract.

## Shared backend foundations required for parity

A complete implementation needs: project/workspace lifecycle; document and asset metadata; content hashing and duplicate detection; safe import/export; format identification and conversion; preview/cache management; versioned snapshots and undo/redo; bounded background jobs with cancellation and checkpoints; plugin manifests, trust and sandbox policy; local search; backup/restore; audit and diagnostics; localization and accessibility.

These shared services do not replace application-specific engines. Every product must own its domain operations and prove them independently.

## Verification

From the repository root:

    python -m reaper --check domains/content_suite/conformance.rpr
    python -m reaper domains/content_suite/conformance.rpr
    python -m reaper --engine vm domains/content_suite/conformance.rpr
    python -m unittest tests.test_content_suite_contract -v

A passing catalog fixture verifies only the five application records and their declared boundaries. It does not verify file codecs, DTP layout, graphics processing, CAD geometry, audio DSP, video rendering, IDE behavior, storage security or parity with the listed programs.
