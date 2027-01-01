# DAK appearance adapter — Ivan-VHS/Reaper

Scope: code editor chrome, syntax-neutral surfaces, theme and diagnostic panels.

This opt-in token adapter changes only editor presentation surfaces. Import `theme.css` and set `data-dak-theme` on the editor chrome root to adopt Signal Gold, Ivory or Blackline. Token CSS is separate from syntax highlighting and language semantics.

Surfaces: editor.chrome, workspace.navigation, diagnostics.panel, search.surface.

Guard: Does not alter Reaper syntax, compiler behavior, parser rules, LSP semantics or system policy.

Test: `node --test integrations/dak-appearance/adapter.test.mjs`. Canonical DAK contract: https://github.com/Ivan-VHS/DAK/blob/main/distribution/dak-appearance-theme-contract.v1.json
