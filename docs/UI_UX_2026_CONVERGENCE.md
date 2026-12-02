# UI/UX 2026 — Reaper Studio convergence

**Product:** Reaper Studio · **Shell:** Native Tkinter IDE · **Visual system:** Mora Revival

Reaper is an editor-first development environment. The shell should feel modern, deliberate and high-signal without turning the IDE into a decorative dashboard. Mora supplies the graphite frame, restrained golden action language, neutral typography and consistent geometry; source syntax, diagnostics and runtime states retain their own meanings.

## Semantic palette

| Token | Mora default | Role |
|---|---|---|
| bg | #050505 | Workspace |
| surface | #101010 | Editor and primary panels |
| elevated | #171717 | Secondary panes |
| fg | #FFFFFF | Primary text |
| secondary | #E5E5E5 | Supporting copy |
| muted | #A6A6A6 | Metadata |
| brand | #FFD700 | Primary action |
| brand_hover / focus | #FFE6A3 | Hover and keyboard focus |
| on_brand | #070707 | Text on gold |
| red | #FF7777 | Critical/destructive states |
| border | #343434 | Structural edge |
| selection | #2B2200 | Selected content |

Previously shipped Light, Dark, Dawn, Sunset and Night presets remain selectable for backwards compatibility. Mora is the shared first-run profile; status colours and syntax highlighting are not converted into brand decoration.

## Hierarchy and density

- Source editor first; project tree, output, variables and debugger remain secondary but quickly reachable.
- Keep Check, Run, Debug, Continue, Step and Stop as distinct operations.
- Use the 4 px spacing base and 4/8/12/16/24/32/48 px scale.
- Interactive targets are at least 44 px where platform geometry permits; dense data remains readable.
- Use system sans-serif for controls and Cascadia Code for source and diagnostics.
- The gold frame accent is a small edge cue, not a large banner. Preserve calm editor contrast.

## Accessibility and input

- Preserve Ctrl+O, Ctrl+S, F5, Shift+F5, F9, native selection and keyboard traversal.
- Maintain visible 2 px focus, accessible names, text scaling and high-DPI behavior.
- Target 4.5:1 normal-text contrast and 7:1 primary copy where practical.
- Status and errors require text/icon labels; colour alone is insufficient.

## Motion

| Event | Timing |
|---|---:|
| Hover/focus/state | 80–140 ms |
| Pane transition | 160–240 ms |
| Context transition | 260–380 ms |
| Reduced-motion replacement | ≤80 ms |

Reduced Motion and Eco suppress nonessential movement. Motion never changes parser, language service, runtime, worker, build or debugger timing.

## Product-specific implementation

Keep source readability, output, variable inspection, debugger context and keyboard-first commands ahead of decorative surfaces. Preserve Check / Run / Debug distinctions, project workflows and native Tk/ttk behavior. Manual monitor and assistive-technology review remains a release acceptance item; this document does not claim it has been completed.
