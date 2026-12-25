# Ecosystem Reaper migration — first-wave status, 2026-12-25

**Overall status: IN PROGRESS / PARTIAL.** This ledger records six staged migration slices. It does not claim that the six repositories, let alone the entire GitHub ecosystem, have been converted.

## Scope

Included repositories discovered through the connected GitHub account:

- `Ivan-VHS/Reaper`
- `Ivan-VHS/DAK`
- `Ivan-VHS/Kaskad`
- `Ivan-VHS/SAM`
- `Ivan-VHS/Kungen`
- `Ivan-VHS/Potreby`

Explicit exclusions — do not inspect for migration work, edit, or include in automated changes:

- `Ivan-VHS/OPlague`
- `Ivan-VHS/Pytyliki`
- `Ivan-VHS/VentuSample`

Where excluded projects are present as nested, vendored, mirrored or generated trees inside another repository, those nested copies are excluded as well.

## First-wave pull requests

| Repository | PR | Reaper source added | Scope |
|---|---:|---|---|
| Kaskad | [#520](https://github.com/Ivan-VHS/Kaskad/pull/520) | `reaper/right_zero_words.rpr`, `reaper/k3_radix_arithmetic.rpr`, `reaper/k3_syntax_dialects.rpr` | Word projection, exact K3 arithmetic, PAD/RAW dialects |
| SAM | [#232](https://github.com/Ivan-VHS/SAM/pull/232) | `policy/reaper_mergegate.rpr`, `policy/linear_resource_owner.rpr` | PR merge eligibility and linear-resource borrow policy |
| Kungen | [#227](https://github.com/Ivan-VHS/Kungen/pull/227) | `training/practice_journal_policy.rpr`, `training/catalog_validation_policy.rpr`, `training/catalog_registry_policy.rpr` | Practice session, 148-candidate and 100-form Renkei catalogue validation |
| DAK | [#924](https://github.com/Ivan-VHS/DAK/pull/924) | `DAK/gaming/reaper_transition_policy.rpr`, `DAK/gaming/reaper_detection_policy.rpr`, `DAK/install_plan_policy.rpr`, `DAK/manifest_policy.rpr` | Gaming lifecycle/detection, install preflight and system manifest policy |
| Potreby | [#27](https://github.com/Ivan-VHS/Potreby/pull/27) | `reaper/combat_simulation_v1.rpr`, `reaper/tools/validate_project_data.rpr`, `reaper/tools/validate_asset_manifests.rpr`, `reaper/tools/install_release_policy.rpr`, `reaper/presentation_contracts.rpr` | Combat, project/asset/installer policies, C# presentation contracts |
| Reaper | [#1212](https://github.com/Ivan-VHS/Reaper/pull/1212) | `migration/pure_algorithms/arithmetic_sequences.rpr` | Pure arithmetic and sequence operations |

Each PR is a draft and includes Reaper-level source fixtures plus a migration receipt. A dedicated `.github/workflows/reaper-migration-fixtures.yml` workflow was added in each branch to install the public Reaper Python reference runtime, run `--check`, execute the fixtures and assert their PASS markers. The Reaper repository workflow runs two arithmetic fixture files, including the remaining compute/scale/amplify/expand/exponentiate/convolution functions. No old source file was deleted, renamed or replaced in this wave.

## Source inventory

The complete source-like inventory is stored at `.migration/inventory/reaper-source-conversion-inventory.v1.json` (3,627 paths across the six in-scope repositories). The recursive Git trees were not truncated.

| Repository | Source-like paths |
|---|---:|
| Reaper | 1,409 |
| DAK | 1,777 |
| Kaskad | 190 |
| SAM | 157 |
| Kungen | 54 |
| Potreby | 40 |
| **Total** | **3,627** |

The inventory deliberately includes candidates such as tests, shell/build helpers, HTML/CSS and possible generated/vendor sources. It is not a claim that all are first-party executable modules; they require classification before a conversion decision. It records 19 original source paths with partial Reaper ports added (including `csharp/Contracts.cs`), none switched to production. The nested DAK trees for OPlague, Pytyliki and VentuSample account for 393 source-like paths and were excluded from both migration work and the in-scope inventory.

## Verification state

- Reaper fixtures have been authored but have **not** been executed by the Reaper runtime in this migration run.
- No cross-language differential suite has been completed.
- No production caller has been switched to any of the new modules.
- No legacy-language file has been retired.
- All six PRs remain drafts; none is merged.
- A repository's existing CI check is not evidence that the new Reaper fixture ran unless the job explicitly invokes that fixture with the Reaper runner.

Observed unrelated or baseline CI blockers at the time of this receipt:

- **Kaskad:** Windows/Python test job failed because of missing package exports (`K3BatchError`, `evaluate_k3_operation`), missing `pytest`, and a Windows path-case comparison. The log reported 140 tests, with 1 failure and 3 import errors.
- **SAM:** Windows launch job failed during checkout with `fatal: mismatched algorithms: client sha1; server sha256`; the Python test step did not start.
- **Kungen:** Windows launch job failed during checkout because the merge ref could not be fetched; tests did not start.
- **DAK:** Windows launch checks ran and failed because installed `dak-lco` and `dak-digital-necropolis` entry points could not import module `dak`. This is an existing packaging/entry-point issue, not a Reaper fixture result.
- **Potreby:** native `build-and-test` job was pending when checked; it does not establish Reaper test execution.
- **Reaper:** relevant checks were pending or skipped; no conclusive execution of the new arithmetic fixture was observed.

## Conversion rules for the remaining waves

1. Translate first-party executable logic into idiomatic `.rpr`; do not merely rename extensions.
2. Preserve declarative data and schemas (JSON/YAML/TOML), lockfiles, package metadata, license texts, documentation, mathematical notation, proofs, source datasets, images/audio/video, and non-executable design assets.
3. Preserve third-party/vendor code and all explicitly excluded OPlague, Pytyliki and VentuSample content.
4. Keep host/native boundaries where Reaper does not yet provide an equivalent qualified capability: filesystem durability, process creation, OS/driver/device access, GUI and platform ABIs, network transports, cryptographic providers and bootstrap/runtime operations.
5. For each port, add tests and a receipt describing behavior, known semantic gaps, runner result, and a concrete retirement gate.
6. Do not remove the old implementation or change the production caller until the Reaper fixture runs in CI, differential cases pass, public API compatibility is decided, and clean-host build/runtime evidence proves the replacement.
7. Reaper's own Python interpreter/compiler/bootstrap is not retired by a source-level port. Self-hosted compiler/runtime capability and a verified bootstrap path are prerequisites for that later migration.

## Remaining work

The six PRs cover one bounded slice each, not every Python/C/C++/Go/Rust/C#/Swift/Java/Kotlin/JavaScript/TypeScript/shell source file. The next work must continue by repository and subsystem: inventory first-party executable files, classify host adapters vs pure logic vs platform-native code, port coherent modules with tests, wire the Reaper implementation into real callers, then retire legacy code only after the gates above are met.
