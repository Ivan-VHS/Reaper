# Reaper — Competitive Readiness and Release Qualification

**Baseline:** 2026-12-15  
**Purpose:** turn the existing Reaper product system into release evidence and user-visible completion. This is a qualification plan, not a claim that every listed capability is implemented.

## Product boundary

Reaper owns the language, semantic core, compiler toolchain and developer environment. Reaper Studio is the user-facing IDE. CLI, Studio, LSP and DAP must consume the same compiler services. The Python runtime remains the behavioral reference until a native backend proves conformance. The native C17 path and VOLT//15 path retain their documented subset boundaries.

HopeYouRise is the graphics/game-engine family owned by Reaper. Renderer backends are separate adapters; a graphics contract, a CPU reference implementation and an actual hardware-accelerated renderer are distinct maturity levels.

## Release baseline

| Area | Documented baseline | Qualification status |
|---|---|---|
| Language frontend | Lexer, parser, semantic checks and stable diagnostics | Verify the full conformance corpus on clean environments |
| Execution | Python reference runtime, tree-walk and VM options | Verify behavioral agreement and resource limits |
| Native output | Partial C17 lowering and intrinsic-gated VOLT//15 | Do not claim full-language parity |
| Tooling | CLI, REPL, Studio, LSP and DAP surfaces | Prove shared diagnostics and project semantics across clients |
| HopeYouRise | Engine core and graphics contracts are in active development | Renderer capability remains unqualified until backend tests pass |
| Distribution | Windows Studio release path and installer work in progress | Clean install, upgrade and recovery evidence required |

## P0 — Make the core workflow dependable

### 1. One semantic authority
- Route CLI, Studio, LSP and DAP through the same frontend, semantic model, diagnostics registry and project configuration.
- Publish a capability matrix per backend and language construct.
- Add conformance cases for accepted syntax, rejected syntax, type/effect errors, runtime behavior, resource-limit failures and diagnostic source spans.
- Require differential tests between the Python reference runtime and every backend that claims support.
- Keep unsupported constructs explicit; successful parsing must not imply executable support.

**Acceptance evidence:** the repository verification target passes; conformance output identifies backend and supported subset; a saved fixture produces equivalent results in CLI and Studio; unsupported native cases fail with stable diagnostics rather than silently changing semantics.

### 2. Make Studio a dependable first-run product
- Verify the path: open project → create/open .rpr or .ka file → diagnostics → run/check → inspect output → save/reopen.
- Add clear states for missing runtime, invalid project, build failure, debugger unavailable and unsaved changes.
- Keep keyboard navigation, focus, high-DPI behavior and diagnostic severity visible in release tests.
- Provide a reproducible sample project and a one-page first-run guide.

**Acceptance evidence:** a clean-machine smoke test completes the documented workflow without manual Python-path edits or undocumented dependencies.

### 3. Qualify HopeYouRise by capability tier

Keep separate labels for:
1. graphics math and resource contracts;
2. CPU/reference rendering or command validation;
3. platform-window and input integration;
4. GPU device/backend execution;
5. game-ready frame lifecycle and asset pipeline.

For each tier, define ownership, resource lifetime, error behavior, supported formats, limits and test fixtures. Add deterministic scene fixtures, command-stream validation, camera/transform tests, mesh/index bounds, texture descriptor validation and device-loss/error-path tests. A GPU backend is qualified only after real adapter execution and captured output on named hardware/driver combinations.

**Acceptance evidence:** a test report proves each advertised tier independently; documentation never describes a contract or mock backend as hardware rendering.

## P1 — Improve daily developer productivity

- Make project creation, dependency resolution, build, test, run and debug available through one consistent task model.
- Add actionable diagnostics and quick fixes only when they can be validated by re-running semantic checks.
- Pin and verify toolchain inputs; emit build provenance (compiler version, target, options, source revision).
- Add an offline package-cache workflow with integrity checks, deterministic resolution and explicit trust boundaries.
- Document debugger capability differences rather than showing unsupported controls as available.

**Acceptance evidence:** a sample project builds offline from a clean cache; a changed dependency produces a traceable lock/receipt; formatter, linter and refactoring operations preserve source semantics.

## P2 — Expand the ecosystem safely

- Publish versioned SDK contracts for DAK, VentuSample and other consumers; avoid private cross-repository imports.
- Keep host adapters isolated behind capability interfaces.
- Add an external contributor example and API stability policy.
- Track performance baselines for lexer, parser, semantic checks, runtime and native output using repeatable workloads. Report methodology and variance; do not publish a single unqualified speed claim.

## Release gate

- [ ] Documented commands and clean-machine installation pass.
- [ ] Supported-language conformance suite passes.
- [ ] CLI/Studio/LSP diagnostics agree on shared fixtures.
- [ ] Native backend claims match the tested subset.
- [ ] HopeYouRise capability labels match actual backend evidence.
- [ ] Security-sensitive FFI and external package loading remain opt-in and documented.
- [ ] Release archive has checksums, version, source revision and a tested uninstall/upgrade path.
- [ ] Known limitations and supported platforms are listed.

## Metrics to record

Record actual values before setting targets: first-run completion rate, clean-install success rate, conformance pass rate by backend, crash-free sessions, build reproducibility rate, mean diagnostic-to-fix time, renderer test coverage by capability tier and issue recurrence. Do not substitute repository size, number of language adapters or feature-document counts for product quality.
