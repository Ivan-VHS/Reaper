# UI/UX 2026 — shared product interface contract

**Maintainer:** Ivan-VHS · **Product:** Reaper Studio  
**Design language:** AETHER-ANAS / Dak — consistent white/blue/red identity adapted to native platform behavior.

This is an implementation contract for an operational desktop tool. The next useful task should be obvious, information should stay legible, and visual feedback must never interrupt code execution or debugging.

## Semantic palette

| Token | Value | Role |
|---|---|---|
| page | #050505 | Stable tonic foundation |
| surface | #101010 | Main work panels and editor |
| elevated | #181818 | Secondary surfaces |
| fg | #FFFFFF | Primary text and source content |
| secondary | #D8D8D8 | Supporting content |
| muted | #A3A3A3 | Hints and metadata |
| brand | #FFD700 | Fifth / primary action signal |
| brand_hover | #FFE36E | Action hover and focus emphasis |
| on_brand | #070707 | Text on the gold action surface |
| selection | #3B3000 | Selected content |
| danger | #FF7777 | Critical/destructive states only |
| success | #6EDAA3 | Successful operation |
| info | #79B8FF | Informational state |

Black and white carry the stable workspace and content hierarchy. Yellow is reserved for primary action, selection emphasis and keyboard focus. Red, green and blue retain their established status meanings; tonal styling never overrides diagnostic severity.

## Audio-derived tonal grammar

The two supplied audio versions produce different but related chromatic centres: the first is strongly consistent with C natural minor; the second moves toward a G-minor centre and contains more mixed sections. Treat this as a visual design reference, not a claim that every section uses one static chord.

| Harmonic role | C-minor reference | G-minor reference | UI responsibility |
|---|---|---|---|
| Tonic | C | G | Stable page, shell and navigation foundation |
| Minor third | Eb | Bb | Secondary information plane and supporting hierarchy |
| Perfect fifth | G | D | Primary action, selected state and focus accent |

The palette remains stable when the harmonic centre changes: the note's *function* transfers, not its literal colour. Never apply note colours to syntax, severity or numerical data where that would override their domain semantics.

The source rhythm suggests a 4/4 framework with a 16-step subdivision. At the faster version's approximate 152 BPM, one sixteenth-note spans about 99 ms; around 74 BPM it spans about 203 ms. Use this as a timing reference only: acknowledgement remains 0–40 ms, hover/focus 80–140 ms, pane transitions 160–240 ms, and context transitions 260–380 ms. UI animation never drives or follows the audio engine, debugger, compiler or worker timing. Reduced Motion and Eco remain authoritative.

## Hierarchy and density

- Editor-first: source text is primary; output, variables and debugger panes remain secondary but quickly reachable.
- Keep Check, Run, Debug, Continue, Step and Stop as distinct operations.
- Use an 8 px spacing rhythm, persistent labels and explicit units.
- Prefer 40–44 px action targets; dense tables may use 34–36 px rows where readable.
- Use native system fonts for controls and monospace typography for source and diagnostics.

## Accessibility and input

- Give interactive controls meaningful accessible names and visible keyboard focus.
- Preserve Ctrl+O, Ctrl+S, F5, Shift+F5 and F9, plus native text-selection and navigation behavior.
- Target 4.5:1 contrast for normal text and 3:1 for focus; aim for 7:1 for primary body text where practical.
- Reduced Motion overrides Expressive Motion; Eco suppresses nonessential visual work. Honor native OS settings and `UI_REDUCED_MOTION`.
- Never use color, hover or motion as the only signal.

## Motion 2026

| Event | Timing |
|---|---:|
| Direct acknowledgement | 0–40 ms |
| Hover/focus/state | 80–140 ms |
| Pane transition | 160–240 ms |
| Context transition | 260–380 ms |
| Reduced-motion replacement | ≤80 ms |

Expressive Motion may scale supported transitions by 1.35×, capped at 380 ms. Reduced Motion removes spatial movement and caps retained fades at 80 ms; Eco follows the same conservative path. Animation remains on the UI thread and never changes runtime, worker, build or debugger timing.

## Responsive and high-DPI

Reflow panes rather than hide essential actions. Validate narrow/wide layouts, keyboard-only operation, and 100%, 125%, 150% and 200% scaling. Manual monitor review remains an acceptance item until performed.

## Product-specific implementation

Reaper Studio is an editor-first Tkinter IDE. Source readability, output, variable inspection, debugger context and keyboard-first commands outrank decorative dashboards. Preserve Check / Run / Debug distinctions and shortcuts. Apply shared tokens to ttk and classic Tk surfaces. Motion must not affect language runtime, workers, embedded builds or debugger paths.

## Engineering references

- [Qt Accessibility](https://doc.qt.io/qt-6/accessible.html) · [Qt High DPI](https://doc.qt.io/qt-6/highdpi.html)
- [WCAG 2.2 Focus Appearance](https://www.w3.org/WAI/WCAG22/Understanding/focus-appearance.html)
- [Microsoft Windows app design](https://learn.microsoft.com/windows/apps/design/)

These references define targets, not unverified test claims.


## Native desktop rule

Reaper Studio remains a native Tk desktop application. Use host-native controls,
keyboard focus, text selection, menus and file dialogs; do not replace the
desktop entry point with HTML, a browser shell or a WebView. Public web pages and
explicit browser previews are separate products, not evidence of a native app.
Future Mora workbench panels must use native host-panel surfaces and retain
their owning repository's data, security and lifecycle contracts. A panel marked
`specified, not activated` is not an implemented GUI.

Dark and default Studio surfaces use `#050505`, `#101010` and `#181818`.
Reaper retains blue for actions/navigation and red for critical operations. Keep
the editor opaque and source-first; do not place blur, parallax or ambient motion
over source, diagnostics or debugger state.


## MORA appearance normalization

Reaper exposes exactly two selectable appearance modes: `MORA Light` and `MORA Dark`. Historical settings `mora`/`night` resolve to Dark; `dawn`/`sunset` resolve to Light. These labels are migration aliases only and are not separate UI presets. The active session choice takes precedence over a new startup hand-off, while `MORA_THEME_MODE` supplies the initial mode before saved defaults.
