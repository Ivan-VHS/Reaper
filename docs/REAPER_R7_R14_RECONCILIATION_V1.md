# Reaper developer-workbench reconciliation — eight adapted stages

**Owner:** Reaper  
**Scope:** diagnostics, editor services, debugging and native compiler qualification  
**Status:** source-reconciled roadmap; selected quick-fix slice implemented in this branch  
**Historical evidence limit:** the conversation record preserves the R7–R14 labels and broad goals, but not a trustworthy original per-stage specification. The map below is therefore an **adapted sequence from the present Reaper source**, not a claim to have recovered the former eight stage definitions verbatim.

## Canonical application

All language, compiler, diagnostics, IDE, LSP and DAP behavior belongs in one application: **Reaper**. No former compiler/tooling product name remains as a separate executable, runtime, language or editor package. The language remains Reaper.

## Stage-by-stage reconciliation

| Adapted stage | Canonical implementation | Maturity | Acceptance evidence / remaining gate |
|---|---|---|---|
| R7 — stable diagnostics | `reaper/diagnostic_catalog.py`, `reaper/diagnostics.py`, `docs/errors/DIAGNOSTICS.md` | Implemented | Stable IDs, localized explanations and regression coverage; retain registry compatibility. |
| R8 — source-coordinate contract | `reaper/source.py`, `reaper/language_service.py`, LSP range adapter | Implemented | Code-point/UTF-8 source coordinates and UTF-16 LSP positions must remain distinct; Unicode/multiline tests are authoritative. |
| R9 — live editor diagnostics | `reaper/language_service.py`, `reaper/lsp.py` | Implemented | Open/change/close, versioned diagnostics, background analysis, completion, hover and source ranges are covered by language-service tests. |
| R10 — navigation and workspace editing | `reaper/lsp.py`, `LanguageService` | Implemented for the open-buffer scope | Definition, references, rename, document/workspace symbols and formatting; workspace indexing is limited to open buffers. |
| R11 — bounded quick fixes and runtime repair | `reaper/lsp.py::_code_actions`, `reaper/runtime_repair.py`, `reaper/desktop.py::run_source` | Initial runtime repair implemented; conservative scope | Runtime failures can propose a source-local fix; only a complete candidate passing bounded isolated execution is auto-applied, and only against the unchanged editor snapshot. Ambiguous or unsafe candidates remain suggestions. |
| R12 — interactive debugging | `reaper/dap.py`, `reaper/debugger.py` | Partial | Launch, line breakpoints, continue/next/step-in, stack, scopes/locals and terminate exist. Pause, conditional breakpoints, set-variable and reverse stepping are explicitly unsupported. |
| R13 — native compiler hand-off | typed IR, C17 lowering and native conformance corpus | Partial | The Python reference runtime remains broad compatibility behavior; the native subset and backend are not represented as a complete compiler. |
| R14 — release conformance | tests, CMake/CTest, CI and target-specific build evidence | Partial / continuous gate | Exact-head test/CI must pass for each supported OS/toolchain; a roadmap entry or successful isolated test is not release qualification. |

## Quick-fix contract

The new LSP `textDocument/codeAction` handler exposes only repairs with deterministic local effects:

- `RPR-E0014`: remove the single unmatched closing bracket/parenthesis/brace at its diagnostic range.
- `RPR-W0001`: insert the matching closer at the end of the document only when exactly one unclosed opener exists and its source character is unambiguous.
- Multiple unmatched openers, malformed spans, closed documents and unknown source characters produce no edit.

The handler does not reformat whole files, rewrite expressions, change declarations, execute code or infer the user's intent. Clients can still inspect the diagnostic and edit manually.

## Runtime Error-to-Code Amplification

The first deterministic repair rules are implemented in `reaper/runtime_repair.py`:

- `unknown-name-typo`: correct one unique unresolved identifier only when one declared name is a sufficiently strong match.
- `immutable-binding`: change the unique `make` declaration to `vary` when the runtime explicitly reports an immutable reassignment.

The full candidate is replayed in a fresh reference interpreter with native FFI disabled and strict execution/resource/output budgets. Candidate execution is skipped for call/grouping syntax or known external-effect operations. Reaper Studio applies a verified candidate only when the active buffer still equals the exact failed snapshot; otherwise it displays the candidate without overwriting edits.

The contract, state model and limitations are documented in [Runtime Error-to-Code v1](engineering/RUNTIME_ERROR_TO_CODE_V1.md). Focused regression tests live in `tests/test_runtime_repair.py`. This is an initial repair surface, not a claim that arbitrary runtime failures can be safely or automatically rewritten.

## Compatibility and naming

- Existing diagnostic IDs and source/UTF-16 mapping are compatibility contracts.
- LSP and DAP are protocols, not separate products.
- No new global runtime or parallel diagnostic registry is introduced.
- Native compiler maturity remains split by semantic subset and target; do not label the language/compiler “complete” until the conformance matrix says so.

## Verification

Run from the Reaper repository root:

```sh
python -m unittest discover -s tests -p test_diagnostics.py -v
python -m unittest discover -s tests -p test_language_service.py -v
python -m unittest discover -s tests -p test_dap.py -v
```

The exact-head Reaper CI remains the required platform gate. The quick-fix tests in `tests/test_language_service.py` cover closer removal, one-opener completion and the no-guess rule for multiple openers.
