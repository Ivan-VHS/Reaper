# UTKA Unified UI/UX 2026 — Reaper Studio

**Product:** Reaper Studio  
**Purpose:** Flow-first programming language and native editor/toolchain.  
**Status:** canonical design contract and 50-pattern product UX inventory; this file is not proof that every listed surface is implemented.

## 1. Unified direction

Use the shared UTKA neutral/gold editor shell, with syntax, diagnostics and source semantics retaining their own meaning. Keep code surfaces opaque and calm; the visual layer never changes language or runtime behavior.

All products share one interaction grammar: task-first hierarchy, visible state, predictable navigation, honest progress, progressive disclosure, reusable components, keyboard access, high-DPI behavior and restrained motion. The common language is modern technical editorial design: precise grids, quiet surfaces, sharp typographic hierarchy, fine borders, purposeful density and one focused accent rather than decorative noise.

The shared system does not force the same screen layout onto every product. An editor remains an editor, an evidence inspector remains read-only, a mathematical reader remains editorial, an audio workstation remains a production surface, and KUNGEN remains a learning system.

## 2. Consolidated source documents

- docs/UI_UX_2026_CONVERGENCE.md
- docs/UI_UX_ATLAS_2026.md
- docs/UI_UX_SYSTEM.md
- docs/UI_UX_PROFILE_STAGE_0_5.md
- docs/INFERNAL_VISUAL_SYSTEM.md
- design-system/IVHS_COLOR_SYSTEM_V1.md
- design-system/TYPOGRAPHY_SYSTEM_V1.md

When documents disagree, preserve product semantics, safety/privacy boundaries and actual implementation evidence first; then apply the common interaction/accessibility contract; then the repository's canonical semantic tokens; then product-owned visual identity; and only then optional decorative profiles. Older visual systems are retained as adapters or references, not as competing button, navigation, spacing, focus or motion standards.

## 3. Shared visual foundation

- **Palette:** use the repository's canonical semantic token source. UTKA technical shells use IVHS Triad 22 black/white/yellow; explicitly owned identities such as Kaskad and KUNGEN retain their own brand accents.
- **Typography:** follow UTS-30 where adopted. Inter for interface; IBM Plex Sans for technical hierarchy; JetBrains Mono / IBM Plex Mono for code, IDs and measurements; Literata/PT Serif for sustained research reading. Decorative faces are restricted to short identity artwork.
- **Geometry:** 4 px base scale; preferred steps 4, 8, 12, 16, 24, 32 and 48 px; 8 px is the common layout rhythm.
- **Targets:** 40–44 logical px for frequent desktop actions; 44 px minimum where practical for touch and 48 dp for touch-first surfaces.
- **Surfaces:** stable opaque panels for code, logs, measurements, formulas, waveforms, evidence and tables. Translucency is optional shell chrome only, with an opaque fallback.
- **Composition:** one primary task surface, one contextual inspector and secondary navigation/tools that can collapse.

Semantic roles are named: `page`, `surface`, `raised`, `text`, `secondary`, `muted`, `border`, `brand`, `onBrand`, `focus`, `selection`, `success`, `warning`, `error` and `info`. Status always has text/icon/shape alongside colour; yellow is a focused action signal, not long-form body text; text on yellow is dark ink.

## 4. Shared interaction grammar

- Persistent context: product identity, current workspace/object, scoped search or command entry and genuine session state.
- Primary work surface owns the largest area; contextual inspector shows selected-object facts, provenance, units, status and help.
- Contextual action rows keep a small set of labeled actions next to the object they affect.
- Filters show scope and selected state; queries survive navigation.
- Dialogs explain consequences, provide primary/cancel actions, safe Escape handling and focus restoration.
- Feedback acknowledges local actions immediately and announces completion only after the operation completes.
- Empty, loading, stale, partial, failed and successful states are distinct; never simulate telemetry, progress or backend state.
- Destructive actions state scope/consequence and provide undo/recovery where the data model supports it.

## 5. Accessibility, motion and performance

- Meet WCAG 2.2 AA: 4.5:1 normal text and 3:1 large text and essential non-text control boundaries; aim higher for sustained reading.
- Full keyboard operation, visible focus distinct from hover/selection, meaningful accessible names, label/control associations and logical focus restoration are mandatory.
- Test 100%, 125%, 150% and 200% scaling, narrow layouts, localization expansion and keyboard-only operation.
- Respect high contrast, text scaling and OS reduced-motion preferences. Colour, motion and hover are never the only state cue.
- Motion budgets: acknowledgement 0–40 ms; hover/focus 80–140 ms; pane transition 160–240 ms; context transition 260–380 ms. Reduced Motion removes spatial movement and caps retained fades at 80 ms.
- Eco mode suppresses nonessential refresh, particles, blur and ambient effects. No perpetual animation, flashing or decorative parallax in precision workflows.
- Presentation code never enters DSP, benchmark, hardware inspection, kernel, compiler, queue-policy, proof-validation or other domain-critical worker paths.
- Never recolour measurements, waveforms, syntax meaning, mathematical proof status or security severity as brand decoration.

## 6. Product UX inventory — exactly 50 patterns

This is the product-specific design backlog and acceptance map. Each item is a UX contract to implement or verify against the real product; it does not assert current runtime availability.

### 1. Editor and navigation

01. **Editor-first workspace.** Give source code the dominant area; output and tool panes remain secondary but quickly reachable.
02. **Document tabs.** Show file, dirty state and language profile; protect unsaved edits on close.
03. **Split editor.** Support horizontal/vertical splits with independent scroll and optional synchronized navigation.
04. **Project explorer.** Browse workspace files and declared roots; distinguish hidden/generated areas.
05. **Syntax highlighting.** Use token semantics and theme-safe contrast; diagnostics are not encoded by token color alone.

