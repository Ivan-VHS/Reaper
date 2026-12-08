# Reaper application foundations and experiences

This directory contains six independent Reaper-language application foundations with deterministic domain functions and local demonstrations. MEMENTO is a focused, installable browser experience built over Pomni; it does not create a second canonical notes domain or claim to be a native DAK application.

| Product | Responsibility |
|---|---|
| Omni | Unified workspace, registry and service overview |
| Pomni | Notes, tasks, reminders and personal knowledge |
| LoLo | Local communication and consent-aware message queue |
| PePe | File and digital-asset organization |
| Hyper-kinetic Charge | Read-only telemetry and safe performance recommendations |
| Judo | Permission review and security-posture reporting |\n| MEMENTO | Living-sticker experience over Pomni: linked intent cards, return checkpoints and attention-aware reminders (responsive PWA) |

## Layout and ownership

Each product owns its own directory and versioned application contract:

- `domain.rpr` — pure, deterministic domain and policy functions;
- `main.rpr` — local demonstration entry point;
- `checks.rpr` — small PASS/FAIL smoke scenarios;
- `application.contract.json` — source target, maturity, safety boundaries and planned line budget.

## Source budget

The planning target is 20,000 Reaper source lines per product (120,000 across the six applications). The first increment is deliberately a compact foundation, not padded code. Current source counts must be measured from actual files and CI, never inferred from the target.

## Runtime boundaries

This increment does not provide a native DAK GUI, persistent storage, DOM service lifecycle, background tasks, network transport, filesystem indexing, live hardware telemetry, performance tuning or privilege changes. Application code currently works with deterministic values supplied by the caller.

System effects must be introduced through versioned DOM/DAK host contracts with explicit capabilities, user consent, quotas, diagnostics and failure handling. No application may fall back to ambient filesystem, network, process, device or privilege access. MEMENTO's browser shell uses browser-scoped local storage and a Service Worker cache; it does not provide native DAK UI, scheduled notifications while the browser is closed, or a push delivery service.

## Validation status

The foundation `checks.rpr` files define smoke-check scenarios; their execution state must be recorded by CI, not inferred from their presence. MEMENTO has separate Node policy tests and a Chromium interaction smoke record; its Reaper `.rpr` policy still requires reference-runtime CI evidence. Uploading source is not compiler, test or product-completeness evidence.

## Status vocabulary

- `DONE` — shipped behavior with relevant passing verification.
- `PARTIAL` — a bounded slice or contract is delivered; the application backend remains incomplete.
- `STUB` — placeholder behavior.
- `MISSING` — not present.
- `DEPRECATED` — superseded.

A descriptor, payload validator or smoke scenario is not proof of an operational DAK application.
