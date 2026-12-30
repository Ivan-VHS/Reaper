# Clo Reaper Studio — Tactile Instrument Visual System v1.2

**Status:** active visual contract for the Tk desktop host  
**Scope:** Clo Reaper Studio shell, project explorer, editor, output and debugger panes, navigation, controls and status surfaces  
**Compatibility:** preserves Reaper language semantics, command routing, capability gates, editor behavior and the accessibility/security requirements of the existing Studio contracts

## Design thesis

Clo Reaper Studio should feel like a precision instrument for working with code: calm at rest, tactile under interaction, information-dense without becoming cramped, and unmistakably a developer workbench rather than a dashboard or a consumer device skin.

The visual hierarchy is deliberately weighted:

1. **Industrial / Hardware UI + Tactile Minimalism** are the structural language.
2. **Retro-Futurism / Cassette Futurism** supplies small signal lamps, instrument labels and numeric readouts.
3. **Spatial / 2.5D Diorama** informs the shallow depth between workbench, panes and inset editor.
4. **Paper & Editorial Craft** informs headings, section rhythm, code annotations and metadata.
5. **Glassmorphism** is reserved for native system backdrops and transient overlays.
6. **Neumorphism and Claymorphism** appear only as restrained pressed/raised states, never as low-contrast full-screen surfaces.
7. **Liquid Glass and Frutiger Aero** are selective future-facing accents, not the dominant skin.

The source editor and its text contrast always outrank material effects.

## The ten visual directions, with explicit roles

| Direction | Clo Reaper Studio role | Guardrail |
|---|---|---|
| Neumorphism / Soft UI | A shallow raised default and inset pressed state on hardware-like controls. | Never use paired soft shadows as the only boundary; keep a visible edge and focus ring. |
| Claymorphism | Small, friendly emphasis for non-critical empty states or onboarding surfaces. | No inflated pill controls, toy-like buttons or large rounded cards in the editor. |
| Glassmorphism | Mica-backed native window surfaces and short-lived overlay layers. | Keep editor, logs and diagnostics opaque; never put source text on translucent glass. |
| Liquid Glass | A future compositor treatment for optical refraction and pointer-responsive highlights. | Not claimed as implemented by Tk. Do not fake refraction with expensive blur layers. |
| Frutiger Aero | A restrained cool information accent and verified-success signal. | No scenic water, bubble backgrounds, glossy gradients or competing color system. |
| Tactile Minimalism | Quiet surfaces, clear rails, visible material edges and compact spacing. | Texture must never reduce glyph clarity or keyboard discoverability. |
| Industrial / Hardware UI | Main language: instrument panels, purposeful toggles, pressed states, mono readouts and signal markers. | No decorative screws, fake meters or controls that do not invoke a real command. |
| Retro-Futurism / Cassette Futurism | Status lamps, segmented labels and restrained amber/yellow indicator details. | Do not imitate a specific device or reduce accessibility with tiny VFD-style text. |
| Paper & Editorial Craft | Editorial hierarchy for pane headings, file metadata, section labels and technical annotations. | No paper texture beneath code; typography remains system-readable. |
| Spatial / 2.5D Diorama | A shallow three-plane composition: outer frame, workbench panes and inset editor. | No persistent parallax, floating cards or animated depth that distracts during typing. |

## Material and color system

The existing black / white / signal-yellow identity remains canonical in the dark Mora family. Light themes use paper-white and warm-neutral surfaces with the same signal-yellow action color.

| Role | Dark | Light |
|---|---|---|
| Window | `#050505` | `#FCFBF7` |
| Main panel | `#141414` | `#FFFFFF` |
| Raised face | `#1F1F1F` | `#F2F2F0` |
| Inset / low surface | `#0D0E0F` | `#F4F3EE` |
| High surface | `#262626` | `#FFFFFF` |
| Primary action | `#FFE600` | `#FFE600` |
| Pressed / selection | `#2E2E2E` | `#FFF9B0` |
| Glass edge | `#34373D` | `#D4D4D4` |
| Focus | `#F7FF00` | `#0A0A0A` |

Material edge tokens are non-text decoration. Text pairs continue to pass through the palette contrast validator; color never carries status on its own. Red/error, amber/warning, green/success and blue/information remain semantically distinct in the status palette.

## Native desktop composition

- **Signal rail:** a four-pixel material track with one short signal-yellow segment replaces decorative multi-color banner treatment.
- **Toolbar:** a raised instrument surface; the Reaper Run command is the primary action. Secondary file, inspection and debugger commands remain visually quieter.
- **Project pane:** a raised panel with compact title rail and a native tree control.
- **Editor:** the largest uninterrupted surface, inset into its frame. The line-number gutter uses the elevated material token; syntax colors are reapplied from the active theme.
- **Output / debugger:** a separate lower plane with a compact tool header and existing tabs. No capability or status is invented by the skin.
- **Status strip:** sunken material with monospaced cursor and operation readouts.
- **Theme switching:** all semantic palette roles are applied through the existing theme boundary and persisted using the existing settings path.

## 16:9 and UHD display profile

The initial Studio workspace uses exact integer multiples of 16:9. It is centered in the available display area, limited to 82% of the screen and capped at **2560 × 1440** for high-resolution displays. The minimum supported window frame is **640 × 360**. Where the platform window manager accepts aspect hints, the native window is asked to retain 16:9 while resizing.

The geometry helper is pure and covered by Python regression tests. The shared C17 UI extent library also exposes `reaper_ui_aspect_fit`, which returns a centered fitted rectangle and leaves its output untouched on invalid or undersized requests.

## Interaction, accessibility and motion

- Minimum interactive target policy: **44 px** for new primary controls.
- Visible focus ring policy: **2 px**, with focus contrast checked independently from text contrast.
- Shared spacing tokens: **4, 8, 12, 16, 24, 32, 48 px**; invalid negative/type values are rejected and large indexes saturate at the final token.
- Source editing, menus and tool panes retain keyboard navigation and the existing shortcuts.
- Reduced-motion settings take precedence over eco-motion limits.
- Keep editor and log surfaces opaque; do not trade readability for blur, alpha or refraction.
- Do not add animation to show an idle or successful operation. Status lamps reflect real service state only.

## Implementation boundary

The current Tk host implements the palette tokens, raised/inset ttk styles, a native Windows Mica request with an opaque fallback, a 16:9 startup frame, the instrument toolbar and the pane/editor hierarchy.

Tk's stock widgets do **not** provide genuine optical refraction, GPU liquid-glass distortion, soft clay geometry or full material blur. `MATERIAL_BLUR_DEFAULT_PX` is a target for a future native overlay adapter, not evidence that Tk currently blurs the background. Mica is requested only through the existing Windows native-backdrop function; other platforms keep the opaque fallback.

No editor command, compiler behavior, runtime capability, debugger protocol, hardware permission or language semantic changes are implied by this visual update.

## Acceptance checks

- Theme palettes pass the existing text-contrast validator.
- All material tokens exist in every selectable palette.
- Typography and tree row sizing remain compact at ordinary and UHD desktop sizes.
- The initial workspace geometry is exact 16:9 and respects the UHD cap.
- C17 aspect fitting covers wide, tall, too-small and invalid-input cases.
- Run/check/debug actions retain their original callbacks and capability boundaries.
- Keyboard operation, visible focus, reduced motion and opaque code surfaces are preserved.
- A native Windows 4K screenshot is captured before claiming platform visual sign-off.
