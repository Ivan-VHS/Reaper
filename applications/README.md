# Reaper application shells and product foundations

This directory contains six core Reaper-language application foundations plus three separately scoped Reaper shell/policy workspaces. They are starter foundations with deterministic domain functions and local demonstrations, not completed or installable applications.

| Product | Responsibility |
|---|---|
| Omni | Unified workspace, registry and service overview |
| Pomni | Notes, tasks, reminders and personal knowledge |
| LoLo | Local communication and consent-aware message queue |
| PePe | File and digital-asset organization |
| Hyper-kinetic Charge | Read-only telemetry and safe performance recommendations |
| Judo | Permission review and security-posture reporting |
| Reaper Studio Experience | Design-system profiles, responsive constructors and evidence-governed evolution |
| VHS Foundry | Language intake, adapter registry, provenance and sandbox-gated execution planning |
| MEMENTO | Local-first reminder, digest and attention-policy workspace |

## Layout and ownership

Six core product foundations own their domain directories and versioned application contracts. The repository also contains Reaper Studio Experience, VHS Foundry and the MEMENTO policy workspace; these have separate shell contracts and remain at their declared foundation/partial maturity:

- `domain.rpr` — pure, deterministic domain and policy functions;
- `main.rpr` — local demonstration entry point;
- `checks.rpr` — small PASS/FAIL smoke scenarios;
- `application.contract.json` — source target, maturity, safety boundaries and planned line budget.

## Source budget

The planning target is 20,000 Reaper source lines per product (120,000 across the six applications). The first increment is deliberately a compact foundation, not padded code. Current source counts must be measured from actual files and CI, never inferred from the target.

## Runtime boundaries

This increment does not provide a native DAK GUI, persistent storage, DOM service lifecycle, background tasks, network transport, filesystem indexing, live hardware telemetry, performance tuning or privilege changes. Application code currently works with deterministic values supplied by the caller.

System effects must be introduced through versioned DOM/DAK host contracts with explicit capabilities, user consent, quotas, diagnostics and failure handling. No application may fall back to ambient filesystem, network, process, device or privilege access.

## Validation status

The `checks.rpr` files define smoke-check scenarios, but those scenarios have not been executed by the Reaper parser/runtime in this delivery. Uploading source is not compiler, test or product-completeness evidence.

## Status vocabulary

- `DONE` — shipped behavior with relevant passing verification.
- `PARTIAL` — a bounded slice or contract is delivered; the application backend remains incomplete.
- `STUB` — placeholder behavior.
- `MISSING` — not present.
- `DEPRECATED` — superseded.

A descriptor, payload validator or smoke scenario is not proof of an operational DAK application.
