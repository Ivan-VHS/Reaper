# Desktop UI Motion System — 2026

The Reaper Studio desktop UI follows the AETHER-ANAS white/blue/red contract, extended by the shared Anatidae / Pond Motion profile. Motion is functional feedback, not ambient decoration. The 2026 Motion Lab concepts are implemented as native Tk transitions; browser-only CSS effects are not copied into the desktop IDE.

## Motion modes

| Mode | Behavior |
| --- | --- |
| Normal | Restrained spring feedback, short pane transitions and dismissible status toasts |
| Expressive | Slightly longer emphasis transitions and a livelier, damped spring response |
| Reduced Motion | No spatial entrance; retained feedback is capped at 80 ms |
| Eco / Low-CPU | Suppresses decorative refresh and spatial motion; retained feedback is capped at 80 ms |

The spring uses a semi-implicit Euler step with a 32 ms frame clamp and two substeps. Stiffness, damping and stagger are bounded user preferences. The defaults are 240 / 22 / 55 ms; Expressive uses 340 / 14 / 75 ms.

## Interaction model

- Hover and press feedback stays on native controls. It must not move focus targets or change hit-area geometry.
- Notifications are native, dismissible toast surfaces; their entrance uses the spring solver and becomes static under Reduced Motion / Eco.
- Panel depth is expressed through spacing, border hierarchy and restrained elevation. Native Tk/Win32/Qt surfaces do not pretend to provide browser backdrop blur.
- Blue #0039A6 / navy #0B1F3A are used for navigation and calm feedback. Red #D52B1E / #B51A10 remains reserved for warnings, mutation and safety feedback. Decorative rainbow cycling, large-area flashing and uncontrolled parallax are not used.

## Accessibility and performance

Preferences are persisted separately from theme settings, and old preference files remain valid (the new Expressive Motion flag defaults to off).

- **Reduce Motion** also respects the native operating-system setting and `UI_REDUCED_MOTION`.
- **Eco / Low-CPU Visuals** suppresses nonessential visual effects and secondary refresh work.

All animation work stays on the Tk UI thread and must never block execution, embedded builds, debug pauses, worker, keyboard or drag operations.


## Anatidae / Pond Motion translation

Reaper's existing `Spring1D` controller provides the expressive paddle response using a bounded mass-spring-damper solver. The CSS-style paddle/water values are stable design tokens; they describe the intended feel, while the native spring solver remains the actual Tk implementation. The shared tokens are `PADDLE_EASING = cubic-bezier(0.22, 1.18, 0.36, 1)` and `WATER_EASING = cubic-bezier(0.37, 0, 0.63, 1)`; the former describes the short, damped control response, while the latter is reserved for optional showcase artwork. Reduce Motion and Eco continue to override Expressive Motion and cap retained transitions at 80 ms.

Duck illustrations, parallax, particles and water ripples are optional landing/showcase motifs only. They are not placed behind the editor, debugger, project tree, diagnostics or terminal output. The native IDE keeps opaque work surfaces, predictable focus paths and all animation on the Tk UI thread.

See the [shared Anatidae motion constitution](ANATIDAE_MOTION_CONSTITUTION.md).


## Motion Constitution v2026 mapping

The shared token, accessibility and documentation source is [Motion Constitution v2026](MOTION_CONSTITUTION_V2026.md). This native contract remains the authority for what this application actually ships.

- Canonical easing names: `--ease-spring` (bounded paddle response) and `--ease-snappy` (predictable state transitions); native curves are mapped in this document.
- Canonical scale envelope: `--motion-scale` = 0.4×–2.2× and spring stiffness multiplier 0.7–1.4. These are shared design tokens; they are not exposed as user controls unless the application UI and runtime explicitly implement them.
- Reduced Motion: OS preference and `UI_REDUCED_MOTION` take precedence; spatial/ambient motion is removed, state changes remain immediate, and only essential feedback may retain a fade of up to 80 ms.
- Theme/layout parity: light/dark themes, keyboard focus and high-DPI layouts remain required. 2×2 overview and focus-scene are showcase layout targets, not a claim that this native product already provides those views.
- Telemetry graphics: SVG/Canvas/native-paint charts must bind to sourced model values, show units and an accessible textual equivalent, and expose stale/error/unknown states. Demo data must be labelled.

### Product-specific maturity

Reaper Studio has native Tk spring presentation, persisted Reduce Motion/Eco/Expressive preferences, editor/debugger and local LSP/DAP tooling. CODEX-66 and the language service are local; they are not a cloud AI agent or streamed AI Diff. AST fold and diff timeline states must be exposed only where the corresponding editor model exists. No motion may delay runtime execution, debugging or language-service work.


## Mora Drapery Motion

A restrained amber drapery accent is rendered only in the product masthead, above the editor and output panes. It uses irregular vertical fold spacing, dark valleys and narrow warm highlights; the small UI-thread wave is bounded to 1 px in Normal and 2.2 px in Expressive Motion. The phase advances at 110 ms intervals, so the texture reads as heavy cloth rather than a fast waveform.

Reduce Motion, Eco Visuals, the operating-system preference and \`UI_REDUCED_MOTION\` freeze the cloth in its neutral shape. The banner is deliberately not placed behind the code editor, debugger, diagnostics, terminal or project tree. No cloth timer is allowed to affect source execution, language-service work or debug pauses.
