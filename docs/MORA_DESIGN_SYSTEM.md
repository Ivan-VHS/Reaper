# Mora Revival · Reaper Studio

**Product:** Reaper Studio IDE · **Default profile:** Mora / Imperial Noir & Glass

Reaper Studio uses the shared Mora Revival frame: deep graphite surfaces, restrained gold action/focus, neutral high-contrast text and warm material edges. The default palette is deliberately quiet around the editor; syntax colors remain owned by the language highlighter and are never recolored to match the shell.

| Role | Mora default |
|---|---|
| Workspace | `#050505` |
| Editor / panel | `#101010` |
| Elevated panel | `#171717` |
| Main text | `#FFFFFF` |
| Supporting text | `#E5E5E5` |
| Muted metadata | `#A6A6A6` |
| Gold action | `#FFD700` |
| Hover / focus | `#FFE6A3` |
| On gold | `#070707` |
| Structural edge | `#343434` |
| Selection | `#2B2200` |
| Critical signal | `#FF7777` |

The Mora palette is the first-run default. Previously shipped Light, Dark, Dawn, Sunset and Night identifiers remain available for saved preferences and explicit selection; they are compatibility profiles, not the shared Mora identity.

## Shell and composition

- Keep the source editor as the visual centre; project, output, variables and debugger panes remain secondary and immediately reachable.
- Use a compact 4 px gold lead-in on a graphite frame, not a large decorative banner.
- Use opaque panels, 4/8/12/16/24/32/48 px spacing, 44 px interactive targets and a 2 px visible focus ring.
- Use Segoe UI Variable / Segoe UI for interface hierarchy and Cascadia Code for source, hashes and diagnostics. Do not use display-script fonts in an engineering IDE.
- Walnut/metal character belongs in quiet surface shading and thin dividers; never put texture, blur or motion behind source text.

## Behavior boundaries

The Reaper editor, parser, language service, debugger, runtime, project tree and keyboard shortcuts retain their existing behavior. Theme changes are presentation-only. Motion remains bounded by the shared contract; Reduced Motion and Eco suppress nonessential transitions and never affect runtime, worker, build or debugger timing.

The portable design tokens remain mirrored in the DAK Mora theme contract. Native Tk/ttk surfaces use the local semantic adapter; no browser rendering is introduced.
