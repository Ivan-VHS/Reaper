# Reaper — Brand identity v1

**Category:** Systems programming language and local developer toolchain  
**Tagline:** Systems programming with a language of its own.  
**Essence:** Explicit intent, inspectable semantics and a traceable execution path.

## Positioning

Reaper is a distinct systems programming language and local developer environment. Its identity communicates authored language semantics, developer control and engineering candour—not that every proposed backend or system capability is complete.

**Audiences:** systems and embedded developers; compiler and language-tooling researchers; tool and application builders.

**Promise:** make systems intent explicit and language behaviour traceable from source through the supported execution path.

**Personality:** direct · precise · independent · composable · technically candid.

## Wordmark and symbol

The mark is a **semantic branch**: one source line forks into syntax, diagnostics and execution evidence, then resolves at a checked terminal node. It represents the language/toolchain path, not a proprietary compiler guarantee. The primary lockup pairs the exact **Reaper** wordmark with the descriptor “Systems language”.

![Reaper brand lockup](../assets/identity/brand-lockup.svg)

Use the supplied vector lockup on dark or light backgrounds with the clear space in the machine-readable contract. Never use skulls, horror props or threat imagery as a shortcut for the name. Avoid glow-heavy editor chrome; code, semantics and diagnostics must remain dominant.

## Colour system

Chartreuse is the primary language/action accent; violet is reserved for semantic structure and secondary navigation. Status colours describe actual tool states and always have textual labels.

| Role | Dark | Light |
|---|---|---|
| canvas | #0D1117 | #F3F5F2 |
| surface | #151C24 | #FFFFFF |
| elevated | #1D2732 | #FFFFFF |
| text | #F3F5F7 | #202B25 |
| secondary | #CED7E0 | #3C4A42 |
| muted | #AAB6C2 | #66746B |
| border | #344453 | #D5DED6 |
| brand | #B9E46D | #486D1C |
| onBrand | #182012 | #FFFFFF |
| brandSubtle | #29361C | #E9F1D8 |
| accent | #9290FF | #4F4AA8 |
| success | #76C79F | #286B4D |
| warning | #E9B46B | #87520C |
| danger | #E17878 | #A43E46 |
| info | #82BCE0 | #246D9D |
| focus | #D1F59B | #486D1C |

## Typography and composition

- UI: Inter / Segoe UI / Arial.
- Display: Space Grotesk / Inter.
- Code: JetBrains Mono / Cascadia Code / Consolas.
- Use monospace for source, symbols, compiler messages and identifiers. Use tabular numerals for line numbers, timings and trace counters.
- Use a 4 px spacing base, 44 px minimum interactive targets where supported, and a restrained high-density workbench hierarchy.

## Image and diagram language

Use source-to-semantics paths, typed nodes, control-flow, runtime traces and genuine editor captures. Diagrams label language version, implementation phase and backend. Screenshots may not imply unsupported syntax or successful compilation.

## Voice and claim discipline

Name the exact language phase, target and supported subset. Distinguish normative specification from reference implementation, proposal from shipped feature, and passing fixture from full language parity. Diagnostics explain rule, location and actionable next step.

## Claims that must remain bounded

- Do not claim a complete self-hosted compiler or full backend parity without implementation evidence.
- Keep reference runtime, bytecode VM and native AOT paths distinct.
- A specification or conformance fixture does not by itself prove a production implementation.
- Presentation changes must not alter source syntax, diagnostics, compiler semantics or execution behaviour.

## Imperial Noir & Glass portfolio layer

Reaper may use the Ivan-VHS Imperial Noir material language for application chrome: near-black workspace (`#050505`), opaque editor/panel surfaces (`#101010`), elevated graphite (`#181818`), fine neutral borders and a restrained gold edge (`#FFD700`) for a shared active-plane cue. This is a surface treatment, not a replacement of Reaper's own chartreuse language accent, violet semantic/navigation accent or status colours.

Use translucent glass only for transient shell chrome, command/context bars and non-critical inspectors. The source editor, terminal, diagnostics, debugger state, diffs and compiler output remain opaque and high-contrast. Never put blur, glow, texture or moving reflections behind code or line-level evidence. A solid fallback is required when native material support is absent.

Borrow the reference's hierarchy—persistent context, one dominant work surface, compact metadata, labelled object actions and a related-items rail—only where it improves a real IDE workflow. The editor remains the primary surface; diagnostics and execution evidence remain directly inspectable. Do not copy media-player controls, thumbnails or promotional ratings into the developer workbench.

## Source of truth

[Brand tokens](brand-system.v1.json) · [Design map](DESIGN_MAP_V1.md) · [Map data](design-map.v1.json) · [Vector map](../assets/identity/design-map.svg) · [CSS tokens](../assets/identity/tokens.css).

The shared interaction and motion rules remain in visual-system.v1.json; this file owns Reaper's language identity and palette.