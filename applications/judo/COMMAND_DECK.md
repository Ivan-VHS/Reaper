# Judo — Folder Command Deck

**Purpose:** Permission review, trust policy, security posture reporting and remediation planning.

**Status:** foundation / specification-only operator workbench. This document defines the future folder-level command surface; it does not claim a native GUI, persistent state adapter or executed runtime.

## Three-region layout

| Region | Responsibility | Contents |
|---|---|---|
| **Left — Capability Index** | Discover the app's owned operations and contract sources | Domain functions, source files, capability status, dependencies and links to checks |
| **Center — Context Workbench** | Evaluate one bounded request against a supplied context | Input snapshot, selected domain operation, validation result, decision explanation and output preview |
| **Right — Live State, Schema & Execution Log** | Show exactly what is known and what was actually executed | App contract/maturity, schema version, current supplied-state snapshot, provenance, check result and diagnostic log |

## Capability Index

- risk_band(score) — deterministic invalid/low/medium/high risk classification.
- permission_label(is_declared, is_requested, is_approved) — reports undeclared, declared, approval-pending and approved-for-host-review states.
- finding_label(is_resolved, is_suppressed) — preserves the distinction between resolved, suppressed-with-reason and open findings.
- permission_decision(...) — denies undeclared capability, requires user approval, and escalates high-risk requests to manual security review.
- saas_permission_admission(...) — requires tenant access and the relevant role permission.

Canonical folder sources:
- `domain.rpr` — deterministic domain and policy rules.
- `main.rpr` — local demonstration entry point.
- `checks.rpr` — source-level smoke scenarios.
- `application.contract.json` — application purpose, source ownership, maturity and safety limits.

## Context Workbench

The workbench accepts an explicit context object and one selected domain operation. It must show the operation's inputs, result, policy path and any unmet preconditions. It must not silently obtain state from the host or treat a recommendation/admission result as a completed side effect.

Supported workbench actions in this foundation:
- Inspect a declared permission
- Evaluate an access request
- Review risk and approval state
- Preview a remediation checklist

## Live State, Schema & Execution Log

- Policy input: metadata and caller-supplied permission facts only.
- Host permission changes: not implemented; output is a review decision, not an OS grant.
- Audit provenance: source identity and evidence must be attached by a future host adapter.
- Unknown capability or missing tenant/role evidence: fail closed.

Every displayed state item must carry one of these evidence labels:
- **Observed** — supplied by a named source with a timestamp and provenance.
- **Derived** — deterministic result computed from observed or explicitly supplied inputs.
- **Pending** — required adapter, UI, persistence or test infrastructure is not yet implemented.
- **Unknown** — evidence is absent or cannot be validated; it must not be converted to false or zero unless the domain function explicitly defines that behavior.

## Capability and safety boundary

The command deck is a policy-driven operator surface, not an authority escalation path. All future host effects must pass through versioned DAK/DOM adapters with explicit capability grants, bounded inputs, visible user authorization, diagnostics and deterministic failure behavior. No ambient filesystem, network, process, hardware, driver or privilege access is available in this foundation.

## Verification status

The current `checks.rpr` content is a source-level check definition. The applications catalogue states that those scenarios have not yet been executed by the Reaper parser/runtime in this delivery. A command-deck UI must display **Not run** until runtime/CI evidence exists; it must never promote source declarations to a passing test result.
