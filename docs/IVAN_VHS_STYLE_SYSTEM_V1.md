# Ivan-VHS Style System

**Version:** 1.0.0  
**Owner:** Ivan-VHS  
**Scope:** portfolio identity, native interfaces, engineering practice, creative tools, documentation and cross-repository integration.  
**Status:** normative portfolio standard; owning-repository architecture and safety contracts remain authoritative.

> One authored system. Twelve distinct instruments.

## 1. Purpose and source hierarchy

Ivan-VHS is an authored design and engineering language, not a theme pasted onto every application. It connects industrial visual composition, analog signal references, tactile controls, disciplined software architecture and evidence-led delivery. Each product remains recognisable by its purpose, data and interaction model.

Apply source precedence in this order: (1) explicit current product and safety contracts in the owning repository; (2) this portfolio identity and engineering standard; (3) the canonical IVHS Portfolio Design System 2027 and Modern Editorial Experience System; (4) local historical concepts that do not conflict with the preceding sources.

This document composes the portfolio identity with existing contracts. It does not replace product architecture, add a second UI framework or authorise a blanket rewrite.

## 2. Authorial identity

Ivan-VHS is the authored identity behind a portfolio of systems software, native workbenches, research environments, creative tools and media applications. The identity is expressed through deliberate structure, distinct product character, tactile but restrained materials, exact terminology and a visible relationship between user actions and real outcomes.

The writing voice is confident, human, concise and technically specific. Separate facts, implementation status, proposals and hypotheses. Avoid inflated claims, synthetic telemetry and generic promotional language.

The visual identity is grounded in black, white and signal yellow; industrial geometry; expressive typography; layered surfaces; and selected VHS/CRT references. Musical influences such as East Coast hip-hop, Dipset, Trap, vinyl chops and MPC-oriented rhythm inform composition, pacing, contrast and tactile control language. They do not justify adding audio engines to unrelated products.

## 3. Five principles

- **Signal:** yellow marks primary action, focus, selection and important boundaries. It is a controlled accent, not a colour for every heading, icon or border. Status always has a label or icon as well as colour.
- **Material:** graphite, anodised metal, glass, paper and hardware-panel cues clarify hierarchy, state or affordance. Decoration without a task purpose is removed.
- **Rhythm:** spacing, typography, alignment and state transitions follow a repeatable system. Dense professional surfaces remain dense where the work requires it; they do not become collections of identical cards.
- **Evidence:** a plan is not execution; a process exit is not verified packaging; a render request is not rendered media; a UI preview is not proof of kernel capability; a merge request is not a completed merge. Unknown, unavailable, stale, partial, failed and successful states remain distinct.
- **Authorship:** each product keeps its own vocabulary, domain layout, data semantics and specialist interactions. Shared identity must not make all applications look or behave identically.

## 4. Colour and semantic roles

Use the owning repository's canonical token files and native adapter. The reference family is near-black/graphite for structure, white/chalk/paper for content, signal yellow for action and focus, and product-approved semantic colours for success, warning, error and information.

Reference values include void #070809, carbon #111315, steel #1A1E21, raised surface #252B2F, chalk #F3F2EC, paper #E6E3D9 and signal #FFD400. These are reference tokens, not permission to overwrite established local values. Current IVHS tokens and product adapters remain authoritative where more specific.

A light presentation is not a mechanical inversion of dark mode. Use a warm paper or approved light canvas, graphite text, clear borders and a contrast-tested accent. Preserve approved exceptions such as OPlague's security palette, Kungen's editorial identity, Potreby's fighter/data colours and VentuSample's audio signal colours.

Never recolour source data for brand uniformity: waveforms, spectra, loudness, measurements, mathematical notation, proof state, hardware severity, combat telemetry, syntax and diagnostics retain their domain meaning.

## 5. Geometry, depth and materials

Use a 4 px base unit and a practical 4/8/12/16/24/32/48 px rhythm, adapted to the host toolkit and task density. Frequent desktop actions are typically 40-44 logical px; touch targets should be at least 44 px where practical. Radius and grid follow the existing component toolkit.

