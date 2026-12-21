# Native UI adoption profile v1

Date: 2026-12-11

## Reference and intent

The attached “Тон” desktop mockup is used as an interaction and composition reference, not as a specification to clone. Adopt its strongest ideas: calm window and panel hierarchy, compact navigation, predictable action placement, clear selection, accessible focus, light/dark surface relationships, and a consistent 4 px spacing rhythm.

Do not port its simulated Hyper-V manager, fake terminal, VM controls, or simulated processes into unrelated products. Only expose a control when this repository has a real implementation behind it.

## Shared visual contract

- Preserve the product's own identity and established theme profile. IVHS Triad 22 is the neutral DAK-aligned family: near-black page, layered dark surfaces, warm-white text, and signal yellow for primary action and focus. Light mode uses warm near-white surfaces and dark ink. Other product palettes remain valid and must not be overwritten for uniformity.
- Use semantic roles (page, surface, elevated, text, secondary, muted, border, focus, selection, primary action, warning, error, success and information). Do not overload one accent as every status.
- Build rhythm from 4 px increments; use 8–14 px control/card radii where they fit the native toolkit. Keep content hierarchy stronger than decoration.
- Aim for a 44 px interactive target where the control permits it. Keyboard focus must remain visible with a clear, high-contrast outline; selected rows need both a background and readable foreground.
- Keep status legible in text and structure as well as color. Do not rely on red/green/yellow alone to communicate state.
- Respect operating-system scaling, narrow windows, keyboard-only use, high contrast/forced colors where supported, and reduced-motion preferences. Blur, transparency and motion are progressive enhancements with opaque/static fallbacks.
- Keep domain data visualizations faithful: do not recolor waveforms, scientific plots, code syntax semantics, user media, or evidence states merely to match the shell palette.
- Prefer native widgets and native window behavior. A browser mockup is not proof of a native implementation.

## Review gates

1. Every visible action maps to an implemented operation or is clearly disabled/labeled as unavailable.
2. Main navigation, current selection, status and primary action are easy to locate without ornamental noise.
3. Text and controls retain contrast and focus visibility in each shipped theme.
4. Resizing does not hide actions, truncate essential state or silently change domain data.
5. Reduced-motion and opaque fallback paths remain usable.
6. The relevant native build and regression checks pass before the change is called verified.

## Reaper Studio profile

Keep the editor, project explorer, diagnostics, debugger, and searchable command palette as the main work surfaces. Preserve the distinct light/dark/Mora theme profiles and syntax-token semantics. The refinement increases tree-row height and toolbar hit area; it does not change the Reaper language, compiler, debugger, or source format.
