# LoLo — Folder Command Deck

**Purpose:** Local communication, contact profiles, consent-aware drafts and bounded outbound queue.

**Status:** foundation / specification-only operator workbench. This document defines the future folder-level command surface; it does not claim a native GUI, persistent state adapter or executed runtime.

## Three-region layout

| Region | Responsibility | Contents |
|---|---|---|
| **Left — Capability Index** | Discover the app's owned operations and contract sources | Domain functions, source files, capability status, dependencies and links to checks |
| **Center — Context Workbench** | Evaluate one bounded request against a supplied context | Input snapshot, selected domain operation, validation result, decision explanation and output preview |
| **Right — Live State, Schema & Execution Log** | Show exactly what is known and what was actually executed | App contract/maturity, schema version, current supplied-state snapshot, provenance, check result and diagnostic log |

## Capability Index

- message_state(is_sent, is_draft) — resolves sent/draft/queued status.
- queue_has_room(queued, limit) — evaluates bounded local queue capacity.
- outbound_decision(...) — distinguishes missing consent, blocked recipient/content, local queue admission and network-adapter readiness.
- attachment_decision(...) — requires local source, permitted size and user approval before an adapter may transfer an attachment.
- saas_safe_message_preview(...) and saas_outbound_rate_check(...) — delegates text preview and bounded rate policy to shared utilities.

Canonical folder sources:
- `domain.rpr` — deterministic domain and policy rules.
- `main.rpr` — local demonstration entry point.
- `checks.rpr` — source-level smoke scenarios.
- `application.contract.json` — application purpose, source ownership, maturity and safety limits.

## Context Workbench

The workbench accepts an explicit context object and one selected domain operation. It must show the operation's inputs, result, policy path and any unmet preconditions. It must not silently obtain state from the host or treat a recommendation/admission result as a completed side effect.

Supported workbench actions in this foundation:
- Inspect a conversation/draft snapshot
- Evaluate queue capacity
- Preview outbound consent decision
- Review attachment-size and local-source gates

## Live State, Schema & Execution Log

- Drafts and queue decisions: deterministic domain evaluation; durable storage is pending.
- Outbound transport: not implemented; READY_FOR_NETWORK_ADAPTER is not proof of a connected transport.
- Consent: must be explicit and tied to the recipient/content request.
- Attachments: local metadata only; no ambient file access.

Every displayed state item must carry one of these evidence labels:
- **Observed** — supplied by a named source with a timestamp and provenance.
- **Derived** — deterministic result computed from observed or explicitly supplied inputs.
- **Pending** — required adapter, UI, persistence or test infrastructure is not yet implemented.
- **Unknown** — evidence is absent or cannot be validated; it must not be converted to false or zero unless the domain function explicitly defines that behavior.

## Capability and safety boundary

The command deck is a policy-driven operator surface, not an authority escalation path. All future host effects must pass through versioned DAK/DOM adapters with explicit capability grants, bounded inputs, visible user authorization, diagnostics and deterministic failure behavior. No ambient filesystem, network, process, hardware, driver or privilege access is available in this foundation.

## Verification status

The current `checks.rpr` content is a source-level check definition. The applications catalogue states that those scenarios have not yet been executed by the Reaper parser/runtime in this delivery. A command-deck UI must display **Not run** until runtime/CI evidence exists; it must never promote source declarations to a passing test result.
