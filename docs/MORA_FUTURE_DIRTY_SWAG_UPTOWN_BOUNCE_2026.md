# MORA — Future Dirty Swag & Uptown Bounce 2026

**Status:** shared design and integration contract  
**Scope:** OPlague, Pytyliki, VentuSample, DAK desktop and Reaper Studio  
**Design-system name:** MORA  
**Themes:** MORA Dark / MORA Light  
**Principle:** one visual grammar, native product behavior

## Product architecture

MORA is a presentation system, not a new application runtime and not a replacement for product engines. Each application keeps its own domain model, state owner, native host and persistence boundary.

```text
Native platform shell
  └─ MORA presentation adapter
       ├─ semantic theme + density + motion preferences
       ├─ navigation, focus, command surfaces and reusable controls
       └─ product-specific screen composition
            └─ existing product application / domain services
                 ├─ Reaper: product policy, application orchestration, IDE workflows
                 ├─ Pytyliki: bounded native mechanisms, processor and hardware-facing work
                 ├─ DAK: desktop/mobile shell and capability-gated host services
                 ├─ OPlague: read-only device/package inspection and evidence reports
                 └─ VentuSample: offline sample generation, DSP and audio workflows
```

**State ownership:** domain state remains in the application that owns it. UI state is derived from versioned application state and local presentation preferences. Commands travel from a user action through the product's existing command/API boundary; widgets never mutate device, kernel, project or audio state directly. Long operations expose progress, cancellation where supported, and explicit terminal states.

**Cross-product contract:** share semantic token names, interaction rules, accessibility behavior, icon framing and documentation. Do not share product-specific business logic, hardware access, audio DSP, compiler policy or privileged capabilities through the design layer.

## Visual direction

Future Dirty Swag supplies dense graphite mass, dark stone, brushed-metal edges, deep wood accents and restrained gold highlights. Uptown Bounce supplies crisp vertical rhythm, compact command strips and short spring acknowledgement. Luxury comes from proportion, material restraint and instant clarity—not from decoration over content.

The interface inherits:
- Symbian: explicit hierarchy, stable Back behavior, list-first navigation and fast access to commands.
- Windows XP: tactile raised controls, visible hover/pressed/disabled states and legible panel boundaries.
- Windows Mobile 2003: compact information density, persistent status/context and quick command access.

The result must remain a modern native interface. Do not draw fake phone chrome, fake connectivity indicators or fake system status inside desktop application windows.

## Semantic theme tokens

### MORA Dark

| Token | Value | Meaning |
|---|---|---|
| canvas | `#050505` | workspace beyond panels |
| shell | `#070707` | structural chrome |
| surface | `#111315` | primary content plane |
| elevated | `#1A1C20` | raised content plane |
| text | `#F5F5F5` | primary text |
| secondary | `#D8DADF` | supporting text |
| muted | `#979BA4` | metadata |
| brand | `#FFD700` | primary action, selection and focus |
| brand-hover | `#FFE36A` | hover / focused edge |
| on-brand | `#070707` | text on gold |
| border | `#34373D` | panel and control boundary |
| selection | `#332A00` | selected surface |
| success | `#22C55E` | completed / verified |
| warning | `#FFD700` | caution / partial |
| danger | `#EF4444` | failure / destructive boundary |
| info | `#3B82F6` | neutral information |

### MORA Light

| Token | Value | Meaning |
|---|---|---|
| canvas | `#F4F1E8` | warm mineral workspace |
| shell | `#231911` | walnut structural chrome |
| surface | `#FFFDF8` | primary content plane |
| elevated | `#EAE4D8` | raised content plane |
| text | `#211C17` | primary text |
| secondary | `#51483F` | supporting text |
| muted | `#756B60` | metadata |
| brand | `#805400` | primary action, selection and focus |
| brand-hover | `#966B24` | hover / focused edge |
| on-brand | `#FFFFFF` | text on gold |
| border | `#D5CABB` | panel and control boundary |
| selection | `#F2E6D1` | selected surface |
| success | `#147A47` | completed / verified |
| warning | `#805400` | caution / partial |
| danger | `#B42332` | failure / destructive boundary |
| info | `#245F9E` | neutral information |

Product telemetry, syntax highlighting, waveform colours and domain-specific semantic overlays remain owned by their current subsystem. Brand colour must not overwrite diagnostic meaning or user media.

## Geometry, density and typography

