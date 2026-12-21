# Reaper — Design map v1

**Scope:** language documentation, source tooling, editor surfaces, CLI/REPL output and brand collateral.  
**Primary journey:** Open a project or source file → Inspect syntax and language version → Resolve diagnostics → Review semantic representation → Run on a supported execution path → Compare output with a conformance fixture.

## Information architecture

Projects → Editor → Diagnostics → Semantic view → Execution trace → Conformance → Targets/toolchain → Documentation.

## Primary user journey

1. Open a project or source file
2. Inspect syntax and language version
3. Resolve diagnostics
4. Review semantic representation
5. Run on a supported execution path
6. Compare output with a conformance fixture

## Surface map

### Project and language overview (start)

Orient developers to the supported language slice and next action

- project/workspace selector
- language version and target
- quick actions
- status and documentation route

### Source editor (editor)

Make source structure and diagnostics visible without hiding syntax

- source tabs
- line gutter and ranges
- syntax and token styling
- keyboard command palette

### Diagnostics and fixes (diagnostics)

Explain the exact rule, location, severity and remediation confidence

- diagnostic list
- source range
- rule identifier
- safe fix preview where implemented

### Semantic inspector (semantics)

Expose supported AST/IR and semantic boundaries

- syntax tree
- typed representation
- symbol and scope panel
- unsupported-feature explanation

### Execution trace (trace)

Relate source operations to observed runtime events

- trace timeline
- event details
- runtime/backend identity
- limits and errors

### Conformance lab (conformance)

Make language claims reproducible against named fixtures

- fixture catalogue
- expected/actual output
- target profile
- test result and logs

![Reaper design map](../assets/identity/design-map.svg)

## Component and state model

developer-workbench-shell · source-tab · syntax-gutter · diagnostic-item · rule-reference · semantic-tree · symbol-inspector · trace-event · target-selector · conformance-case · command-palette · status-label.

State vocabulary: clean · modified · parsing · diagnostic-error · diagnostic-warning · semantic-unsupported · runtime-ready · running · completed · runtime-failed · conformance-pass · conformance-fail · target-unavailable.

A diagnostic includes rule identifier, source range, severity and a next step. Runtime events identify the execution path and target. Unsupported syntax remains explicitly unsupported rather than appearing as a successful semantic or code-generation stage.

## Layout and responsive behaviour

- **Desktop:** editor-first three-pane workbench; source in the centre, navigation left, semantic/diagnostic inspector right or below.
- **Tablet:** source remains central; inspectors collapse into labelled panels.
- **Compact:** source-first view, diagnostic drawer, visible run target and state.
- Keep language version and selected backend in the header whenever execution or compilation is shown.

## Interaction and accessibility

Keyboard-first navigation is mandatory. Diagnostics link to exact source ranges. Fixes are previewed before application. An execution action names the runtime/backend. Use 4.5:1 normal-text contrast, visible 2 px focus, 44 px targets where possible and reduced-motion handling. Status uses text, symbol and colour; never colour alone.

## Design-system implementation map

| Layer | Contract | Adoption rule |
|---|---|---|
| Brand | semantic-branch mark and exact wordmark | supplied lockup; no threat/horror motifs |
| Tokens | dark/light language palette | map roles to editor and native UI theme |
| Editor | source, tabs, gutter, command palette | syntax colour never replaces diagnostics |
| Semantic tools | AST/IR, symbol and scope views | show phase and implementation status |
| Runtime | trace and execution details | label runtime, backend and supported target |
| Conformance | fixture evidence | show expected/actual output and limits |

## Verification gates

Run python tools/validate_identity_map.py. Test both themes, a keyboard-only editor journey, visible focus, long identifiers, large text, reduced motion and diagnostic states with colour disabled. Confirm source examples and runtime semantics are unaffected by the presentation layer.