# MORA — Future Dirty Swag & Uptown Bounce 2026

## Product and interaction direction

MORA is the shared visual system across Ivan-VHS desktop, mobile-web and native application surfaces. Future Dirty Swag supplies the dense, weighty material foundation; Uptown Bounce supplies deliberate vertical rhythm, confident motion and crisp pressed feedback. The result is tactile, high-contrast and operational—not a decorative glass dashboard.

## Core visual contract

- Dark and Light are the only canonical theme names: **MORA Dark** and **MORA Light**. Legacy product aliases may remain in source for compatibility, but they resolve to these palettes.
- The base palette uses smoked charcoal, warm porcelain, walnut, brushed gold and a restrained cool secondary signal. Each product may select a semantic brand accent from `productAccents` without changing the common surface, text, focus or status roles.
- Surfaces are opaque by default. Glass is an optional frame/material treatment; editors, tables, parameter controls, diagnostics and critical actions remain solid and readable.
- Buttons use a light top bevel, a defined lower edge, hover lift and pressed sink. No motion is required to understand an action.
- Use 4 px base spacing on an 8 px grid. Hit targets remain at least 44 logical px. Corners are compact and architectural rather than pill-shaped.
- UI text uses system-native fallbacks; code, IDs, hashes, telemetry and mathematical notation use a stable monospace face.

## Motion contract

Feedback is 90 ms, standard transitions 150 ms and spatial movement 210 ms. The Uptown spring curve is `cubic-bezier(.22, 1.2, .36, 1)`; it is reserved for navigation, drawers, dock selection and other non-critical transitions. No spring motion is applied to data acquisition, benchmark execution, audio callbacks, safety confirmations or scientific evidence state. Reduced-motion disables non-essential motion; eco mode caps it at 80 ms.

## Shared component anatomy

- **BrandStrip:** compact product mark, product name, workspace and runtime/connection state.
- **NavigationRail:** stable hierarchy, selected state and predictable back/home route on narrow layouts.
- **CommandSurface:** keyboard-first quick actions; only declared actions are executable.
- **MetricTile:** label, value, unit, source and freshness status; never fabricated readings.
- **EvidenceRow:** status word + icon + source reference + timestamp.
- **InspectorPanel:** identity, properties, dependencies, warnings and permitted actions.
- **TactileButton:** idle / hover / focus / pressed / disabled states with accessible focus.
- **StatusBar:** workspace, active session, runtime state, jobs and trust boundary.

## Product screen allocation

| Repository | Primary workspace | Supporting surfaces |
|---|---|---|
| Reaper | Code Studio | file/project tree, editor, diagnostics/output, debugger, command palette, theme/settings |
| Pytyliki | Processor Lab | CPU/topology, bounded benchmarks, memory, diagnostics, audio tools, evidence/report |
| DAK | DuckOS / MORA desktop | application launcher, workspaces, windows, notifications, system settings and command palette |
| OPlague | Device Workbench | read-only inventory, bus topology, driver evidence, package forge and inspection details |
| VentuSample | Audio Workshop | generation controls, sampler/tempo, presets, DSP lab, render queue and logs |
| Kaskad | Research Atlas | theory, definitions, claims, proofs, counterexamples, computational evidence and references |

## Engineering boundaries

The theme is presentation-only. It cannot authorize a process, expand a tenant capability, run a benchmark, change an audio signal path, mutate a driver/firmware, create proof evidence or promote a release. Each product keeps its native stack and data ownership. Kaskad remains a static read-only projection of canonical research sources.
