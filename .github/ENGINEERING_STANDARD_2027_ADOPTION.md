# Engineering Standard 2027 — Reaper adoption

**Baseline:** this repository is the canonical home of the [Ivan-VHS Engineering Standard 2027](.github/ENGINEERING_STANDARD_2027.md), v1.0, 2026-12-28. The portfolio inventory is in [2027 Engineering Portfolio Audit](docs/2027_ENGINEERING_PORTFOLIO_AUDIT.md). This adoption record makes the compiler/language gates explicit and supplements `AGENTS.md`, the language constitution and existing architecture contracts.

## Repository-specific acceptance rules

1. Treat Reaper as the owner of language syntax, semantics, compiler behavior, runtime policy, standard library, developer tooling and cross-project orchestration.
2. Preserve source compatibility, grammar, typed semantics, error codes, bytecode/object formats, ABI, diagnostics and source maps through versioned contracts.
3. Every compiler change must test the relevant pipeline stages: lexer/parser, AST, semantic analysis, lowering, code generation, execution and diagnostics. Do not claim later-stage support because an earlier stage parses the syntax.
4. Use one canonical conformance corpus across the reference engine and VM/native backends. Compare observable output, errors, exit status, ordering and numeric behavior.
5. Test malformed programs, recursion/stack limits, integer overflow, division by zero, invalid encodings, resource exhaustion and deterministic replay.
6. Keep bootstrap compilers and compatibility runtimes visibly separate from the intended native/self-hosted implementation; publish parity evidence before changing the maturity label.
7. Keep generated language metadata and editor contributions derived from canonical grammar/schema sources. Update tests, docs and migration notes with contract changes.
8. Benchmark compiler and runtime hot paths using repeatable inputs and report the exact revision, host and methodology.

## Existing verification and first improvements

- Recursive tree snapshot: **5,695 entries**; **157** workflow definitions.
- `.github/workflows/ci.yml` validates GENREFLOW through the reference engine and VM, builds a C17 bootstrap and checks editor contributions. Preserve these as distinct contracts.
- Audit all workflow definitions for duplicate tests, ambiguous required check names, unnecessary write permissions and mutable third-party Action refs. GitHub recommends workflow dependency lockfiles where supported, otherwise verified full-length commit SHA pins.
- Keep the fast PR lane focused on language conformance and the affected toolchain; move broad cross-product matrices and long-running campaigns to scheduled/release lanes only when release coverage remains intact.

## GitHub protection gap observed

The active API-visible main ruleset contains only a branch-deletion prohibition. It does not itself declare PR requirements, required status checks or a non-fast-forward prohibition. Classic branch protection could not be read by the connected integration (HTTP 403), so separate protection remains unverified.

**Required settings follow-up:** require PRs and the actual compiler/conformance CI contexts on `main`; block force-push and deletion; configure independent review where available without locking out the sole maintainer.
