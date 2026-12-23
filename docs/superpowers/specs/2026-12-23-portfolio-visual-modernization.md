# Portfolio UI Modernization — Design

## Intent
Make the working interface of each product deliberately designed and mutually coherent, not merely refresh landing pages. Users should see the same quality of navigation, panels, windows, catalogs, settings, forms, tables and interaction states wherever an app is used.

## Selected approach
A shared surface system plus local adapters. A single global reset would erase product identity and semantic colors; independent redesigns would duplicate effort. The shared grammar therefore governs layout rhythm, typography, control geometry, window chrome, states and focus, while each product retains its own information architecture, content, semantic accent colors and native runtime.

## Visual direction
- Canvas: deep near-black / graphite, with white or warm-white text.
- Surfaces: layered charcoal with subtle borders, restrained elevation and little or no heavy blur.
- Action: signal yellow for primary actions, focus and selected navigation, not body text or every secondary label.
- Status: distinct success, warning, error and informational colors retained for meaning.
- Typography: legible modern system stack, clear hierarchy, disciplined tracking and tabular numerals for metrics.
- Geometry: consistent 8/12/16 px radii, 4 px spacing rhythm, stable control heights and responsive grids.
- Motion: short transitions, disabled when reduced motion is requested.
- Accessibility: visible keyboard focus, adequate contrast, touch-sized controls and semantic disabled/read-only treatment.

## Coverage
The shared component contract covers app windows, title bars, command/tool bars, navigation rails and sidebars, workspace panes, cards and metrics, catalog/list rows, filter chips, search, settings sections, labels, toggles, selects, range controls, dialog actions, tables, empty/loading/error states and status bars. Shared CSS affects only web surfaces that import it. Native Win32 / Tk / Qt screens require adapters in their own UI runtime and are not implicitly covered.

## Non-goals and invariants
No functional rewrite, app merge, navigation restructuring, brand rename, dependency addition, server/cloud feature, or change to device/audio/security behaviors. Keep Duck named exactly Duck and the language named exactly Reaper. VentuSample remains offline-first; OPlague remains read-only; Kaskad mathematical claims and status semantics remain untouched; Kungen stays karate-only.

## Review focus
Check that surfaces not importing the shared stylesheet receive an adapter; dialogs/settings remain scrollable and keyboard-accessible at narrow widths; semantic states remain distinguishable; reduced-motion/high-contrast modes remain usable; shared selectors do not damage long-form content or domain-specific visualizations.
