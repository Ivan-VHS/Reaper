# PePe — Folder Command Deck

**Purpose:** Metadata-first organization of files, collections and digital assets.

**Status:** foundation / specification-only operator workbench. This document defines the future folder-level command surface; it does not claim a native GUI, persistent state adapter or executed runtime.

## Three-region layout

| Region | Responsibility | Contents |
|---|---|---|
| **Left — Capability Index** | Discover the app's owned operations and contract sources | Domain functions, source files, capability status, dependencies and links to checks |
| **Center — Context Workbench** | Evaluate one bounded request against a supplied context | Input snapshot, selected domain operation, validation result, decision explanation and output preview |
| **Right — Live State, Schema & Execution Log** | Show exactly what is known and what was actually executed | App contract/maturity, schema version, current supplied-state snapshot, provenance, check result and diagnostic log |

## Capability Index

- classify_extension(extension) — maps a small explicit extension set to image/audio/video/text/source/other.
- size_band(bytes) — classifies negative, small, medium and large sizes.
- asset_action(is_read_only, is_duplicate, is_supported, user_approved) — makes inspection the default and gates future storage actions.
- saas_asset_search_page(...) — filters active metadata records, searches the name field and paginates results.
- saas_public_asset_projection(record, allowed_fields) — projects only explicitly permitted public fields.

Canonical folder sources:
- `domain.rpr` — deterministic domain and policy rules.
- `main.rpr` — local demonstration entry point.
- `checks.rpr` — source-level smoke scenarios.
- `application.contract.json` — application purpose, source ownership, maturity and safety limits.

## Context Workbench

The workbench accepts an explicit context object and one selected domain operation. It must show the operation's inputs, result, policy path and any unmet preconditions. It must not silently obtain state from the host or treat a recommendation/admission result as a completed side effect.

Supported workbench actions in this foundation:
- Inspect asset metadata
- Classify extension and size
- Review duplicate and support status
- Preview an explicitly filtered public-field projection

## Live State, Schema & Execution Log

- Input: caller-supplied metadata; filesystem scanner/indexer is not implemented.
- Preview/open: host adapter pending; no automatic media execution.
- Move/delete: planning only and requires an explicit user-confirmed host adapter in a future version.
- Duplicate detection: status input is supplied; no byte-level hash job is claimed.

Every displayed state item must carry one of these evidence labels:
- **Observed** — supplied by a named source with a timestamp and provenance.
- **Derived** — deterministic result computed from observed or explicitly supplied inputs.
- **Pending** — required adapter, UI, persistence or test infrastructure is not yet implemented.
- **Unknown** — evidence is absent or cannot be validated; it must not be converted to false or zero unless the domain function explicitly defines that behavior.

## Capability and safety boundary

The command deck is a policy-driven operator surface, not an authority escalation path. All future host effects must pass through versioned DAK/DOM adapters with explicit capability grants, bounded inputs, visible user authorization, diagnostics and deterministic failure behavior. No ambient filesystem, network, process, hardware, driver or privilege access is available in this foundation.

## Verification status

The current `checks.rpr` content is a source-level check definition. The applications catalogue states that those scenarios have not yet been executed by the Reaper parser/runtime in this delivery. A command-deck UI must display **Not run** until runtime/CI evidence exists; it must never promote source declarations to a passing test result.
