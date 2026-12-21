# Foreign-source file migration v1

**Status:** active, evidence-gated migration  
**Coordinator:** Reaper  
**Native implementation owner:** Pytyliki  
**Scope:** executable first-party source files across the Ivan-VHS repository fleet

## 1. Objective

Move product behavior into the appropriate internal language without erasing domain languages, changing public file contracts, or pretending that a partial compiler can replace a production toolchain.

Classify a file by what it does, not just by its extension. A Python file may be a business rule, a host adapter, a release tool or a test harness; those have different migration targets. A C file may be a domain-owned DSP kernel, a boot path or a compiler bootstrap. Do not apply a mass extension rewrite.

## 2. Destination rules

| Responsibility | Canonical destination | Preserve |
|---|---|---|
| Application behavior, policy, workflows, validation and cross-project orchestration | Reaper `.rpr` (and its `.ka` source profile) | Thin host adapters, file/network/database boundaries, compiler bootstrap and runtime compatibility until parity is proven |
| Kernel, processor, memory, ABI, bounded native host operations and target-specific mechanisms | Pytyliki and its owned native source profiles | C11 bootstrap, assembly, linker scripts and target-specific code until the Pytyliki compiler can produce and verify the same target artifacts |
| Windows device and driver evidence inspection | OPL `.opl` and OPLAG `.oplag` in OPlague | Keep OPL and OPLAG as separate grammars; keep privileged or mutating operations outside declarative inspection languages |
| Audio-domain scripting and production graphs | VENTU `.vnt` and VAS `.vas` in VentuSample | Keep C++20/C11 DSP until Pytyliki has equivalent numeric, buffer, timing and performance evidence |
| Mathematical and symbolic research | Kaskad's owned K3 notation, definitions and proof records | Preserve the original notation, exact reference calculations and proof provenance; use Reaper for workflows and Pytyliki for bounded native computation |
| Durable decision and context records | Reaper source-level contracts plus the owning archive/storage model | Do not invent a new executable language for Ynifed or rewrite stored snapshots without a versioned migration |

## 3. Repository routing

| Repository | Convert toward | Do not mechanically replace |
|---|---|---|
| Reaper | Move pure application calculations and product rules from Python/JavaScript into Reaper modules; use Pytyliki for genuinely native primitives | The Python reference runtime, C17 compiler/runtime, build scripts and host tooling remain until self-hosting and backend parity are independently qualified |
| Pytyliki | Put native processor, memory, ABI and bounded host semantics in its owned language surfaces; put higher-level product policy in Reaper | C11 is still the working native implementation and bootstrap; the current partial language surfaces are not proof of a complete self-hosted Pytyliki compiler |
| DAK | Reaper for application/service policy; Pytyliki for boot, kernel, memory, processor, device and driver mechanisms | C/assembly boot code, native service APIs, browser/mobile shells and host Qt surfaces until target/runtime coverage exists |
| OPlague | Reaper for admission policy and workflow; OPL/OPLAG for their respective read-only inspection semantics; Pytyliki for bounded native mechanisms | Rust/Python host and device adapters until their OS-facing contracts and safety boundaries are implemented and tested in the internal toolchain |
| VentuSample | Reaper for project, preset and orchestration behavior; VENTU/VAS for audio-domain source; Pytyliki for generic native primitives | Existing C++20/C11 DSP and host UI until sample-accurate output, buffers, timing, determinism and performance reach parity |
| Kaskad | Reaper for application workflow and research-record contracts; Pytyliki for bounded exact-computation primitives where appropriate | K3 definitions, mathematical notation, proofs, experiments and publication sources |
| MEMENTO | Reaper for deterministic RIFT projections, lifecycle rules and workflow policy; Pytyliki for generic native mechanisms when needed | Native C11 RIFT API and Qt host; serialized RIFT/Capsule data is a versioned interface, not a source-language target |
| SAM | Reaper as the canonical merge-policy contract; Pytyliki for bounded native algorithms | GitHub/Bash network adapter, Go/Rust/TypeScript queue/graph hosts and SQL persistence until Reaper and Pytyliki adapters provide equivalent side-effect, concurrency and transaction behavior; Malbolge remains a non-executed sentinel |
| Ynifed | Reaper for source-level decision workflows and policy | Durable snapshots, provenance records and the documented Python host-I/O adapter until a verified internal-language storage boundary exists; Ynifed is not a separate language runtime |
| Kungen | Reaper only for genuine executable workflow logic; Pytyliki only for an actual native requirement | Markdown methodology, editorial content, SVG identity assets and the Python offline-book builder until Reaper has equivalent local file, archive and site-generation services |

This routing supplements the [VHS Language Work Router](LANGUAGE_WORK_ROUTER_V1.md) and [VHS Language Fabric](LANGUAGE_FABRIC_V1.md). It does not override a repository's ownership profile or local engineering agreement.

## 4. Formats that must remain formats

These are contracts or toolchain inputs, not general-purpose source files to rename:

- GitHub Actions workflows remain `.yml/.yaml` because GitHub's workflow runner consumes that format.
- JSON and JSON Schema remain serialized data and interface contracts; Reaper/Pytyliki may own validators, generators and adapters.
- SQL remains a database schema/query interface until a verified Reaper database adapter or compiler can preserve transaction, constraint and migration semantics.
- HTML, CSS, SVG and Markdown remain web, visual, asset and documentation formats; internal tools may generate or validate them.
- CMake, package manifests, linker scripts, assembly, shell entry points and compiler configuration remain where required by the actual build and host toolchains.
- Tests, fixtures, snapshots, examples, vendored code and archival sentinels are not production product logic. Retain their provenance and purpose.

## 5. Migration acceptance gates

A foreign implementation is not retired merely because a new internal-language file parses.

1. **Ownership:** identify the authoritative implementation and every caller, consumer, build step and public interface.
2. **Semantic port:** implement the behavior in the target internal language, with explicit types, effects, limits and error contracts.
3. **Differential evidence:** compare old and new behavior across positive, negative, malformed, boundary, numeric-precision and deterministic-replay cases.
4. **Runtime evidence:** execute on every claimed host/target; verify resource limits, source diagnostics, capability restrictions, ABI and concurrency guarantees.
5. **Integration:** update packaging, test discovery, generated artifacts, CI and downstream callers; verify the internal-language module is present in release packages.
6. **Retirement:** remove or demote the old implementation only after parity is green and all external consumers have moved. Keep a versioned compatibility adapter where required.

Unknown foreign modules remain inspect-only. A new adapter must fail closed when its frontend, semantic contract, backend, capability declaration or conformance evidence is missing. Do not report a migration as complete while the replacement still delegates the actual product algorithm to the old-language implementation.

## 6. First migration slice

The first focused port is `reaper/apps/latency_probe.py` → `reaper/apps/latency_probe.rpr`.

The Reaper module now owns sorting and nearest-rank p50/p95/p99 selection. Python remains a bounded input-validation and runtime-host adapter. The package includes the `.rpr` module. A separate C17 nearest-rank primitive provides a reusable native implementation and boundary/overflow tests; it does not replace the Reaper application semantics.

**Status:** implementation submitted for CI and review in [PR #863](https://github.com/Ivan-VHS/Reaper/pull/863). No legacy file or other repository is declared retired by this first slice.
