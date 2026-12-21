# Retro-Future Luxury UI Standard v1 — Reaper language studio and Kontexa

**Design program:** Retro-Future Luxury / Uptown Technical Atlas  
**Scope:** this repository’s actual user-facing interface(s), not its backend, compiler, scientific semantics or hardware contracts.  
**Status:** visual implementation contract; not a claim that every listed platform adapter has shipped.

## 1. Art direction

Build a recognizably original **2026 retro-future luxury interface**: tactile and fast like a well-designed Symbian/S60 application, direct and compact like Windows Mobile 2003/Pocket PC, legible and dimensional like Windows XP, and responsive to current Android/iPhone desktop-window and mobile-posture expectations.

Translate the character references into design traits only; do not reproduce character likenesses, franchise logos, film/game HUDs or screenshots:

- **Cable:** rugged engineered metal, mechanical segmentation, hard functional hierarchy and amber attention markers.
- **Jack Harper / Ghost:** clean, quiet futuristic geometry, precise surfaces, spatial clarity and minimal chrome.
- **Illusive Man:** cinematic command-room framing, controlled warm light and calm executive hierarchy.
- **Shanks:** restrained crimson as a rare high-authority accent, never an all-over warning color.
- **Ging Freecss:** exploration, maps, discoverable routes and confident information architecture.
- **Dirty Swag / Uptown Bounce / billionaire luxury:** confident editorial typography, compact information density, bold but disciplined silhouettes, premium material contrast and decisive action emphasis.

The result must look like one designed product, not a collage of historical screenshots.

## 2. Visual grammar

- **Chassis:** graphite, blackened titanium, smoked steel and porcelain/silver light surfaces.
- **Edge language:** fine metal rules, clipped corners where they aid orientation, inset active rails and restrained specular highlights.
- **Depth:** opaque work surfaces first; glass and blur are progressive enhancement for transient shell chrome only. Provide a solid fallback.
- **Typography:** expressive display face for product identity, system sans for controls, tabular numerals for measurements and monospace for IDs, hashes, source, time and diagnostic output.
- **Hierarchy:** one clear product title, one primary action, compact status row, task navigation, main work surface and contextual inspector/command area.
- **Iconography:** coherent 20/24 px vector grid, consistent stroke and semantic silhouettes. Do not mix emoji with primary control icons.
- **Motion:** acknowledgement is immediate; short transitions communicate focus, selection, open/close and state. No perpetual motion, strobe, screen shake or decorative movement behind task content.

## 3. Historical interaction patterns, modernized

**Symbian / S60:** predictable menu hierarchy, labelled Options/Back-equivalent actions, directional/keyboard focus, fast application switching, clear status indicators and compact information surfaces. Softkey labels are useful compatibility affordances, but must not be the only way to act.

**Windows Mobile 2003 / Pocket PC:** Today-style glance summary, command bar, contextual menu, folder/tab navigation and stylus-friendly controls. Press-and-hold may reveal a context menu, but every action also has a visible and accessible route.

**Windows XP:** familiar title bar, clear window controls, active-task distinction, tactile pressed/hover states and friendly blue/white dimensionality. Bevels are reserved for controls and window chrome; do not bevel every card.

**Android / iPhone / current desktop:** respect safe areas, native back/escape behavior, dynamic type, split-screen/window resize, orientation changes, keyboard/pointer/stylus parity, accessible semantics and system reduced-motion/transparency settings.

## 4. Responsive contract

Resolve layout from available window width and posture, not the device marketing label:

- compact phone/narrow pane: one primary column, Today summary, bottom command/navigation surface;
- wide phone/foldable/tablet: two panes when content benefits, persistent contextual actions;
- desktop/workstation: resizable multi-pane layout, rail/sidebar, inspector and native or browser-supported window controls.

Do not shrink text or hit areas to fit. Use at least 44 logical px for frequent desktop/touch actions and 48 dp for Android touch targets. Keep focus visible at every width.

## 5. Semantic colors

Product identity remains repository-specific. Never replace a product’s approved brand accent merely to make all repositories look identical. Preserve fixed meanings for success, warning, danger, information, selection and focus. Pair every status color with text, icon or shape; color alone is never the state.

Retain Reaper’s lime/mineral/violet identity. Use titanium/graphite framing, high-end title bars, precise cyan/amber data markers and restrained glass only in shell chrome; do not recolor syntax tokens or compiler diagnostics.

## 6. Materials and effects

Use graphite and brushed metal for structure, polished chrome only as a thin edge/highlight, and smoked glass only on headers, transient overlays or floating inspectors. Never place blur behind code, formulas, diagnostics, waveform data, tables or numeric readouts. Reduce transparency and power-saving modes must fall back to opaque surfaces.

## 7. Accessibility and quality

- WCAG AA text and control contrast at minimum; target AAA for long-form reading where practical.
- Minimum 2 px visible keyboard focus indicator, not conflated with hover.
- Touch targets: 48 dp on Android; use a 44 logical px baseline on desktop/mobile web and native desktop.
- Keyboard, pointer, touch and optional stylus paths must reach the same primary actions.
- Support reduced motion, increased contrast, text scaling and localization without clipping.
- Avoid false metrics, fake status, fake telemetry and decorative labels that imply an operation occurred.

## 8. Product-specific implementation boundary

The web identity lives in `assets/identity/tokens.css` and `kontexa/web/app.css`; the native Studio theme adapter is `reaper/ui_theme.py`. Reaper’s accent and editor syntax palette remain product-owned.

The visual program does not authorize changes to product capabilities, data models, language semantics, ABI, APIs, DSP/hardware behavior, scientific claims, access control or device operations. All such behavior must remain owned by its existing source of truth and verified independently.

## 9. Acceptance checklist

- [ ] Desktop and mobile compositions share the product identity without sharing a fixed layout.
- [ ] Primary, secondary, selected, pressed, focused, disabled, busy, error, unknown and unsupported states are visually distinct.
- [ ] Work/data surfaces remain opaque and legible.
- [ ] Resize, orientation, split-screen and text scaling do not clip core actions.
- [ ] Keyboard, touch and pointer reach all critical actions.
- [ ] Reduced-motion and reduced-transparency preferences are respected.
- [ ] No character likeness, franchise logo or copied HUD asset is introduced.
- [ ] Visual regression captures come from the running product; concepts are labelled as concepts.
