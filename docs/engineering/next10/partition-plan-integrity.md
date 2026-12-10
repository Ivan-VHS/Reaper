# NEXT-10: Partition-plan integrity

**Repository:** Ivan-VHS/Reaper  
**Primary workstream:** Language Engineering  
**Primary language:** Reaper; C17 is the repository-required native implementation anchor  
**Status:** implementation and boundary tests added; CI/build evidence pending

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inspect partition planning API, public struct, callers and CTest registration | Confirm the plan is caller-visible and the existing native division test is registered | Preserve the existing C17 API and valid partition layout | High | Verified |
| 2 | Validate the public plan's quotient/remainder invariants | base_count and remainder_count must match item_count / partition_count and % | Reject stale or forged plans before division-derived arithmetic | High | In progress |
| 3 | Guard offset arithmetic and end bounds | Check multiplication/addition bounds and require the final range to fit item_count | Keep valid large size_t plans supported | High | In progress |
| 4 | Preserve outputs on invalid plans | Regression tests use sentinel outputs and confirm they remain unchanged | Avoid partial writes on every error branch | High | In progress |
| 5 | Test corrupt quotient/remainder combinations | Corrupt base count, oversized remainder count and overflow-shaped values are rejected | Ensure no undefined or wrapped arithmetic | High | In progress |
| 6 | Test maximum-size valid plans | A SIZE_MAX workload partitions and returns a bounded final range | Validate boundary arithmetic on both 32-bit and 64-bit size_t targets | Medium | Predicted |
| 7 | Build the isolated C17 division test | reaper-division-tests builds under the repository's strict warning flags | Existing toolchain issues remain distinguishable from this module | Medium | Predicted |
| 8 | Run focused CTest and broader native checks | native-division and relevant native test groups pass | Repair only failures attributable to this change | Medium | Predicted |
| 9 | Verify compatibility and document the contract | No struct layout, ABI, valid range ordering or public signature changes | Keep validation cost bounded by constant-time checks | High | Predicted |
| 10 | Reforecast broader source-level numeric utilities | Identify the next checked arithmetic/bit primitive slice from compiler/runtime evidence | Do not advertise intrinsic metadata as executable without a wired runtime path | Medium | Predicted |

## Known / Inferred / Unknown

- **Known:** ReaperPartitionPlan is a public mutable C struct; reaper_partition_plan_range previously validated only partition count and index before multiplying; the native C17 division test is already registered in CMake.
- **Inferred:** A caller can accidentally or deliberately pass a corrupted/stale plan to the range function.
- **Unknown:** Current CI/compiler matrix results for this branch; no local native build was executed for this task.
