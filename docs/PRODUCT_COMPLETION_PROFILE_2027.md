# Reaper — Product Completion Profile (2027)


> **Portfolio baseline:** [Free Toolchain and Product Quality Standard — 2027](https://github.com/Ivan-VHS/Reaper/blob/docs/free-toolchain-standard-2027/docs/FREE_TOOLCHAIN_AND_PRODUCT_QUALITY_2027.md). The shared contract owns default free toolchains, release evidence and common security gates; this profile defines the product-specific implementation.
**Product boundary:** Reaper is the Flow-First programming language and its parser/compiler/runtime/toolchain, CLI, Studio, editor and explicitly versioned integrations. Its language semantics and conformance contracts are canonical; downstream products must not silently fork those semantics.

## Approved free toolchain
- Language core: Reaper itself, with native C/C++ support components only where declared by existing contracts.
- .NET application integrations: .NET 10 LTS as the production baseline; .NET 11 STS as a forward-compatibility lane when applicable.
- Web surfaces: Node.js 26 Active LTS, TypeScript strict mode and pnpm, with exact lockfiles.
- Repository tooling: Python 3.15.3 for supporting validation where current project minimums permit it; preserve current declared minimums for consumers.
- Optional native components: Rust 1.101.0 stable only where an existing ABI/contract has a concrete reason for it.
- Quality tools: compiler/parser conformance suite, migration fixtures, CTest for native components, dotnet format/analyzers/xUnit for managed applications, Ruff/Pyright/pytest for Python support, ESLint/Prettier/Vitest/Playwright for TypeScript/web applications.

## Release gates
1. Build the language distribution and toolchain from a clean checkout; record exact host, runtime and compiler versions.
2. Run grammar, parser, semantic, type, diagnostic and standard-library conformance tests; preserve stable diagnostic codes and documented source locations.
3. Verify every language/runtime change against migration fixtures and downstream contracts before changing behavior.
4. Exercise the CLI on valid, invalid, malformed and adversarial source files; bound recursion, input size, memory and execution time.
5. Test Studio/editor file open, multi-document edits, diagnostics, save/format, recovery and project navigation.
6. Verify .rpr integrations, C ABI boundaries and managed adapters independently; no implicit cross-language source fusion or unproven native code-generation claims.
7. Build and launch the distributable CLI and Studio on supported Windows/Linux hosts; test installed artifacts and update/rollback paths.
8. Run static analysis, dependency vulnerability review, license audit and a software bill of materials for shipped components.

## Acceptance evidence
Record the commit, language/toolchain version, conformance report, exact test commands, platform, package digest and known unsupported behavior. A parse-only or plan-only stage must not be advertised as a complete compiler, native executable or finished IDE feature.
