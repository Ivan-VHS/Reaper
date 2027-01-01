# Reaper application foundations and experiences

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
| Hyper-kinetic Charge | Telemetry, performance recommendations and approved profile controls |
| Judo | Permission review, capability-change requests and security-posture reporting |

## Layout and ownership

Six core product foundations own their domain directories and versioned application contracts. The repository also contains Reaper Studio Experience, VHS Foundry and the MEMENTO policy workspace; these have separate shell contracts and remain at their declared foundation/partial maturity:

- `domain.rpr` — pure, deterministic domain and policy functions;
- `main.rpr` — local demonstration entry point;
- `checks.rpr` — small PASS/FAIL smoke scenarios;
- `application.contract.json` — source target, maturity, safety boundaries and planned line budget.

LoLo additionally defines threads.rpr, threads.checks.rpr and the v1 thread archive schema. The persistent HARW storage adapter, content-addressed blob store and source-specific import adapters remain planned; the policy fixture does not claim that real conversation exports are already imported.

## Source target

The planning target is 20,000 Reaper source lines per product (120,000 across the six applications). The first increment is deliberately a compact foundation, not padded code. Current source counts must be measured from actual files and CI, never inferred from the target.

## Folder Command Decks

Each application folder has a tailored `COMMAND_DECK.md` with the same three-region operator contract:

| Application | Capability Index and workbench contract |
|---|---|
| Hyper-kinetic Charge | [COMMAND_DECK.md](hyper_kinetic_charge/COMMAND_DECK.md) |
| Judo | [COMMAND_DECK.md](judo/COMMAND_DECK.md) |
| LoLo | [COMMAND_DECK.md](lolo/COMMAND_DECK.md) |
| Omni | [COMMAND_DECK.md](omni/COMMAND_DECK.md) |
| PePe | [COMMAND_DECK.md](pepe/COMMAND_DECK.md) |
| Pomni | [COMMAND_DECK.md](pomni/COMMAND_DECK.md) |
| Reaper Studio Experience | [COMMAND_DECK.md](studio_experience/COMMAND_DECK.md) |
| VHS Foundry | [COMMAND_DECK.md](vhs_foundry/COMMAND_DECK.md) |

These are design/contract documents, not implemented native screens. Their state panels must preserve the distinction between Observed, Derived, Pending and Unknown evidence.

## Runtime boundaries

This increment does not provide a native DAK GUI, persistent storage, DOM service lifecycle, background tasks, network transport, filesystem indexing, live hardware telemetry, performance tuning or privilege changes. Application code currently works with deterministic values supplied by the caller.

System effects must be introduced through versioned DOM/DAK host contracts with explicit capabilities, user consent, quotas, diagnostics and failure handling. No application may fall back to ambient filesystem, network, process, device or privilege access. MEMENTO's browser shell uses browser-scoped local storage and a Service Worker cache; it does not provide native DAK UI, scheduled notifications while the browser is closed, or a push delivery service.

## Adjacent game-engine domain project

[HopeYouRise](hope_you_rise/README.md) is maintained as a separate game-engine domain project, not as a seventh entry in the six-application foundation suite above. Its real-time combat slice has its own Reaper source contract and C17 native policy core.

## Validation status

LoLo's new threads.checks.rpr fixture runs in the dedicated LoLo Thread Archive CI workflow. Existing application smoke files must still be assessed independently. A successful source upload is not compiler or product-completeness evidence.

## Status vocabulary

DONE requires shipped behavior and relevant passing verification. PARTIAL means a bounded slice or contract is delivered while the application backend remains incomplete. STUB is placeholder behavior, MISSING is not present, and DEPRECATED is superseded. A descriptor, payload validator or smoke scenario is not proof of an operational DAK application.