### 2. Language intelligence

06. **Whitespace view.** Expose tabs, spaces and line endings without changing source content.
07. **Breadcrumb navigation.** Show file/module/symbol path with keyboard navigation.
08. **Command palette.** Search editor, compiler and workspace commands with shortcut and execution scope.
09. **Symbol outline.** List declarations from the language index with stable navigation.
10. **Go to definition.** Navigate only when a resolved definition is known; distinguish unresolved symbols.

### 3. Diagnostics and editing

11. **Find references.** Show indexed references with file/line and result freshness.
12. **Rename preview.** Preview supported edits and conflicts before applying a symbol rename.
13. **Code completion.** Present typed/context-relevant candidates without stealing focus.
14. **Inline diagnostics.** Anchor stable diagnostic codes to exact source spans.
15. **Diagnostic inspector.** Filter by file, severity and code; preserve source location and copyable evidence.

### 4. Execution and debugger

16. **Quick fixes and code actions.** Offer only applicable actions and preview multi-file changes.
17. **Formatter preview.** Show a diff before formatting file/project; never rewrite silently.
18. **Language profile selector.** Expose canonical Reaper and supported source profiles with shared semantics.
19. **Check command.** Validate source without starting program execution; keep check distinct from run.
20. **Build command.** Show target/configuration and resulting artifact path.

### 5. Debugger and test workflow

21. **Run command.** Keep execution distinct from Check, Debug and Build; show selected entry point.
22. **Run output pane.** Stream bounded output with pause, clear, copy and search.
23. **Breakpoint list.** Add, disable and remove breakpoints with exact source feedback.
24. **Step controls.** Keep Continue, Step Into, Step Over, Step Out and Stop distinct.
25. **Variables inspector.** Show typed values and scope; distinguish unavailable from null.

### 6. Build and project management

26. **Watch expressions.** Add/remove explicit watches with evaluation errors and refresh semantics.
27. **Call-stack navigator.** Show frames/source locations and predictable source-context updates.
28. **Stop reason panel.** Explain why execution stopped using the runtime's actual reason/code.
29. **Test explorer.** List discovered tests, filters and last real test result.
30. **Test output and diffs.** Separate expected/actual output and retain copyable failure evidence.

### 7. Artifacts and tooling

31. **Build target matrix.** Select only configured targets and show missing toolchains.
32. **Artifact browser.** Show generated artifacts with path, size, build identity and timestamp.
33. **Toolchain status.** Distinguish installed, detected, configured and unavailable tools.
34. **Terminal integration.** Keep terminal commands separate from IDE actions and preserve working directory.
35. **Diff/change review.** Show line-level changes before accepting generated edits or refactors.

### 8. Personalization and access

36. **Session restore.** Restore tabs and pane layout without executing source automatically.
37. **Settings index.** Group editor, compiler, debugger and appearance preferences.
38. **Shortcut map.** Search/change shortcuts with collision detection and reset.
39. **Theme profiles.** Map dark/light/system through semantic tokens; legacy themes are compatibility adapters.
40. **Typography and code scale.** Use UTS-30 UI/code roles with independent editor zoom.

### 9. Quality and performance

41. **Focus/selection states.** Make caret, selection, keyboard focus and breakpoint states distinct.
42. **Reduced motion and Eco.** Suppress spatial transitions/nonessential refresh; never delay compiler/debugger.
43. **High-DPI layout.** Keep editor, pane dividers and targets usable at 200% scaling.
44. **Accessible action names.** Give icon-only commands accessible names, shortcuts and tooltips.
45. **Large file/output mode.** Keep editor responsive with bounded rendering and explicit truncation.

### 10. Trust and onboarding

46. **Error recovery.** Offer safe retry/reopen/copy-diagnostic actions while preserving original source.
47. **Project onboarding.** Explain actual project layout, first check and first run with installed toolchain.
48. **Execution trust boundary.** State that theme/editor state do not alter runtime permissions.
49. **Task progress.** Use measured progress only; otherwise show honest indeterminate state.
50. **Operation status ledger.** Separate queued, running, completed, cancelled and failed operations.

## 7. Architecture and capability truth

The shared design system owns presentation tokens, layout, navigation, interaction states, accessibility and motion. Product code owns domain state, validation, execution, data provenance, permissions and persistence. Theme changes never alter application behavior or protocol meaning.

If a feature needs a native compositor, device provider, background service, remote API, audio engine, compiler, privileged broker or another unavailable dependency, the UI must label that maturity boundary. Use explicit labels such as **Implemented**, **UI preview**, **Backend**, **Policy only**, **Native gate**, **Planned** and **Unsupported**; update them only with evidence.

## 8. Definition of Done

A UI/UX change is ready only when it uses semantic tokens and shared geometry; defines normal, hover, pressed, selected, disabled, focus, error and warning states; passes keyboard and accessible-name review; meets contrast targets in supported themes; survives 200% scaling, narrow layout and localization; honors Reduced Motion and Eco; represents empty/loading/partial/stale/failure states truthfully; preserves domain behavior and permissions; and records automated tests separately from manual platform checks.

A design document alone does not mark a feature complete.

## 9. Maintenance

This file is the repository's single entry point for the 2026 unified UI/UX contract and its 50-pattern product inventory. Preserve linked source documents for detailed requirements and historical traceability. Do not add another competing palette or component canon without updating the shared source and validating affected adapters.
