# Free Toolchain and Product Quality Standard — 2027

**Baseline date:** 2027-01-01  
**Scope:** Ivan-VHS engineering portfolio  
**Policy:** Prefer free/open-source tools, reproducible builds, explicit licenses and product-specific stacks. This document is a selection baseline, not a claim that every project has already passed every gate.

## 1. Verified toolchain baseline

| Area | Preferred baseline | Production guidance |
|---|---|---|
| C and C++ | LLVM/Clang 23.1.8, GCC, MSVC/clang-cl where Windows support is required | Preserve each product's declared C/C++ language standard. |
| Build | CMake 4.5.2, Ninja, CTest, CMake presets | Configure from a clean checkout; keep build output outside source trees. |
| Rust | Rust 1.101.0 stable, rustup, Cargo | Stable toolchain for shipping; no nightly dependency without a written exception. |
| Python | Python 3.15.3, uv | Keep the minimum supported runtime explicit; test the current stable runtime separately. |
| .NET | .NET 10 LTS (10.0.16) and .NET 11 STS (11.0.1) | Prefer .NET 10 for long-lived production targets; test .NET 11 as a forward-compatibility lane when appropriate. |
| JavaScript / TypeScript | Node.js 26 LTS (26.13.1), TypeScript, pnpm | Use the Active LTS line for shipped web tooling; avoid alpha/current-only runtime dependencies. |

Upstream release and support references:
- [LLVM 23.1.8](https://github.com/llvm/llvm-project/releases/tag/llvmorg-23.1.8)
- [CMake downloads](https://cmake.org/download/)
- [Rust 1.101.0](https://blog.rust-lang.org/2026/12/24/Rust-1.101.0/)
- [Python 3.15.3](https://www.python.org/downloads/release/python-3153/)
- [.NET support policy](https://dotnet.microsoft.com/en-us/platform/support/policy)
- [Node.js release schedule](https://nodejs.org/en/about/previous-releases)

Versions are snapshots as of the baseline date. Refresh patch versions before release; do not automatically upgrade major versions across every repository.

## 2. Free quality tools by language

### C and C++
- Formatting and static analysis: clang-format, clang-tidy, Cppcheck.
- Build and tests: CMake, Ninja, CTest.
- Runtime diagnostics: AddressSanitizer, UndefinedBehaviorSanitizer, ThreadSanitizer where supported, Valgrind on compatible hosts.
- Fuzzing: libFuzzer or AFL++ for parsers, archive readers, binary formats and untrusted inputs.
- Native debugging and inspection: GDB, LLDB, llvm-objdump, llvm-readobj.

### Rust
- Required hygiene: rustfmt and Clippy.
- Tests and coverage: Cargo test, cargo-nextest, cargo-llvm-cov.
- Dependency/supply-chain review: cargo-audit and cargo-deny.
- Mutation testing: cargo-mutants for critical pure logic where runtime cost is justified.

### Python
- Environments and lock: uv with a checked-in lockfile where dependency resolution is used.
- Style and static checks: Ruff plus Pyright or mypy.
- Tests: pytest and Hypothesis; coverage.py for coverage evidence.
- Security: pip-audit and Bandit.
- Packaging: build and validate wheels/sdists; test installed artifacts, not only source-tree imports.

### C# / .NET
- Formatting and analyzers: dotnet format and SDK analyzers.
- Tests: xUnit or NUnit, with Coverlet where coverage is useful.
- Dependency review: dotnet list package --vulnerable and locked restore.
- Validate both the selected production target and a supported compatibility target.

### TypeScript / browser applications
- Runtime and package management: Node.js Active LTS and pnpm.
- Static checks: TypeScript strict mode, ESLint, Prettier.
- Tests: Vitest for units and Playwright for real browser flows.
- Supply-chain review: pnpm audit; lockfile required.

## 3. Cross-project delivery tools

Use only where the product needs them:
- GitHub Actions for CI, release automation and matrix testing.
- CodeQL, OpenSSF Scorecard, Dependabot or Renovate for code and dependency risk.
- OSV-Scanner, Trivy, Syft and Grype for vulnerability and SBOM workflows.
- SPDX SBOMs, SHA-256 manifests, signed release metadata and provenance attestations.
- QEMU and GDB for OS/runtime bring-up; RenderDoc and Tracy for graphics/performance analysis; FFmpeg/FFprobe for media pipelines.
- Markdownlint, Vale and lychee for documentation consistency and link validation.

Pin third-party GitHub Actions to full commit SHAs in security-sensitive release workflows. Review action permissions; default to read-only tokens and scope write access to the job that needs it.

## 4. Portfolio rules

1. Product-specific AGENTS.md, architecture contracts, ABI/format compatibility, safety boundaries and licenses override this baseline.
2. Do not add a language or dependency merely because it is fashionable. Prefer one owner for each capability and a narrow adapter at the boundary.
3. Do not require online accounts, paid APIs, hosted inference, or commercial licenses for a local product's baseline path.
4. Optional external providers must be capability-detected, explicitly configured and fail closed. Their absence must not break the core product.
5. Do not claim a feature is implemented because a manifest, mockup, plan or workflow exists.
6. A release candidate must build from a fresh checkout, pass product tests, launch or execute its actual entry point, and package a verifiable artifact.
7. Preserve dependency licenses and notices. Reject a dependency whose license or redistribution terms are incompatible with the product.
8. Record known limitations rather than hiding skipped tests or unsupported hosts.

## 5. Definition of done

A product release is ready only when all applicable gates have evidence:

- **Source:** reviewed diff, no accidental generated/vendor changes, no secrets, stable public contracts.
- **Build:** clean configure and build on each claimed target OS/architecture.
- **Verification:** unit, contract, integration, property/fuzz and regression tests appropriate to the subsystem.
- **Application:** actual executable or desktop application starts; one representative end-to-end task is completed.
- **Security:** dependency audit, static analysis, safe defaults, least-privilege execution and bounded untrusted-input handling.
- **Distribution:** install, launch, update and uninstall paths tested; archive paths validated; checksums and license notices included.
- **Reproducibility:** dependency locks and build instructions; deterministic artifacts where the platform permits.
- **Evidence:** exact commit, toolchain versions, workflow result, artifact digest and known limitations recorded.

A green documentation workflow is not a substitute for a green native build, and a green unit suite is not a substitute for testing the shipped application.
