# Reaper — Documentation Profile v1

> **Purpose:** make every Reaper language and tooling document readable on its own while preserving exact language semantics, compiler/runtime boundaries, stable diagnostics and binary interfaces.
>
> **Role:** repository-specific editorial profile. The shared normative rules live in [Ivan-VHS Unified Documentation and Semantics Standard v1.3](https://github.com/Ivan-VHS/DAK/blob/docs/standalone-visual-documentation-v1/docs/UNIFIED_DOCUMENTATION_STANDARD.md).

## Reader context

Reaper is a flow-first programming language with a Python reference runtime, explicit module system, developer tooling and an evolving native C17 implementation. Each document must identify whether it governs syntax, semantics, frontend, IR/VM, runtime, compiler backend, ABI/FFI, editor tooling or a platform integration.

## Facts every relevant page must keep explicit

- Use the exact language name **Reaper** and the .rpr source extension; identify additional syntax profiles explicitly.
- Distinguish lexical grammar, parsing, semantic validation, IR, VM, interpreter compatibility behavior, native C17 subset and future compiler work.
- Preserve operator spelling and precedence, tokenization, source spans, evaluation order, scoping, effects and diagnostic identifiers exactly.
- For diagnostics, state the stable code, trigger condition, source location, message and available remediation where applicable.
- For module/import behavior, document resolution order, cache semantics, cycles, visibility and failure behavior.
- For ABI/FFI, preserve calling convention, symbol names, field layout, integer widths, ownership, lifetime, alignment and platform restrictions.
- State resource limits and effects explicitly; a quota or restricted host adapter must not be described as a security sandbox.
- Separate implemented behavior from proposals, experimental paths and self-hosting goals.

## Recommended visual treatment

| Document subject | Useful visual |
|---|---|
| Compiler pipeline | Lexer → parser → semantic checks → IR → selected execution backend, with maturity labels. |
| Module loading | Resolution and cache sequence, including cycle/error branches. |
| Diagnostic | Trigger → stable code → source span → quick fix → verification table. |
| ABI | Caller/callee diagram and field-layout table. |
| Toolchain | Exact command flow with prerequisites and generated artifacts. |

## Self-contained page pattern

1. At a glance: language/tooling layer, document role, maturity and supported profile.
2. Terms and syntax: minimal definitions, grammar fragment and exact examples.
3. Contract: normative rules, inputs/outputs, effects, errors and limits.
4. Execution: how the rule behaves, including edge cases.
5. Verification: conformance tests and source ownership.
6. Compatibility: platform/version notes and migration implications.

## Acceptance

- [ ] A reader can tell whether the page describes current semantics, a reference implementation or a future target.
- [ ] Syntax, precedence, diagnostics, ABI details and examples match the canonical implementation and conformance corpus.
- [ ] Python, C17, VM and editor capabilities are not conflated.
- [ ] Code examples specify whether they are valid, rejected or illustrative pseudocode.
- [ ] No external portfolio link is required to understand the local contract.