- Spacing: 4 / 8 / 12 / 16 / 24 / 32 / 48 logical px.
- Desktop: 8 px rhythm; 12-column composition where the host supports it; compact status strip; stable navigation rail; resizable task panes.
- Mobile: 4 px base rhythm; one primary task per view; 44 × 44 px minimum command targets; bottom navigation for top-level destinations; Back returns to the previous view/state without silently discarding work.
- Window radius: 10 px; panel/card radius: 6–8 px; control radius: 4 px; dense list row: 36–40 px; standard control height: 40–44 px.
- UI type: Segoe UI / Inter / native system sans. Display: same family with stronger weight, not oversized display typography. Code, IDs, hashes, times and numeric telemetry: Cascadia Mono / Consolas / system monospace with tabular numerals.
- Default data density is compact but readable. Do not reduce font size to fit; collapse secondary panes before shrinking hit targets.

## Materials and graphic language

- Stone: opaque graphite or warm mineral fills for primary content; no blur dependency.
- Walnut: restrained structural header strip, not a full-screen wood texture.
- Brushed metal: 1 px boundary with a top specular line and darker lower edge.
- Dense glass: optional native/compositor material only as progressive enhancement; always provide a solid fallback.
- Bevel: top inner highlight plus bottom inset shade; focus outline sits outside the bevel and remains clearly visible.
- Gold glint: one active edge or selected marker, never a gold outline around every panel.
- Icon chassis: 36–40 px sculpted square with 4–6 px radius, dual-tone top/bottom bevel and a crisp 20–24 px glyph. Glyph meaning is independent of colour. Prefer existing SVG/native vector artwork over raster effects.

## Interaction and motion

| Token | Duration | Use |
|---|---:|---|
| instant | 0 ms | direct state acknowledgement |
| micro | 100 ms | pressed / toggle feedback |
| fast | 140 ms | hover / focus |
| standard | 180 ms | compact state transition |
| spatial | 220 ms | panel / navigation transition |
| context | 320 ms | contextual reveal; cap at 380 ms |

- Snappy easing: `cubic-bezier(0.20, 0.80, 0.20, 1)`.
- Spring acknowledgement: `cubic-bezier(0.22, 1.18, 0.36, 1)`; clamp overshoot and use only for non-critical acknowledgement.
- Decorative drift is opt-in and never tied to a data value unless the value is real.
- Reduced Motion (OS preference or `UI_REDUCED_MOTION`) removes spatial/ambient movement; essential acknowledgement is immediate or at most 80 ms. Eco mode also caps non-essential motion at 80 ms.
- Every asynchronous operation has textual status: idle, queued, running, cancelling, completed, failed, stale or unavailable. Colour is never the only status signal.

## Reusable screen and component contract

**Shell:** status strip, product identity, navigation rail or bottom bar, main work surface, contextual command strip, activity/status footer.

**Components:** raised/primary/danger buttons; segmented controls; labeled inputs; compact list rows; resizable data tables; status chips with text and icon; progress rows; command palette; empty/error/stale states; confirmation dialog; toast; navigation breadcrumb; dense metadata panel; accessible icon chassis.

**Screen composition:** first show the current task and its primary action; supporting controls and evidence next; logs/advanced parameters in a reachable secondary pane. Keep data and action provenance visible. Every modal has an explicit title, clear primary action, safe escape path and focus restoration.

## Product-specific ownership and first-screen map

| Product | Primary workspace | Must preserve |
|---|---|---|
| OPlague | device inventory → package inspection → compatibility dry-run → evidence report | read-only inspection; no driver install, firmware write or hidden device mutation |
| Pytyliki | processor overview → source/profile analysis → bounded measurement → report | native measurement semantics, units, precision, telemetry palette and existing ABI |
| VentuSample | sound identity → structure → groove/texture → master → source/export | deterministic/offline audio generation, DSP, WAV/MIDI formats and waveform colours |
| DAK / DAK ANTHEM | desktop launcher / mobile command hub → app or system surface | desktop and mobile identity remain separate; privileged operations remain capability-gated |
| Reaper Studio | project continuation → editor → diagnostics/build/run/debug | editor-first layout, language semantics, keyboard shortcuts and explicit capability states |

## Acceptance gates

1. Token source validates as versioned data and has explicit MORA Dark / MORA Light values.
2. Each native adapter maps the same semantic roles without changing domain state or privileged behavior.
3. Normal text reaches WCAG AA 4.5:1; large text and focus affordances are independently checked.
4. Keyboard navigation, Back/Escape, focus restoration, DPI/text scaling and 200% zoom remain usable.
5. Reduced Motion and Eco mode override expressive motion.
6. Graphics use real model state and show a textual equivalent plus stale/error/unknown states.
7. Existing native builds, domain tests and contract workflows remain green before release.
8. Screenshots are captured from running target builds; design mocks are not represented as runtime evidence.
