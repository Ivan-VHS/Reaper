# Clo Reaper Studio — Constructivist Visual System v1.1 / Warm Atelier

Status: design contract / implementation blueprint  
Source direction: user-supplied Warm Atelier photograph and shared Ivan-VHS visual contract  
Scope: Studio shell, editor workspace, toolchain/IR inspection, diagnostics, debugger, projects, policies and telemetry

## Intent

Translate the reference's disciplined grid, high-contrast surfaces, restrained cyan/red accents, compact status chrome, layered cards and light/dark themes into Reaper's own developer-workbench identity. This is **not** an AetherOS skin or a mobile operating-system clone. Reaper remains a flow-first systems language and Studio is a native desktop language workbench.

The existing Studio command and capability contracts remain authoritative. The visual layer may present a capability only when its service is implemented and verified; labels such as *planned*, *partial*, *simulated*, *delegated* and *unavailable* must remain visible and unambiguous.

## Design principles

1. **Constructive grid, not decoration.** Use a consistent 8 px spacing rhythm, 12-column desktop layout where practical, alignment rails, strong section rules and deliberate asymmetric headers. Avoid ornamental gradients that reduce code readability.
2. **Editor is the primary surface.** Source text, diagnostics, navigation and build/debug state take precedence over dashboard cards. Home is a project/continuation view, not the permanent center of the IDE.
3. **Evidence over synthetic metrics.** Never hard-code successful tests, cost per agent step, latency, clean security audits or green health indicators. Display actual result provenance, timestamp, target, revision and status—or “Not measured”.
4. **One semantic color, one meaning.** Champagne or burgundy = focus/selection and primary action; red/clay = blocking error or destructive boundary; green = verified success; amber = warning/partial; muted violet = secondary analysis. Color is always paired with text/icon.
5. **Capability-aware actions.** Commands are rendered from Studio's capability/action contract. Disabled or absent service means disabled action with a reason, not a simulated success.
6. **Native desktop first, adaptive compact layout second.** The phone-frame, fake status bar, fake 5G and Dynamic Island from the reference are not carried into the desktop IDE. Compact layouts collapse panels and preserve keyboard workflows.

## Tokens

Use CSS custom properties or the native UI theme equivalent. These values are starting tokens and must be reconciled with existing Studio theme infrastructure before implementation.

| Token | Dark | Light |
|---|---|---|
| Stage / window | #211A16 | #E5E7DD |
| Main surface | #2D211B | #F4EFE7 |
| Raised surface | #3B2C24 | #FBF8F1 |
| Card surface | #5C4539 | #E1DAC8 |
| Primary text | #F5EFE6 | #2D211B |
| Secondary text | #BFA690 | #5C4539 |
| Focus / selection | #E1DAC8 | #612D22 |
| Blocking error / destructive | #D98176 | #96382F |
| Verified green | #95B69A | #376247 |
| Warning amber | #E2B67A | #815C2E |
| Analysis violet | #B1947B | #786579 |

- Border: low-contrast neutral, with a stronger border for keyboard focus and active panes.
- Radius: 6–10 px for workbench controls, 12–16 px for grouped surfaces; avoid oversized phone-like rounding.
- Typography: system UI for navigation, readable monospace for source, IR, terminal and numeric telemetry. Use tabular numerals for counters.
- Motion: short, reduced-motion-aware transitions; no perpetual status pulse except a real active operation.

## Workbench composition

### Application frame
- Title/menu and command palette affordance.
- Project/workspace context with current branch/revision only when sourced.
- Activity rail: Projects, Editor, Compiler, Diagnostics, Debugger, IR, Conformance, Plugins, Search, Settings.
- Main work area with movable/collapsible tool panes and persisted layout profiles (balanced, editor-first, review, debug) already represented by the Studio shell contract.
- Bottom status strip: language service, current file/position, encoding/line endings, diagnostics count, active target and operation state—each only when available.

### Home / project overview
- Recent local projects and explicit open/create actions.
- Resume last workspace, current task or recent diagnostics.
- Toolchain readiness panel listing detected/verified components and their evidence.
- Conformance snapshot with real corpus totals and last run metadata.
- No fabricated eco score, token budget or agent “self-heal” health badge.

### Editor
- Source editor owns the largest area; syntax and semantics come from the canonical Reaper language service.
- File tabs show dirty/read-only state and explicit save status.
- Diagnostics inline and in a filterable list; click navigates to source.
- Completion, hover, definition and references retain current documented limitations.
- Optional minimap/overview only if it does not impair accessibility or large-file performance.

### Compiler / IR inspector
- Pipeline stages presented as a trace: input, parse, semantic checks, lowering/IR, backend and artifact.
- Each stage has evidence status: verified, partial, not implemented, failed, cancelled.
- HIR/MIR or execution data is displayed only when produced by the selected implementation; inspection projections are labeled as projections, not native compiler output.
- Diff/compare view for revision or backend results, with source spans and provenance.

### Diagnostics / conformance
- Severity, stable diagnostic code, source range, subsystem and actionable explanation.
- Conformance fixtures grouped by feature and expected/observed outcome.
- Test run summary includes command, target, commit/revision, duration and exact pass/fail/skip counts.
- Failure states are visually prominent; a partial run never receives a full-success badge.

### Debugger
- Source, call stack, locals, breakpoints and execution controls.
- Controls reflect DAP availability; unsupported conditional breakpoints, evaluate, step-out and other absent handlers are not exposed as active.
- Launch is limited to trusted local source and documented runtime boundaries.

### Security / capability policy
- Capability inventory, requested versus granted authority, trust status and audit evidence.
- Destructive or privileged actions require the confirmation and capability checks already defined by the Studio shell.
- Secret scanning is a real configured check, not a claim based on a simplistic UI regex.
- Policy switches show the actual persisted value and explain effects; no client-only toggle may imply backend enforcement.

### Event and operation log
- Structured entries: time, severity, subsystem, operation ID, revision and message.
- Filter, copy and clear controls; clearing the view must not delete authoritative audit records.
- Never inject untrusted log/source text as HTML. Render as text and preserve escaping.

## Responsive behavior

- Wide desktop: activity rail + editor + optional right inspector + bottom diagnostics.
- Medium width: inspector becomes a tabbed/collapsible pane; retain editor and diagnostics.
- Narrow/mobile: single active workspace, accessible navigation drawer, no simulated phone chassis. Editing remains usable but advanced multi-pane workflows may be compacted.
- Respect safe areas, keyboard navigation, visible focus, contrast, text scaling and reduced motion.

## Acceptance gates

- [ ] Reuse the existing Studio shell, page/action contracts and capability checks; no parallel fake application state.
- [ ] Reconcile tokens with the current native Windows Studio UI toolkit and existing theme settings.
- [ ] Every displayed metric/status is sourced from a service or explicitly marked unavailable/unmeasured.
- [ ] No new frontend dependency without a documented repository-level decision.
- [ ] UI actions dispatch through the existing command/service boundary; UI does not execute compiler/runtime logic itself.
- [ ] Test navigation, layout profiles, theme persistence, focus/keyboard paths, scaling and narrow layouts.
- [ ] Test stale worker results, failed/cancelled operations, read-only buffers, denied capabilities and unsupported features.
- [ ] Capture real screenshots from the implemented application and update README only after the UI exists and is verified.

## Implementation boundary

This document defines the visual and interaction contract. It does not claim that the referenced HTML prototype has been integrated into the native Studio runtime, nor that any compiler, debugger, security or hardware capability has been upgraded by a design change. Implementation must proceed in focused changes against the current Studio architecture, with build/test evidence and screenshots from the actual application.