The five functional planes are: Foundation; Work Surface; Glass Panel; Floating Control; Focus/Modal. Glass should be noticeable where it improves spatial understanding: translucent surfaces, background blur, edge highlights and contact shadows may be used in shell chrome and floating controls. Do not blur critical text, source code, measurements, logs, formulas, waveforms or evidence tables. Provide opaque fallbacks, high-contrast behaviour, reduced-motion handling and a low-resource path. Do not claim GPU acceleration without a measured rendering path.

## 6. VHS / CRT and analog references

VHS references signal, recording, source, time and analog memory. Scanlines, timecodes, source labels, registration marks, signal bars, restrained grain and chromatic offsets belong in hero surfaces, artwork, selected transitions and explicit artistic modes.

Keep source code, logs, forms, tables, diagnostics, formulas, frame data and measurements clean and opaque. Analog effects must not reduce contrast, obscure controls or compete with the task. Reduced-motion and low-power modes suppress nonessential effects.

## 7. Typography and content

Use functional roles: expressive display headings; neutral interface text; monospaced code, paths, hashes and measurements; comfortable editorial type for sustained reading; and secondary micro-labels that never carry essential state alone.

IBM Plex, Inter, JetBrains Mono, Fira Code and platform-native fonts are candidates subject to language coverage, licensing and availability. Do not require remote font downloads at runtime. Preserve searchability, semantic headings, meaningful alt text and explicit action labels.

Use action verbs consistently: Preview, Validate, Apply, Commit, Publish and Rollback describe different operations. One control must not conceal several consequences.

## 8. Interaction and accessibility

Controls expose normal, hover, pressed, selected, disabled and keyboard-focus states as appropriate. Icon-only controls have accessible names. Focus order is predictable; Escape dismisses transient UI where safe and focus returns to the invoking control. Preserve search/filter context.

Loading, empty, partial, stale, unavailable, failed and successful states are distinct. Show progress only when a real operation reports it. Errors identify the failed operation, affected object, useful context and safe recovery step.

Target WCAG 2.2 AA contrast where applicable: 4.5:1 for normal text and 3:1 for large text and essential non-text indicators. Test supported text scales and high-DPI settings. Reduced motion removes spatial travel and decorative animation without removing state feedback.

## 9. Engineering voice and code craft

Code is idiomatic to its actual language and host. Prefer meaningful names, short functions with one responsibility, explicit state transitions, bounded resources and direct execution paths. Avoid unnecessary wrappers, parallel abstractions, duplicate registries and architecture created only for appearance.

- **quack_guard:** validate empty, malformed, oversized or unauthorised input at the boundary where it enters domain logic.
- **glide_flow:** use clear sequential flow, early returns and explicit side effects; avoid unnecessary nesting and hidden global behaviour.
- **moon_care:** comments explain invariants, constraints and non-obvious decisions, not the obvious next line.

Errors keep context and a recovery path. File operations account for path traversal, symlinks, permissions, atomic writes and partial failure. External commands use argument arrays, bounded timeouts and cancellation; do not interpolate untrusted values into a shell. Tests demonstrate observable behaviour, including negative and recovery cases.

Names and contracts are stable interfaces. Keep **Reaper** exactly as the programming-language name. Preserve repository-defined diagnostic namespaces, ABI identifiers, serialisation formats and compatibility guarantees.

## 10. Native architecture and integration

Application/runtime UI belongs to the native stack already chosen by each repository. Do not introduce HTML, CSS, JavaScript, Electron or WebView as a new application runtime dependency. Existing static documentation, demos and build tooling are assessed separately and must not be removed blindly.

Keep kernel, ABI, drivers, services, desktop shell, application, domain engine, developer tools, CI and release pipeline as distinct responsibilities. Connect them through versioned API/schema contracts, typed manifests, evidence snapshots and operation receipts. UI adapters do not duplicate domain logic or bypass permissions.

