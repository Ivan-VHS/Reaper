# Hyper-kinetic Charge — Folder Command Deck

**Purpose:** Read-only telemetry interpretation and guarded power/performance recommendations.

**Status:** foundation / specification-only operator workbench. This document defines the future folder-level command surface; it does not claim a native GUI, persistent state adapter or executed runtime.

## Three-region layout

| Region | Responsibility | Contents |
|---|---|---|
| **Left — Capability Index** | Discover the app's owned operations and contract sources | Domain functions, source files, capability status, dependencies and links to checks |
| **Center — Context Workbench** | Evaluate one bounded request against a supplied context | Input snapshot, selected domain operation, validation result, decision explanation and output preview |
| **Right — Live State, Schema & Execution Log** | Show exactly what is known and what was actually executed | App contract/maturity, schema version, current supplied-state snapshot, provenance, check result and diagnostic log |

## Capability Index

- temperature_band(celsius) — classify a caller-supplied temperature into sensor-invalid/cool/warm/hot/critical bands.
- load_percent(used, capacity) — bounded percentage calculation; non-positive capacity or usage yields zero, and usage at/above capacity clamps to 100.
- recommended_profile(temperature, battery_percent, load) — deterministic profile suggestion with thermal priority.
- boost_decision(user_approved, temperature, battery_percent, sensor_valid) — requires valid sensor evidence and explicit user approval; high temperature and low battery block boost recommendation.
- saas_telemetry_quota(...) and saas_service_health_summary(...) — deterministic summaries delegated to the shared SaaS module.

Canonical folder sources:
- `domain.rpr` — deterministic domain and policy rules.
- `main.rpr` — local demonstration entry point.
- `checks.rpr` — source-level smoke scenarios.
- `application.contract.json` — application purpose, source ownership, maturity and safety limits.

## Context Workbench

The workbench accepts an explicit context object and one selected domain operation. It must show the operation's inputs, result, policy path and any unmet preconditions. It must not silently obtain state from the host or treat a recommendation/admission result as a completed side effect.

Supported workbench actions in this foundation:
- Inspect a telemetry snapshot
- Evaluate temperature/load policy
- Preview a recommendation and its blocking reason
- Review the approval and host-adapter boundary

## Live State, Schema & Execution Log

- Telemetry input: caller-supplied only; live sensor source is not implemented.
- Recommendation state: advisory only; no power profile is applied.
- Hardware control: unavailable; no clock, voltage, power-limit, fan or firmware writes.
- Evidence quality: unknown sensor provenance must remain unknown and cannot be treated as a valid measurement.

Every displayed state item must carry one of these evidence labels:
- **Observed** — supplied by a named source with a timestamp and provenance.
- **Derived** — deterministic result computed from observed or explicitly supplied inputs.
- **Pending** — required adapter, UI, persistence or test infrastructure is not yet implemented.
- **Unknown** — evidence is absent or cannot be validated; it must not be converted to false or zero unless the domain function explicitly defines that behavior.

## Capability and safety boundary

The command deck is a policy-driven operator surface, not an authority escalation path. All future host effects must pass through versioned DAK/DOM adapters with explicit capability grants, bounded inputs, visible user authorization, diagnostics and deterministic failure behavior. No ambient filesystem, network, process, hardware, driver or privilege access is available in this foundation.

## Verification status

The current `checks.rpr` content is a source-level check definition. The applications catalogue states that those scenarios have not yet been executed by the Reaper parser/runtime in this delivery. A command-deck UI must display **Not run** until runtime/CI evidence exists; it must never promote source declarations to a passing test result.
