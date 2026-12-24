# Known issues and evidence ledger

**Baseline repository version:** 0.2.0  
**Release state:** pre-GA; no 1.0.0 release is asserted by this file.

| Area | Status | Current boundary / missing evidence |
|---|---|---|
| Reaper release lifecycle .rpr policy | PARTIAL | Policy and executable fixtures are added; runtime/CI qualification must pass on the resulting commit before promotion to IMPLEMENTED. |
| Release stage gates and SemVer policy | PARTIAL | Contract logic is present; real CI evidence must be passed into admission for every stage. A passing unit fixture does not qualify a release. |
| Python reference runtime | PARTIAL | Behavioral reference for the supported language slice; full feature/runtime parity is not claimed. |
| C17 frontend golden runner | PARTIAL | tests/golden_runner.c is integrated with CMake. It tests the native frontend expression-parser scope and is not the old stand-alone grammar_pratt.c runner. |
| Shared diagnostics across CLI, runner and LSP | UNVERIFIED | No shared diagnostics.h file was confirmed in the current repository paths during this integration. |
| MIR/SSA and native lowering | PARTIAL | Typed IR, CFG and native lowering cover bounded subsets; general backend/SSA parity is not established. |
| C-FFI/DABI64 | PARTIAL | ABI modules and explicit contracts exist; complete cross-target ABI qualification is not established. |
| ASan/UBSan | PARTIAL | The new CI target qualifies the selected native frontend/backend/FFI targets only; it is not a whole-repository memory-safety proof. |
| Pytyliki/Kaskad/DAK/VentuSample end-to-end smoke | UNVERIFIED | Contract identifiers are registered; peer-repository runs and hardware/audio adapter evidence are still required. |
| Reproducible builds | PARTIAL | IVHS package ZIP ordering/timestamps and manifest epoch are deterministic; all desktop binaries/installers and independent rebuild hash equality are not yet proven. |
| SBOM | PARTIAL | CycloneDX generation is wired in the release workflow; the resulting artifact must be inspected for the exact tag/commit. |
| SHA-256 sums | PARTIAL | Workflow generates checksums; verify the uploaded release set contains every intended artifact. |
| Publisher code signatures | UNVERIFIED | Provenance attestations are not code signatures. Authenticode, Apple signing/notarization and publisher-key custody are not qualified here. |
| GA / 1.0.0 | UNVERIFIED | The RC cycle, full target matrix, signed binaries, migration notes and all GA release gates have not been demonstrated. |
| LTS backport branches | UNVERIFIED | Policy and validation record exist; supported branch creation and automated backport workflow are not yet demonstrated. |
| Crash intake | PARTIAL | Policy accepts only consented, local, redacted reproducer records; no remote telemetry or automatic crash collection is implemented by this contract. |

## Promotion rule

Promote a row to IMPLEMENTED only after the exact commit, command, target and test output are recorded. A contract, documentation page, workflow definition or green unit fixture alone is not evidence for an external system or an untested target.
