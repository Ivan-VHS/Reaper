# IVHS Portfolio Design System 2027

**Status:** normative cross-repository experience and visual foundation  
**Version:** 1.0  
**Owner:** Ivan-VHS portfolio  
**Canonical source:** Ivan-VHS/Reaper/docs/IVHS_DESIGN_SYSTEM_2027.md

This standard unifies the experience of Ivan-VHS products without turning them into identical applications. It defines one design grammar and shared quality bar; each product keeps its own purpose, data semantics, visual signature and technical boundaries.

## 1. Design direction

**Noir × Signal Yellow × Editorial Tech**

The shared visual language is restrained, precise and contemporary:
- near-black structural surfaces, clean white content and a focused signal-yellow accent;
- strong editorial typography and clear information hierarchy;
- quiet geometry, fine borders, consistent spacing and controlled density;
- useful transitions only; no decorative motion or visual noise;
- visible system state, reliable keyboard operation and honest status language.

The default dark shell is a foundation, not a mandate that every screen must be dark. Long-form research and documentation may use a light reading canvas when that improves legibility. Product identity accents remain subordinate to readable content and semantic meaning.

## 2. Shared semantic tokens

Use semantic names in code and design files. Product adapters may map these roles to their approved palette.

| Role | Reference | Use |
|---|---|---|
| page / canvas | #050505 | Main dark application background |
| surface | #111111 | Primary work surface |
| elevated | #1C1C1C | Menus, dialogs and elevated panels |
| surface-active | #252525 | Selected/active surfaces |
| text | #F7F7F3 | Primary text on dark surfaces |
| secondary / muted | #D0D0CB / #A5A5A0 | Supporting text and secondary hierarchy |
| border / strong border | #303030 / #4A4A45 | Quiet separators and stronger control outlines |
| brand / accent | #FFE600 | Primary action, active navigation, selection and key emphasis |
| focus | #FFF26B | Visible keyboard focus indicator |
| success | #DEDED8 | Neutral success token; pair with a label or icon |
| warning | #FFE600 | Caution and attention; always add explicit text/icon |
| danger | #BDBDB8 | Neutral danger token; destructive meaning must be explicit |
| info | #D0D0CB | Neutral informational token; add an explicit label/icon |

The values above match the shared identity token file already present in assets/identity/tokens.css. The portfolio's additive presentation layer is design-system/ivhs-concept-2027.css. On 2026-12-23, both files were checked across all eight repositories accessible to this integration: their contents match, and each repository's control-center/index.html links the shared presentation layer. These files are the implementation baseline; this document does not create a competing token set. Product adapters may map the roles to their approved palette where a documented identity exception applies. These tokens are not permission to overwrite product-local palettes or measured data. A product may map these roles to its approved colors, provided text, focus and state contrast remain valid. Status meaning must never depend on color alone.

The shared light theme uses page #FFFFFF, canvas #FAFAFA, surface #FFFFFF, elevated #F2F2F2, active surface #E8E8E8, text #080808, muted #5F5F5F, border #D4D4D4, brand #B79F00 and focus #806D00. Do not place white body text on yellow or use yellow as a small-text foreground.

## 3. Typography

- **Interface and navigation:** Inter, Segoe UI Variable or the platform's native equivalent.
- **Display headings:** Space Grotesk, with Inter as the fallback.
- **Code, paths, identifiers and measured values:** IBM Plex Mono, JetBrains Mono or Cascadia Code.
- **Long-form research:** Literata or PT Serif is permitted as a reading face; formulas and code remain in appropriate technical faces.
- Keep display typography strong but short. Do not use decorative or script typefaces for controls, labels, body text or diagnostic data.

Use a consistent type scale with a compact body baseline, clear heading steps and restrained weight changes. Do not compensate for weak hierarchy with excessive font size, all-caps copy or color.

## 4. Geometry and layout

- Base spacing unit: **4 px**. Preferred steps: **4, 8, 12, 16, 24, 32, 48 px**.
- Common corner radii: **6 px** for controls, **10 px** for cards, **14 px** for panels and **16 px** for windows. Follow an existing product convention where established.
- The shared minimum interaction target is **44 px** for desktop and touch surfaces unless a platform-specific control imposes a documented exception.
- Use a consistent grid, aligned edges, predictable panel padding and readable line lengths.
- Prefer one primary work surface, one contextual inspector and secondary navigation that can collapse. Remove panels that do not serve the product's main task.
- Dense tables may be compact, but their controls, labels and state indicators must remain legible and operable.

## 5. Shared component grammar

Products should express the same behavior through equivalent components even when implemented in different toolkits:

- **Application shell:** product identity, primary navigation, workspace and persistent status area.
- **Navigation:** consistent selected, hover, focus and disabled states; active state is visible without relying on color alone.
- **Buttons:** primary, secondary, quiet and destructive variants. One primary action per local decision area.
- **Inputs:** visible labels, help text, validation and keyboard focus; placeholders are not labels.
- **Tables and lists:** stable columns, clear empty/loading/error states, sortable headers only where sorting exists, and explicit row actions.
- **Panels and cards:** consistent spacing and hierarchy; no decorative card nesting.
- **Dialogs and confirmations:** clear title, consequence and safe cancel path; confirmations are required for irreversible or system-changing actions.
- **Status surfaces:** explicit text, icon or shape plus color; distinguish success, warning, failure, pending and unavailable.

