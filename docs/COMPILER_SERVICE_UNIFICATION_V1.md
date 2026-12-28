# Reaper Compiler Service Unification v1

**Contract:** `reaper.compiler-service/v1`  
**Canonical semantic checker:** `reaper.typecheck`  
**Status:** shared reference-frontend entrypoints implemented; full IR/backend convergence remains staged.

## Purpose

This contract removes adapter-owned copies of the parse-and-type-check sequence. CLI checks, editor analysis, backend checks, Studio checks and module validation must reuse the same Reaper parser and semantic checker. Client layers may adapt presentation and transport, but may not redefine type rules.

## Canonical entrypoints

| API | Responsibility | Use |
|---|---|---|
| `check_source(source, filename, syntax=None)` | Parse source with the selected syntax profile, then run the canonical semantic checker | Source-facing clients |
| `check_tree(tree, filename)` | Run the canonical semantic checker on an already parsed AST | Clients that already need the AST, such as module loading and restricted execution |
| `diagnostic_from_error(error)` | Convert a Reaper exception into the stable stage/code/span diagnostic envelope | Protocol and service boundaries |

The canonical source path is:

```text
UTF-8 source
  -> parse(source, filename, syntax)
  -> check_tree(AST, filename)
  -> TypeCheckResult
  -> client adapter
```

The parser remains responsible for grammar and source-profile behavior. The type checker remains responsible for supported semantic rules. The language service may keep editor-only recovery hints (for example, a suggested closing delimiter), but those hints do not define a second parser or semantic model.

## Adapter ownership

- **CLI `--check`:** calls `check_source`; syntax-only mode still stops after the canonical parser.
- **LSP / LanguageService:** calls `check_source` and uses `diagnostic_from_error` for parser failures. Symbol indexing and incomplete-buffer recovery remain editor concerns.
- **BackendService:** calls `check_source` for checks and `check_tree` when execution has already parsed the source. Parser failures include the shared diagnostic envelope in the API response.
- **Reaper Studio:** continues to delegate checks to BackendService, so it inherits the same semantic result without embedding type rules in the UI.
- **Module loader:** validates each already-parsed module AST through `check_tree`.

## Compatibility rules

1. This is a refactor of the reference semantic path, not a grammar or runtime change.
2. Existing diagnostic codes, severity, messages and source ranges remain stable for the same source/profile.
3. Backend parser-error diagnostics are additive to the existing `error` field; the legacy status and error code remain available.
4. A client that already owns an AST must not parse the same source again solely to type-check it.
5. Syntax profiles are passed explicitly when the caller already selected one; file-extension-based profile selection remains the default.
6. No native C17, bytecode, Quarry IR or self-hosted backend parity is implied by sharing this checker.

## Boundaries that remain separate

- `reaper.platform_v2.core.compile_source` is the additive Language Platform v2 pipeline, including effect analysis and Typed AST v2. It is not silently substituted for every legacy client until the v2 migration gates pass.
- `reaper.compiler.compile_source` and the bounded C17/native AOT path retain their own documented IR and backend maturity limits.
- Runtime engine behavior, ABI lowering, object emission, linking and loading still require independent conformance evidence.

## Verification

`tests/test_compiler_unification.py` checks that source and AST entrypoints agree, LanguageService and BackendService expose the same semantic diagnostics, parser errors retain stable codes, and CLI `--check` uses the canonical source checker.
