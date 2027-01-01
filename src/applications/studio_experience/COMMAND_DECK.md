# Reaper Studio Experience — Folder Command Deck

**Purpose:** Executable design-system contracts, product profiles, semantic UI constructors and evidence-governed evolution.

**Status:** foundation / specification-only operator workbench. This document defines the future folder-level command surface; it does not claim a native GUI, persistent state adapter or executed runtime.

## Three-region layout

| Region | Responsibility | Contents |
|---|---|---|
| **Left — Capability Index** | Discover the app's owned operations and contract sources | Domain functions, source files, capability status, dependencies and links to checks |
| **Center — Context Workbench** | Evaluate one bounded request against a supplied context | Input snapshot, selected domain operation, validation result, decision explanation and output preview |
| **Right — Live State, Schema & Execution Log** | Show exactly what is known and what was actually executed | App contract/maturity, schema version, current supplied-state snapshot, provenance, check result and diagnostic log |

## Capability Index

- Six product experience profiles and nine shell regions, with deterministic catalogue counts.
- Twenty semantic dimension-oriented constructors for range, extent, stretch, duration, interval, scope, reach, breadth, width, distance, expanse, length, coverage, spread, scale, amplitude, sweep, expansion, traversal and extension.
- View-model validation, adaptive interaction contracts, responsive probes and local-effect checks.
- Studio evolution transitions and promotion gates require evidence, a named reviewer, matching revision, allowed scope and rollback availability.

Canonical folder sources:
- `domain.rpr` — deterministic domain and policy rules.
- `main.rpr` — local demonstration entry point.
- `checks.rpr` — source-level smoke scenarios.
- `application.contract.json` — application purpose, source ownership, maturity and safety limits.

## Context Workbench

The workbench accepts an explicit context object and one selected domain operation. It must show the operation's inputs, result, policy path and any unmet preconditions. It must not silently obtain state from the host or treat a recommendation/admission result as a completed side effect.

Supported workbench actions in this foundation:
- Inspect the nine-region shell contract
- Preview one semantic constructor
- Review a product profile and responsive probe
- Evaluate a proposal or evidence-backed promotion gate

## Live State, Schema & Execution Log

- Component trees: declarative semantic blueprints; native host rendering is pending.
- Responsive/accessibility/reduced-motion contracts: source-level catalogues; physical display and screen-reader acceptance remain pending.
- Source evolution: review-gated; automatic source writes and main merges are unavailable.
- Current checks: Reaper-native source fixtures; runtime execution evidence must be reported separately.

Every displayed state item must carry one of these evidence labels:
- **Observed** — supplied by a named source with a timestamp and provenance.
- **Derived** — deterministic result computed from observed or explicitly supplied inputs.
- **Pending** — required adapter, UI, persistence or test infrastructure is not yet implemented.
- **Unknown** — evidence is absent or cannot be validated; it must not be converted to false or zero unless the domain function explicitly defines that behavior.

## Capability and safety boundary

The command deck is a policy-driven operator surface, not an authority escalation path. All future host effects must pass through versioned DAK/DOM adapters with explicit capability grants, bounded inputs, visible user authorization, diagnostics and deterministic failure behavior. No ambient filesystem, network, process, hardware, driver or privilege access is available in this foundation.

## Verification status

The current `checks.rpr` content is a source-level check definition. The applications catalogue states that those scenarios have not yet been executed by the Reaper parser/runtime in this delivery. A command-deck UI must display **Not run** until runtime/CI evidence exists; it must never promote source declarations to a passing test result.