Use native controls and platform accessibility features where they are the reliable choice. Do not add a framework or runtime solely to imitate the reference styling.

## 6. Interaction and accessibility

- Keyboard access is a first-class path: visible focus-visible styling, logical tab order, Escape handling and no keyboard traps.
- Preserve system text scaling, high-DPI behavior and platform conventions.
- Provide labels and accessible names for controls; pair icons with text when their meaning is not universal.
- Do not encode severity, success, selection, proof status or measurement meaning by color alone.
- Respect reduced-motion preferences. Motion should communicate state or spatial continuity, not decorate empty space.
- Use the shared motion tokens: **120 ms** fast, **180 ms** standard and **260 ms** spatial. Never make an operation depend on animation finishing.
- Loading, empty, failed, offline and permission-denied states must have distinct language and recovery guidance.
- Preserve contrast for real data, waveforms, code, formulas and evidence. Do not recolor domain data to fit the shell.

## 7. Motion and materials

Use flat, stable work surfaces by default. A limited elevation change, subtle fade or short slide may support a real menu, dialog or navigation transition. Blur, translucency, parallax, gradients, noise and glow are optional atmosphere, never functional dependencies. Opaque fallbacks are mandatory. Avoid permanent animation in editors, diagnostics, research and inspection workflows.

## 8. Product profiles

The following identities remain intentionally distinct. Shared grammar is mandatory; the local color profile and composition are product-owned.

| Product | Experience profile | Identity rule |
|---|---|---|
| **Pytyliki** | Precision measurement workbench | Noir/white/yellow shell; measurements and hardware evidence retain exact neutral/semantic meaning |
| **Reaper** | Flow-first editor and developer toolchain | Technical dark workspace, compact navigation, code-first typography; syntax colors remain language semantics |
| **OPlague** | Hardware evidence and lifecycle workbench | Preserve Imperial Blue / Charcoal / Alabaster and its contrast rules; red and cerulean stay restricted semantic/graphic accents |
| **VentuSample** | Audio and sample-production workstation | Dark studio surfaces; waveforms and meters retain audio-domain meaning; accent marks selection and transport state |
| **Duck** | Operating system and Mora desktop shell | Duck is the only user-facing OS name; black/white/yellow foundation; Mora remains the desktop-shell name |
| **Kaskad** | Mathematical research and reading system | Editorial reading layout, exact formula typography and traceable evidence; color never implies proof validity |
| **SAM** | Repository policy and merge-control plane | Dense but calm control-room layout; explicit queue, approval and check states |
| **KUNGEN** | Karate learning and editorial handbook | Preserve KUNGEN QUIET PRISM (violet/grey/white/raven black), approved mark and authored visual grammar |

A profile is not an implementation claim. A design token, mockup or roadmap entry must not be described as shipped functionality until the implementation exists and has been checked.

## 9. Product and information integrity

- Product names, technical identifiers and compatibility aliases are separate concerns.
- The operating system is named **Duck** in user-facing copy. The existing GitHub repository slug **DAK**, stable ABI identifiers and historical migration paths may remain technical locators; they are not alternate product names.
- **Reaper** is the language name and must retain this exact spelling.
- Preserve existing ownership boundaries: audio modules belong to VentuSample; Potreby remains an offline 1-v-1 fighting game; product-specific safety and authorization boundaries stay intact.
- Never imply that a feature, binary, native backend, platform or security guarantee exists solely because it appears in a design document.
- For a system-changing action, explain scope and consequence before confirmation; keep read-only inspection separate from mutation.

## 10. README and documentation pattern

Every repository README should surface, near the top:
1. the product's canonical name and one-sentence purpose;
2. its local experience profile;
3. the shared IVHS design system;
4. current build/test entry points and honest release status;
5. architecture, safety and implementation limits that materially affect use.

Prefer concise navigation tables and task-oriented sections. Keep status badges accurate. Avoid duplicate feature inventories, decorative banners that push practical information below the fold, and unsupported claims such as "complete", "production-ready" or "fully native".

## 11. Adoption and governance

1. Treat this file as the shared design authority; each repository's docs/IVHS_EXPERIENCE_PROFILE.md is its local adapter.
2. Existing product-specific design specifications remain authoritative for their unique identity and domain semantics; this standard governs shared interaction grammar and cross-product consistency.
3. Prefer existing dependencies and local component systems. Do not add a design framework just to reproduce tokens.
4. Move repeated UI primitives into a shared package only after at least two real implementations demonstrate stable APIs and the release/versioning cost is understood.
5. Change one surface at a time, preserve tests and compatibility, and review visual states at normal, high-DPI, narrow and keyboard-only conditions.
6. Update the local profile and this standard together when a cross-product rule changes.

The target is one coherent portfolio with distinct products—not one giant application, not cloned interfaces, and not a forced monolith of unrelated source trees.
