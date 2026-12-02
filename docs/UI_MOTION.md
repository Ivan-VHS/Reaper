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
- **Sync to Transport / BPM** is enabled only when a real project transport/tempo source exists. Reaper Studio has no audio transport, so BPM sync remains unavailable.

All animation work stays on the Tk UI thread and must never block execution, embedded builds, debug pauses, worker, keyboard or drag operations.


## Anatidae / Pond Motion translation

Reaper's existing `Spring1D` controller provides the expressive paddle response using a bounded mass-spring-damper solver. The CSS-style paddle/water values are stable design tokens; they describe the intended feel, while the native spring solver remains the actual Tk implementation. The shared tokens are `PADDLE_EASING = cubic-bezier(0.22, 1.18, 0.36, 1)` and `WATER_EASING = cubic-bezier(0.37, 0, 0.63, 1)`; the former describes the short, damped control response, while the latter is reserved for optional showcase artwork. Reduce Motion and Eco continue to override Expressive Motion and cap retained transitions at 80 ms.

Duck illustrations, parallax, particles and water ripples are optional landing/showcase motifs only. They are not placed behind the editor, debugger, project tree, diagnostics or terminal output. The native IDE keeps opaque work surfaces, predictable focus paths and all animation on the Tk UI thread.

See the [shared Anatidae motion constitution](ANATIDAE_MOTION_CONSTITUTION.md).
