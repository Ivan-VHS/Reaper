# Reaper — IVHS Experience Profile

**Product role:** flow-first programming language, semantic core, Studio and compiler toolchain.  
**Shared authority:** [IVHS Design System 2027](IVHS_DESIGN_SYSTEM_2027.md).

## Experience direction

**Flow Foundry.** Treat the editor and toolchain as a precise developer workspace: strong code readability, predictable panel geometry, fast navigation and clear diagnostics. The interface should be dense without feeling cramped.

## Local rules

- Use a stable editor canvas with clear line, selection, caret, diagnostic and diff states.
- JetBrains Mono / IBM Plex Mono is the default for source, tokens, paths and diagnostics; Inter or IBM Plex Sans handles navigation and explanatory UI.
- Signal yellow marks the active operation, selected workspace or primary action. Syntax highlighting remains language-semantic and must not collapse into the brand palette.
- Keep source, diagnostics, build output and project navigation visibly distinct. Avoid nested glass cards and excessive editor chrome.
- Show whether a capability is a parser, reference runtime, native backend, compiler or host adapter; never imply implementation parity without evidence.
- Preserve the exact language spelling **Reaper** and the .rpr extension.

## Primary composition

Project/navigation rail, editor workspace, optional diagnostics or symbol inspector, and a concise bottom status strip. Panels are resizable/collapsible where already supported. Keyboard shortcuts and visible focus take priority over decorative transitions.

## Do not

Do not rename the language, change syntax or ABI in a visual pass, or claim a native feature is available because it appears in the editor design.
