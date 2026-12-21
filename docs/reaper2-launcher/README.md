# Reaper2 Launcher — design handoff

**Status:** design concept / static preview  
**Figma source:** https://www.figma.com/design/Ewx8QDIi3E1iKycks5wcbA  
**Target product:** Reaper2 — the central ecosystem launcher and installation manager.

## What is included

- `index.html` — semantic, responsive desktop-launcher preview.
- `launcher.css` — layout and component styles.
- Figma — editable design layers, not a flattened screenshot.

The visual direction follows the repository's canonical **IVHS Triad 22** system: Obsidian Ink / Carbon Signal / Asphalt Core surfaces, Pure Chalk typography and Solar Punch actions. Interface typography uses Inter in accordance with UTS-30.

## Screen structure

1. Global header with Reaper2 identity, search affordance and preview channel.
2. Workspace navigation for Overview, Applications, Install queue, Runtime & SDK, Plugins and Settings.
3. Featured Reaper2 panel.
4. Application catalogue with category filters and featured product cards.
5. Install-plan summary with selected product, component checklist and pending storage/destination information.

## Catalogue qualification

The nine cards shown are **featured design entries**, not a complete package registry or a claim that every product is currently installable. The Reaper repository documents six application foundations — Omni, Pomni, LoLo, PePe, Hyper-kinetic Charge and Judo — as starter projects rather than completed installable applications. The wider ecosystem also has separately owned products and tools.

Before enabling installation, Reaper2 needs an authoritative, versioned package manifest that resolves:
- canonical product identity, owning repository and supported release channel;
- package version, target platform/architecture and dependency graph;
- signed artifact URL, checksum, signature/provenance and compatibility constraints;
- installable feature/components, disk-space estimate and destination policy;
- uninstall/rollback metadata and migration behavior.

The catalogue should be populated from that manifest rather than hardcoded display names. Product ownership and maturity must remain visible.

## Deliberate preview boundaries

This preview does **not** download, verify, install, update, remove or launch applications. Search, filters, navigation, install controls, package status, storage usage and destination are presentation-only. The summary intentionally says “Pending” / “Choose during setup”; no package size, verified signature, installed state or successful operation is fabricated.

Implementation should keep orchestration in Reaper services and route privileged/native effects through explicit, versioned host contracts and capability checks. Do not turn this static page into a second installer backend.

## Local preview

Open `index.html` in a browser from the repository checkout. It imports the shared palette and typography adapters from `design-system/`, so retain the relative path when moving this directory.

## Verification

This is a documentation and static-UI handoff. No runtime installer, package service or repository application has been implemented or tested by this change.
