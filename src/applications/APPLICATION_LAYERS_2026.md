# Reaper Studio and Application Suite — Functional Layers 2026

**Scope:** expand the existing language/IDE product and six Reaper application foundations. The six applications are currently domain-rule demonstrations, not installable finished products. This plan does not claim otherwise.

## Reaper Studio

Reaper Studio is the user-facing development environment. Complete it around one compiler-service API shared with CLI, LSP and DAP:

- **Workspace cockpit:** recent projects, workspace health, target matrix, active tasks and recoverable sessions.
- **Project and package explorer:** typed project manifest, dependency graph, package lockfile, source/resource navigator and offline cache.
- **Editor intelligence:** semantic navigation, symbol/type/effect inspectors, safe rename, extract/inline previews, formatter and code actions.
- **Build and test centre:** target-aware build profiles, test discovery, test history, rerun-failed action, fixture browser and reproducible build receipts.
- **Debug and performance desk:** DAP breakpoints, watch expressions, stack/locals, execution trace, allocation and runtime profiling where the target supports it.
- **Compiler diagnostics:** stable codes, related locations, explanation, suggested fix and regression link.
- **Release and environment manager:** toolchain discovery, target compatibility, environment validation, signed artifact metadata and rollback of workspace settings.
- **Studio platform:** command palette, keyboard-first navigation, resizable panels, localization, accessibility, crash recovery and extension permissions.

## Six DAK application foundations

Every app gets the same lifecycle shell: manifest validation, onboarding, workspace state, search, activity/history, settings, localization, diagnostics, export/backup and capability-aware host adapters. Product-specific layers remain separate.

### Omni — workspace and service centre
App catalogue with installed/available/disabled states; workspace switcher; service dependency graph; health timeline; event inbox; notification routing; capability review; recovery snapshots; explainable launch failures.

### Pomni — personal knowledge and planning
Quick-capture inbox; notes and task board; dependency-aware planning; calendar and recurrence; snooze/quiet-hours policy; backlinks and topic graph; full-text search; archive and portable export. MEMENTO remains the owner of formal task/memo/alert record contracts where cross-product linking is required.

### LoLo — local communication
Contact book; consent ledger; conversation threads; draft composer; bounded outbox; delivery receipts and retry policy; attachment safety/size checks; local search and archive; transport adapters disabled until configured and approved.

### PePe — digital asset library
Metadata-first library; collections and smart filters; content fingerprints; duplicate review; format/preview adapters; safe move/delete plans; import queue; provenance and licence notes; backup, export and integrity checks. No file operation runs from a catalogue preview alone.

### Hyper-kinetic Charge — performance observatory
Sensor registry; telemetry quality and freshness; time-series snapshots; thermal/battery/load context; profile comparisons; benchmark history; recommendation explanations and confidence. Keep the first product mode read-only; no firmware, voltage, clock or scheduler mutation through a recommendation surface.

### Judo — permission and trust desk
Capability inventory; requested-versus-granted diff; application identity/provenance; trust findings; policy exceptions with expiry; risk scoring; audit history; remediation plans and verification receipts. Judo reports and prepares proposals; it does not grant privileges or silently change policy.

## Shared application contracts

Use versioned app manifest, workspace state, capability request, event, notification, task, attachment, audit receipt and backup manifest contracts. All system effects pass through explicit DAK host interfaces with caller identity, scope, quotas, consent and structured result codes. No ambient filesystem, network, process, device or privilege access.

## Verification gates

Every workflow needs success, empty, loading, permission-denied, offline, cancellation, partial-failure and recovery states. Tests cover invalid manifests, stale host data, denied capabilities, duplicate delivery, quota exhaustion, restore verification and interrupted writes. A feature advances through specified → implemented → tested → integrated → release-verified; line count is not a completion metric.

**Delivery:** P0 shared lifecycle shell and one vertical workflow per product. P1 persistence, search, history, import/export, notifications and recovery. P2 approved adapters, extension ecosystem, cross-app linking and release/distribution.

**Definition of complete:** each app can be installed, launched, used for its central workflow, recover its state, explain failures and export its data without claiming capabilities its host has not verified.