Prefer integration over new subsystems: reuse existing services, command registries, token sources, tests and adapters. Add a component only for a genuine capability gap. Never copy an upstream file over a product-owned implementation without identifying its canonical source and conflict policy.

## 11. Twelve product profiles

| Repository | Product ownership | Identity application |
|---|---|---|
| DAK | DAK OS / Mora desktop, system shell, app catalogue and platform services | Black/white/signal-yellow shell; native Qt; kernel and service boundaries remain explicit. |
| Reaper | Programming language, compiler, runtime and Studio | Precise technical editor; code, diagnostics and logs stay opaque and readable. |
| Pytyliki | Hardware discovery, bounded diagnostics and measurements | Measurement-first tables; never fabricate hardware values or imply read-only discovery changes the host. |
| VentuSample | Sample creation, workstation, DSP and export | Tactile audio controls; preserve measured signal colours and render receipts. |
| OPlague | Device, driver and package inspection | Preserve its security palette; separate Inspect, Plan, Approve, Apply and Verify. |
| SAM | Repository governance, merge policy, queue and delivery evidence | Control-room hierarchy; sourced status; GitHub branch protection remains authoritative. |
| Kaskad | Mathematical research, exact finite computation and evidence ledger | Editorial research canvas; distinguish definitions, conjectures, proofs and finite results. |
| Kungen | Martial-arts handbook, methodology and offline reader | Quiet editorial reading; preserve provenance and practice-safety guidance. |
| Potreby | Tactical fighting game and deterministic simulation | Preserve roster, exactly eight committed Hand/Foot/Guard slots and automatic round resolution. |
| DIND | Video, animation, storyboard and production workflow | Native production timeline; a plan is not media and output requires verified artifact/QC evidence. |
| Noi | Offline video playback and look-development workstation | Cinema-first media surface; no separate audio-production engine. |
| Builder-UPT | Local build orchestration, reviewed execution and packaging | Plan before execution; explicit confirmation, bounded logs, artifact verification and receipts. |

Product-owned semantics and mechanics override generic visual suggestions. Do not introduce audio-production/DSP modules outside VentuSample or an explicitly approved audio repository.

## 12. Privacy and provenance

Public source trees must not contain passport numbers, identity-document scans, addresses, signatures, MRZ data, private keys, credentials or other personal identifiers. Identity documents are not design assets or sources of style tokens. Personal photographs are not placed in product UI or public repositories by default. Do not describe visible physical characteristics unless the actual image has been inspected, and do not infer personality, health, intelligence, profession or social status from appearance.

Use only author positioning and biographical facts deliberately approved for public presentation.

## 13. Versioning, rollout and evidence

This file is the portfolio identity source in Reaper. Each repository keeps its own ui-implementation-profile.v1.json, local token adapter and specialist validation commands. Profiles identify renderer, owned surfaces, shared contracts, guardrails, next steps and validation. Update references additively; never erase product-local contracts or claim migration is complete because a profile points to this file.

Work in feature branches and reviewable pull requests. Separate token changes, native adapter changes, domain changes and backend changes into bounded slices. Each slice records changed files/contracts, preserved product behaviour, tests actually run, unverified scope and recovery path.

A repository is **adopted** only when the local adapter consumes agreed semantic roles, owned screens preserve domain meaning, applicable tests pass and the implementation is reviewed. A documentation reference alone means **aligned**, not adopted. Never call a feature verified or released without matching evidence.

## 14. Acceptance checklist

- Canonical names and product identity are preserved.
- Local palettes, data semantics and specialist mechanics remain intact.
- Native runtime stack is unchanged unless a separate migration was scoped.
- Shared contracts are referenced without duplicate implementations.
- Glass and analog effects improve hierarchy and have readable fallbacks.
- Keyboard focus, text scaling, contrast and reduced motion are covered.
- No private identifiers, credentials or unapproved personal imagery enter Git.
- Status, progress and success come from real evidence.
- Build, test and validation outcomes are recorded accurately.
- Changes have a feature branch, review and rollback point.

**Final formula:** Ivan-VHS is signal with character, material with depth, architecture with boundaries and delivery with evidence.
