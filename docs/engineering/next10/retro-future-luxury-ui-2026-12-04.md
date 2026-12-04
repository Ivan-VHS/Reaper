# NEXT-10 — Retro-Future Luxury UI / Reaper

**Date:** 2026-12-04 · **Branch:** feat/retro-future-luxury-ui-v1

## Known / Inferred / Unknown
- **Known:** Reaper owns Studio/editor tooling, a web Kontexa shell and semantic identity tokens; current primary identity is lime/mineral/violet.
- **Inferred:** metallic shell framing and Symbian-style task navigation can be added as a layer without recoloring syntax or compiler diagnostics.
- **Unknown:** real monitor, high-DPI and assistive-technology review across all Studio/web targets.

| # | Outcome | Dependency / acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Audit UI entry points and theme tests | AGENTS, assets/identity tokens, Tk theme, Kontexa CSS and tests inspected | Several UI adapters; avoid changing compiler contracts | High | Verified |
| 2 | Define Reaper-specific visual overlay | Keep lime/mineral/violet brand and editor semantics | Cross-repo palette collisions; no global recolor | High | Ready |
| 3 | Extend semantic identity tokens | Add metal, glass, edge, compact-nav and density tokens | Unknown consumer may reject new keys; CSS-only additions | High | Ready |
| 4 | Refine Kontexa web shell | Title chrome, side rail, action states and responsive inspector | CSS regressions; append bounded selectors | Medium | Predicted |
| 5 | Refine native Tk/Win32 surfaces | Use palette-owned tokens for focus, selected tabs and panels | Native platform parity; keep fallbacks | Medium | Predicted |
| 6 | Add tests for token contract | Assert stable old palette plus new visual variables | Avoid broad snapshot rewrite | High | Predicted |
| 7 | Verify editor content hierarchy | Source and diagnostics remain unblurred, syntax unchanged | Dense layouts; test compact widths | High | Predicted |
| 8 | Update design documentation | Reaper visual system and design map reference new layer | Maintain authoring source of truth | High | Predicted |
| 9 | Run UI and language conformance checks | Reaper theme tests + repository CI | No local checkout via GitHub connector | Medium | Predicted |
| 10 | Open review PR and refresh NEXT-10 | Publish branch/commit/CI evidence only | Do not merge before checks | High | Predicted |
