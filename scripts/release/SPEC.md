# Reaper Release Lifecycle v1

**Status:** release-policy contract; pre-GA  
**Canonical policy:** release/release_lifecycle.rpr  
**Executable policy tests:** release/release_lifecycle_tests.rpr  
**Version model:** SemVer 2.0.0; policy functions use [major, minor, patch].

## 1. Authority and ownership

The release state machine and admission rules live in Reaper source. CI, CMake, Python packaging and GitHub Actions are host adapters: they produce evidence, invoke the Reaper policy, and publish artifacts. They must not silently redefine release policy.

The existing language implementation remains the source of truth:
- Python is the reference runtime.
- The C17 frontend and native backend are independently qualified subsets.
- The native golden runner is tests/golden_runner.c, wired through CMake as reaper-frontend-golden-tests.
- The release controller does not invent a parallel parser, IR, ABI or diagnostics implementation.

Hardware-facing and ecosystem integrations stay behind versioned contracts. Reaper owns language and compiler policy; Pytyliki owns its native CPU/DSP host services; Kaskad owns cascade calculation; DAK owns OS/shell and rollback; VentuSample owns audio and JSFX implementation.

## 2. Stage transitions and release gates

A gate is accepted only in this shape:

~~~rpr
[gate_id, "PASS", evidence_reference]
~~~

A missing gate, unknown gate, duplicate gate, non-PASS result or empty evidence reference blocks admission. SKIP and UNVERIFIED are never equivalent to PASS.

| Stage | Version line | Required gates |
|---|---|---|
| Alpha | 0.x.y | frontend_green, shared_diagnostics, warnings_clean |
| Beta | 0.x.y | MIR/SSA lowering, DABI64/C-FFI contract, sanitizers, target matrix and smoke contracts for Pytyliki, Kaskad, DAK and VentuSample |
| RC | 1.0.0-rc.N | Stdlib v1, CLI smoke, LSP smoke, zero open P0/P1, reproducible artifacts |
| GA | 1.0.0 | passed RC cycle, synchronized documentation, signed binaries, SBOM, SHA-256 sums and migration notes |
| LTS/Patch | 1.x.y | existing v1 tag, maintained backport branches and a regression case for every patch |

The stage validator receives the numeric version as [major, minor, patch]; prerelease/build metadata remains in the tag and manifest. Alpha/Beta require major 0. RC/GA are reserved for 1.0.0. LTS requires major 1 or later.

RC, GA and LTS admission additionally require zero open P0 and P1 incidents. The release policy is deliberately fail-closed.

## 3. Build → verify → package

Every PR and release qualification runs the repository's existing verification entry point, make verify-all, and the Reaper release-policy fixture. The native qualification adds strict C17 compilation and the native frontend golden tests. The sanitizer qualification uses AddressSanitizer and UndefinedBehaviorSanitizer on the explicitly selected native targets.

The repository checks remain cumulative:
- reference runtime, VM, semantic and conformance tests;
- native CMake build and CTest;
- LSP/DAP and Studio protocol tests;
- executable .rpr examples and package/wheel smoke checks;
- release policy and packaging tests.

A successful gate must identify the commit, command, target and produced report or artifact. A green test from another commit is not evidence for the current release.

### Determinism

- Set SOURCE_DATE_EPOCH to the source commit timestamp in release CI.
- Sort artifact and package paths before serialization.
- Use canonical JSON and fixed ZIP member timestamps where supported.
- Generate SHA-256 checksums from the final artifact set.
- Do not update golden expectations as a side effect of CI.
- Golden changes require a reviewed rationale, regression evidence and a CHANGELOG.md entry.

The existing IVHS package writer fixes ZIP member timestamps and sorts input paths. A deterministic manifest timestamp is derived from SOURCE_DATE_EPOCH. This alone does not prove bit-for-bit reproducibility of every compiler, desktop binary or installer; see KNOWN_ISSUES.md.

## 4. SemVer and compatibility

| Change | Required bump |
|---|---|
| Language syntax/semantics, ABI/DABI64, exit-code or JSON-diagnostic schema break | MAJOR |
| Backward-compatible module, API or opt-in flag | MINOR |
| Compatible bug fix with a .rpr regression test | PATCH |

A breaking change resets MINOR and PATCH to zero. A feature resets PATCH to zero. Patch releases keep MAJOR and MINOR unchanged.

Deprecation evidence is [introduced_version, warning_version, removal_version]. At least one later MINOR or MAJOR release must carry the warning before removal. A patch-only warning interval is insufficient.

## 5. Incident, hotfix and LTS operations

Compiler ICEs, ABI regressions and false-positive RPR-* diagnostics enter hotfix triage. The fix must be minimal, have an executable .rpr reproducer, preserve diagnostic/source-span behavior, and pass the same regression suite as the normal branch.

An LTS backport record contains:

~~~rpr
[incident_id, source_version, target_lts_version,
 regression_case_reference, ci_passed, backport_commit_sha]
~~~

The target branch must be version 1 or later, CI must pass, and the regression reference and commit must be recorded.

Crash intake is local-only and explicit. Its policy record requires user consent, local storage, redaction of secrets and a reproducer reference. This release contract does not authorize hidden telemetry, automatic upload or background collection.

## 6. Integration contracts

Beta qualification requires separate, evidence-backed smoke tests:
- Pytyliki: .ptl plus CPU/DSP host contracts.
- Kaskad: cascade-computation smoke through the versioned interface.
- DAK: shell admission and rollback.
- VentuSample: .rpr adapter and JSFX/package smoke.

The registry in release_lifecycle.rpr names the contracts; it is not proof that peer repositories or hardware adapters passed. Evidence must point to the actual tested commit and run.

## 7. Commands

From the repository root:

~~~sh
python -m reaper --check release/release_lifecycle.rpr
python -m reaper release/release_lifecycle_tests.rpr
make verify-all
~~~

The lifecycle fixture should print REAPER_RELEASE_LIFECYCLE_V1:PASS and exit zero. Use the full verification report under build/verify-all/REPORT.md as evidence for that commit.

## 8. Release artifact set

A GA release requires:
- Reaper CLI/runtime and supported desktop packages;
- tests/golden_runner.c-backed native frontend test result for the declared scope;
- public headers and the exact supported ABI/DABI64 contract;
- SPEC.md, GRAMMAR.md, MIGRATION.md, KNOWN_ISSUES.md;
- CycloneDX SBOM, SHA256SUMS.txt and release manifest;
- publisher signatures on binaries, separate from provenance attestations.

A GitHub build-provenance attestation is not a substitute for Authenticode, Apple code signing/notarization or an equivalent publisher signature. A draft release is not GA.

## 9. Status vocabulary

IMPLEMENTED: executable behavior exists and the declared scope has passed current-run verification.  
PARTIAL: only a bounded scope is implemented or parity/coverage is incomplete.  
UNVERIFIED: no current-run evidence supports the claim.

The authoritative component-by-component ledger is KNOWN_ISSUES.md.
