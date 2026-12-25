# Mora integration · Reaper Studio

Reaper Studio now uses Mora as its first-run desktop theme. Its default semantic palette carries the common indigo surfaces, violet brand accent, teal focus/secondary accent, shared border and selection values. Existing light/dark and dawn/sunset/night themes remain available, with their own background choices and the same Mora brand/action tokens.

The Reaper editor, project tree, output panel, language services, debugger and runtime are unchanged. Mora unifies the Studio frame and controls without flattening syntax colors or replacing editor-specific behavior.

The portable semantic tokens are mirrored in `mora/theme.json`. Theme contrast is checked by the existing palette contract.


## Retro-Future Luxury UI v1

Reaper Studio and Kontexa use [RETRO_FUTURE_LUXURY_UI_STANDARD_V1.md](RETRO_FUTURE_LUXURY_UI_STANDARD_V1.md) as a chrome/material overlay. The lime/mineral/violet identity remains authoritative. The new tokens in `assets/identity/tokens.css` define graphite frame, titanium edges, smoked chrome and command surfaces without recoloring editor syntax, diagnostics, source maps or compiler output.

Kontexa uses the overlay in `kontexa/web/app.css`: the shell navigation gains full-height command targets, a tactile selected state and responsive top navigation; translation/editor input surfaces remain opaque. The native theme in `reaper/ui_theme.py` and the VS Code editor palette remain product-owned. This extension adds no compiler, language-service or runtime behavior.
