# Reaper ecosystem migration — phase 1 status

Date: 2026-12-23
Target: Reaper
Branch: `reaper-migration/phase1-algorithms-2026-12-23`

## Safety invariant

Python originals are retained. No source deletion, rename, or replacement is performed in this phase. A legacy source may be retired only after differential tests, public API compatibility checks, and host-integration tests demonstrate parity.

## Phase 1 — pure algorithm slices added

| Repository | Reaper module | Scope | Parity status |
|---|---|---|---|
| Ivan-VHS/Pytyliki | `automation/reaper/sysmon_pulse_core.rpr` | CPU delta and memory accounting | Partial pure core; /proc reader, IRQ parser and CLI remain host work |
| Ivan-VHS/Reaper | `migration/pure_algorithms/arithmetic_core.rpr` | Vector sum, dot, scale and mean | Partial arithmetic slice; not a replacement for all runtime arithmetic |
| Ivan-VHS/OPlague | `automation/reaper/microbudget_core.rpr` | Scenario allocation and budget totals | Calculation core only; Tk UI and export adapter remain |
| Ivan-VHS/VentuSample | `automation/reaper/pack_metrics_v1_core.rpr` | Metric distance and signed component differences | Partial; v1 manifest validation, canonical SHA-256 report and full comparison schema remain |
| Ivan-VHS/DAK | `DAK/storage/image_layout_core.rpr` | Bounded dry-run partition alignment and placement | Partial; output schema, exact identifier validation and layout revalidation need differential tests |
| Ivan-VHS/Kaskad | `platform/reaper/k3_radix_arithmetic.rpr` | Radix-1000 divisibility, residue, congruence and distance | Partial; zero-valuation representation and exact integer semantics need differential tests |
| Ivan-VHS/SAM | `neuro/reaper/stdlib/editorial_decisions_core.rpr` | Editorial decision validation and exact duplicate removal | Partial; Python case-fold identity normalization still needs parity work |
| Ivan-VHS/Kungen | `training/practice_summary.rpr` | Session and focus aggregation | Summary core only; JSONL persistence, permissions, symlink and size guards remain |

## Verification status

The added `.rpr` files include executable in-language assertions. The repository connector can write and read Git objects, but it does not provide a Reaper runtime execution session; therefore these assertions have **not** been executed here. No claim of full functional parity is made.

Before retiring any Python implementation, the corresponding project CI must:
1. Execute the new `.rpr` module with the target Reaper runtime.
2. Run the original Python test vectors and equivalent Reaper test vectors.
3. Compare normalized outputs and error outcomes, including invalid and boundary inputs.
4. Exercise host adapters (filesystem, /proc, JSON, hashing, CLI, locking, etc.) separately.
5. Record parity evidence and only then consider deleting an original implementation.

## Phase 2 — system contracts

Next migrate pure policy contracts first, then provide explicit host adapters for capabilities that cannot be expressed as pure Reaper code: resource lifetime/locking, filesystem atomicity and permissions, process execution, network transports, SQL transactions, installer operations, telemetry collection and hardware APIs.

## Phase 3 — tools and developer workflow

Port deterministic repository tools and validators to Reaper, followed by command-line wrappers and CI integrations. UI code, platform-native bridges, generated fixtures, test harnesses, and third-party/vendor sources require separate ownership and runtime review; they are not syntax-only migrations.

## Repository-wide counts

The current Git trees contain Python files used across application logic, tests, tooling, UI and host adapters. File-extension counts are inventory signals, not migration targets. Each source must be classified by responsibility and ownership before conversion.
