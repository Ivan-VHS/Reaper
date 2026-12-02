# Six Reaper applications for DAK

## 🧸 Kids’ Corner

**What is this?** This folder contains six separate starter projects for Reaper-based applications. Think of them as six workbenches, each for a different job.

**How do I use it?** Choose one application from the table, open its own directory, and read its own contract before trying anything.

**Remember:** A starter project is not automatically a finished, installable app. Check each app’s own status and instructions.

**Little dictionary:** application = a tool for one job; starter = a beginning; status = what is ready today.

Six independent Reaper-language application foundations live here:

| Product | Responsibility |
|---|---|
| Omni | Unified workspace, registry and service overview |
| Pomni | Notes, tasks, reminders and personal knowledge |
| LoLo | Local communication, consent-aware drafts and branch-preserving thread archive |
| PePe | File and digital-asset organization |
| Hyper-kinetic Charge | Read-only telemetry and safe performance recommendations |
| Judo | Permission review and security posture reporting |

## Layout

Each product owns its own directory and versioned application contract:

- domain.rpr — pure, deterministic domain and policy functions;
- main.rpr — runnable local demonstration;
- checks.rpr — small PASS/FAIL smoke scenarios;
- application.contract.json — source target, maturity, safety boundaries and planned line budget.

LoLo additionally defines threads.rpr, threads.checks.rpr and the v1 thread archive schema. The persistent HARW storage adapter, content-addressed blob store and source-specific import adapters remain planned; the policy fixture does not claim that real conversation exports are already imported.

## Source target

The target is 20,000 Reaper source lines per product (120,000 across the six applications). The first increment is deliberately a compact foundation, not padded code. Current source counts must be recorded from the actual files and CI, not guessed from the target.

## Runtime boundaries

This increment does not claim to provide a native DAK GUI, persistent storage, DOM service lifecycle, background tasks, network transport, filesystem indexing, live hardware telemetry, performance tuning, or privilege changes. The application code currently works with deterministic values supplied by the caller.

System effects must be introduced through versioned DOM/DAK host contracts with explicit capabilities, user consent, quotas, diagnostics and failure handling. No application may silently fall back to ambient filesystem, network, process, device or privilege access.

## Validation status

LoLo's new threads.checks.rpr fixture runs in the dedicated LoLo Thread Archive CI workflow. Existing application smoke files must still be assessed independently. A successful source upload is not compiler or product-completeness evidence.

## Status vocabulary

DONE requires shipped behavior and relevant passing verification. PARTIAL means a bounded slice or contract is delivered while the application backend remains incomplete. STUB is placeholder behavior, MISSING is not present, and DEPRECATED is superseded. A descriptor, payload validator or smoke scenario is not proof of an operational DAK application.
