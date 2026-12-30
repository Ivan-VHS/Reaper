# Reaper Studio — White / Cobalt 2027 Interface

**Status:** implementation update in PR #1221  
**Version:** 2.0.0  
**Product:** Reaper Studio  
**Visual direction:** white surfaces, precise cobalt actions, quiet technical hierarchy.

## Intent

Make the Reaper Studio interface a coherent native workbench rather than a collection of independently styled windows. The white/cobalt concept is the default presentation. Mora's dark mode remains available as an alternate. Product data, syntax categories, diagnostics and user-authored previews retain their own semantic colours.

This work changes presentation and screen geometry only. It does not claim new compiler, runtime, debugger, native-build or backend capabilities.

## Canonical visual language

The default canvas is a cool, soft neutral (#F2F5FA) with opaque white work surfaces, subtle structural borders, deep blue-black text and a controlled cobalt action colour (#175FE8). Active selection uses a pale blue surface. The primary action has white text on cobalt.

The design avoids neon, ambient glow, decorative grid backgrounds and perpetual animation; heavy bevels, metallic gradients and fake physical lamps on controls; transparent/blurred surfaces behind code, logs, tables or diagnostics; excessive card rounding, heavy shadows and ornamental visual noise; and status colours used as generic brand colours.

Subtle pane dividers are deliberately quieter than essential control outlines. The interactive control edge token is #7C94B4 (at least 3:1 against a white control surface); muted copy uses #5F6F85 so it remains readable on the cool-grey page as well as white panels.

Shared shell geometry uses a 4px base unit, 8px major rhythm, 44px normal action height, clear focus boundaries and stable opaque data surfaces. Fonts are selected from native/system families with mono fallbacks; no remote font fetch or bundled font dependency is introduced.

Machine-readable tokens: `design-system/reaper-studio-white-2027.json`  
Scoped web token layer: `design-system/reaper-studio-white-2027.css`

## Native surfaces updated

The shared style and screen-fit API in `reaper/ui_theme.py` is used by:

- Main Reaper Studio editor / debugger shell: `reaper/desktop.py`
- Native source workbench: `reaper/studio_native.py`
- Native UI Builder: `reaper/studio_ui_builder.py`
- Portfolio Workspace: `reaper/studio_portfolio.py`
- Polyglot Studio: `reaper/polyglot_studio.py`
- Source-backed Reaper UI Builder: `reaper/ui_builder.py`
- UI/UX Builder: `reaper/ui_ux_builder.py`
- RGUI Designer: `reaper/gui_builder_studio.py`
- VHS-66 feature browser: `reaper/codex66_ui.py`
- Joystick / accessible input studio: `reaper/input_modes_ui.py`
- Retro workbench chrome: `reaper/retro_studio.py`
- Reaper Catalog launcher: `reaper/reaper2_ui.py`

The editor canvas, game display, code previews, graphs and user-designed surfaces remain purpose-specific. Shared styling does not recolour user-authored preview content or turn data visualisations into brand decoration.

## Responsive geometry and 8K

Runtime geometry is measured in logical pixels and leaves device scaling to the operating system.

- Preferred desktop composition: 16:9.
- The aspect ratio is not locked. Short, portrait or constrained work areas reflow instead of clipping.
- Window coverage is bounded to 94% of available width and 90% of available height.
- Maximum logical workbench size is 2560 × 1440.
- The 8K visual-review canvas is 7680 × 4320; the 4K review canvas is 3840 × 2160.
- Wide layouts give more room to the editor and inspector; compact layouts reduce side panes and hide nonessential toolbar controls before reducing text size.
- Windows requests Per-Monitor DPI Awareness V2. macOS and Linux keep their native Tk/window-manager scaling path; no second hard-coded scale multiplier is applied.
- Font choices have Windows, macOS and Linux fallbacks.

The 8K profile describes the design/review canvas and logical UI sizing. It does not claim that low-resolution raster images gain detail when enlarged.

## Readability and interaction

- Text and control colours are defined by semantic tokens.
- The default white/cobalt text pairs and status foregrounds are checked against WCAG AA contrast thresholds in tests.
- Keyboard focus remains visible; interactive controls retain keyboard and pointer behavior.
- Reusable Studio windows inherit the active theme and shared control styles.
- Reduced-motion preference remains supported by the existing motion controller.
- User data, terminal output and diagnostics are not overlaid with translucent decorative surfaces.

The main command button now uses a flat, crisp fill and focus outline rather than a metallic bevel/gradient. Its pointer and keyboard activation behavior is preserved.

## Updated visual references

The following vector references now use the white/cobalt art direction:
- `assets/reaper-hero.svg`
- `assets/reaper-terminal-preview.svg`
- `assets/reaper-toolchain-preview.svg`
- `assets/reaper-architecture.svg`

They are illustrative vector assets, not screenshots of the running native application.

## Verification and qualification

Automated tests were added for 8K/4K bounded window geometry and 16:9 sizing; portrait and short-work-area fallback; compact / balanced / wide / ultra viewport classification; colour contrast of the default palette; and platform font selection and bounded logical scaling.

The repository's CI is the authoritative check for the branch. No claim is made here that the complete native desktop has been smoke-tested on every Windows, macOS and Linux release, every compositor, or every physical 8K monitor. Such platform qualification still requires launching the application on those hosts and checking screenshots, resizing, mixed-DPI movement, keyboard focus and accessibility settings.

## Scope boundaries

This update centralises the Reaper Studio family of native workbenches and their owned visual references. It does not automatically recolour other Ivan-VHS products, Duck's shell, VentuSample's audio surfaces or external generated applications. Shared geometry and semantic rules can be adopted by those products through their own scoped migrations.
