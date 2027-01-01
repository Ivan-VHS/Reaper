# Reaper Office Suite — domain contract v1

**Product:** Mora Office  
**Contract:** `reaper.office-suite/v1`  
**Feature ledger:** `reaper.office-feature-matrix/v1`  
**Orchestration owner:** Reaper  
**Desktop and user-data integration:** DAK / Mora on DuckOS  
**Current maturity:** architecture, typed module inventory and conformance contract; not a complete office implementation.

## Product boundary

Mora Office is one integrated, local-first productivity workspace with Writer, Sheets, Slides, PDF, Forms, Notes, Automation and Collaboration. It composes existing Reaper domains rather than adding competing document or job runtimes:

- Publish owns document semantics, layout, typography, citations and portable publishing.
- Foundry owns structured data workflows, conversion planning, search and bounded automation.
- DAK/Mora owns the user-facing desktop, files, preferences, native host integration and OS capability hand-off.
- Collaboration is a shared platform capability and stays blocked until identity, sync, conflict handling and security are implemented.
- Audio production and audio-device ownership remain with VentuSample. Mora Office must not embed a second audio engine.

The module catalog and feature matrix list required behavior. They are not proof of implementation. A feature moves to `implemented` only after its real engine path, visible workflow, durable project behavior, supported formats and conformance tests pass on every advertised target.

## Product modules

| Module | Primary scope | Release state |
|---|---|---|
| Writer | Documents, styles, layout, references, review, accessible export | Planned |
| Sheets | Workbooks, formulas, charts, tables, validation and CSV/XLSX interoperability | Planned |
| Slides | Decks, masters, themes, notes, presentation and PPTX/PDF export | Planned |
| PDF | Viewing, search, annotation, forms, signatures, verified redaction and PDF/A | Planned |
| Forms | Authoring, typed validation, offline collection and export | Planned |
| Notes | Markdown vault, backlinks, attachments and full-text search | Planned |
| Automation | Templates, mail merge, batch conversion, dry-run and audited Reaper jobs | Planned |
| Collaboration | Co-authoring, identity, comments, conflict resolution and encrypted sync | Blocked |

## Architecture and data flow

```text
Mora desktop / Office workbench
        │
        ├── local document and workbook projects
        ├── user-approved import/export
        └── explicit OS capabilities
                │
                ▼
Reaper office contracts and feature admission
        │
        ├── Publish: document/layout/typography
        ├── Foundry: structured data/search/conversion
        ├── bounded jobs, deadlines and diagnostics
        └── evidence ledger and conformance
                │
                ▼
Qualified local format and compute adapters
        │
        ├── OOXML (DOCX/XLSX/PPTX)
        ├── ODF (ODT/ODS/ODP)
        ├── PDF 2.0 / PDF-A profiles
        └── CSV, Markdown, HTML and plain text
```

The first native workbench slice currently uses explicit user-selected Qt file dialogs and bounded local `QFile`/`QSaveFile` operations; it does not yet route through DAK VFS, path-policy, snapshot or capability-provider services. Those DAK VFS, snapshot and capability integrations are release blockers before production. Reaper defines the required effects and policy contract, but does not grant capabilities. Imported files are data, never auto-executed code. Macros, plugins and AI actions are off by default, sandboxed and user-approved. The suite defaults to offline operation; network sync, hosted AI, telemetry and external providers require separate opt-in.

## Market and release baseline

A market-ready suite must deliver more than three editors. The release matrix includes:

1. **Interoperability:** OOXML ECMA-376 (DOCX/XLSX/PPTX), ODF 1.4 including applicable errata, CSV with locale-aware delimiters, HTML/Markdown, PDF 2.0 and validated PDF/A profiles. Maintain per-format import/export fidelity fixtures and round-trip tests.
2. **Editing fundamentals:** rich text, styles, sections, tables, page breaks, references, formula evaluation with explicit error semantics, multi-sheet books, accessible slide masters, presenter notes, undo/redo, autosave and crash recovery.
3. **Trust:** encrypted local vault option, secure temporary files, verified digital signatures, irreversible redaction with post-save verification, safe link handling, macro/plugin sandboxing, least-privilege capabilities, SBOM, vulnerability scanning and signed releases.
4. **Accessibility and language:** keyboard-only workflows, screen-reader semantics, visible focus, zoom/reflow, high contrast, reduced motion, accessible export, Ukrainian-first UI with English parity and tested locale-aware dates, numbers and separators.
5. **Continuity:** deterministic recovery, version history, backup/restore, conflict-safe synchronization and explicit offline semantics. Co-editing is unavailable until identity and sync are qualified.
6. **AI and automation:** local-first provider routing, selection-scoped context, explicit previews and confirmation, no implicit upload, prompt/data isolation, dry-run, rollback and auditable execution.
7. **Platform and distribution:** Windows, Linux and DuckOS qualification; signed packages and update metadata; dependency/license review; migration/uninstall safety; reproducible build provenance; app-store assets; support and compatibility policy.
8. **Quality:** real-user workflows, format corruption corpus, fuzzing, large-file/resource limits, soak tests, performance budgets, accessibility review, localization tests and independent security review.

Competitor feature parity is not a shortcut to release readiness. Every advertised format and workflow needs a tested engine implementation. Avoid claims of Microsoft Office or LibreOffice parity until the relevant interchange and behavior matrix passes.

## Current implementation truth

The DAK native host branch may ship a basic local workbench prototype for plain text/Markdown/HTML, CSV and a JSON slide-outline format. That is a narrow host MVP only. It does **not** constitute a complete word processor, spreadsheet calculator, presentation renderer or PDF editor.

Not delivered by this contract alone: DOCX/ODT/XLSX/ODS/PPTX/ODP engines, formulas, charts, pivot tables, PDF rendering/editing/signing/redaction, print imposition, real-time co-authoring, identity federation, cloud/device sync, end-to-end encryption, macro execution, plugin runtime, hosted AI, mobile parity or certified accessibility. Do not mark these complete because a menu item or feature ID exists.

## Reaper integration and verification

The canonical policy and feature IDs live in:

- `domains/office_suite/contract.rpr`
- `domains/office_suite/feature_matrix.rpr`
- `domains/office_suite/conformance.rpr`
- `schemas/reaper.office-suite.v1.schema.json`

Run:

```sh
python -m reaper --check domains/office_suite/conformance.rpr
python -m reaper domains/office_suite/conformance.rpr
python -m reaper --engine vm domains/office_suite/conformance.rpr
python -m unittest tests.test_office_suite_contract -v
```

A passing contract test proves inventory and policy invariants only. It does not certify editors, codecs, application UX or release compatibility.
