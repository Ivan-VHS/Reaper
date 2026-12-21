# Reaper repository adoption standard

**Scope:** Reaper and all nine peer repositories in the Ivan-VHS engineering portfolio.
**Rule:** Reaper is the shared language, contract and planning toolchain; each specialist repository remains authoritative for its own domain runtime and implementation.

## Canonical language contract

- Reaper owns its grammar, keyword semantics, reference runtime, compiler and diagnostics.
- The executable flow operator in the current reference language is `::`. Integrations must not silently substitute an unimplemented pipeline spelling.
- МОСТ is an exact lexical alias profile. An alias normalizes to the same canonical token; no stemming, synonym guessing or parallel semantics are allowed.
- The frontend pipeline is source → tokens → AST → checks → canonical IR → supported execution backend. Source provenance must survive every transformation.
- Source offsets are half-open UTF-8 byte ranges. Line/column coordinates are 1-based and count Unicode code points. The source name is carried by the Python token/IR path; lower-level C callers pair byte ranges with their compilation-unit source identity.
- `ok/err`, exhaustive `match`, structural typing, ownership/effect checking, general async execution and general machine-code generation must be labelled by their actual feature status. A catalogue entry or reserved token is not an implementation.

## Repository roles and ownership

| Repository | Reaper role | Boundary that must remain explicit |
|---|---|---|
| **Reaper** | Authoritative language, Python reference runtime, Studio/LSP/DAP, canonical IR and limited native C17 expression/AOT slices | Native C17 coverage is partial; Python remains authoritative outside proven subsets |
| **Pytyliki** | Reciprocal PytyRe contracts, processor-profile validation, bounded measurement plans and explicit native ABI compatibility | C11 processor inspection and native mechanisms stay in Pytyliki; no clock, voltage, affinity or register tuning |
| **OPlague** | Read-only device/package evidence validation, exact hardware-ID comparison and inspection planning | No driver install/remove/load, firmware writes, payload execution or inferred safety verdict |
| **VentuSample** | Deterministic session/timebase, PCM pack and analysis-contract validation; chop planning | Audio rendering, DSP, sample files, capture and playback remain in VentuSample; Reaper is not in real-time audio paths |
| **Duck platform (repository DAK)** | Boot/service/capability/update policy validation and read-only hardware evidence contracts | Kernel, package, driver, device and syscall execution require Duck-owned host services; no inherited privilege |
| **Kaskad** | Exact finite radix-1000 arithmetic, research-claim and experiment-record validation, strict proof-result admission | Reaper calculations do not prove conjectures; source definitions and mathematical truth remain Kaskad-owned |
| **Ynifed** | Decision-record, YNI graph, Reaper-owned Nexus plan and YNQ record-shape validation | Ynifed keeps its archive, YNI/YNQ language implementations and proof engine; Reaper does not replace their storage |
| **MEMENTO** | RIFT record/workspace validation, lifecycle gates, explicit-time projections and stale-restore checks | Local persistence, Capsule snapshots, recovery and notification delivery remain MEMENTO/host responsibilities |
| **SAM** | Repository fleet manifest, CI/review gates, dependency ordering and plan-only auto-merge request policy | SAM owns provider-facing automation; Reaper never writes GitHub, fabricates reviews, bypasses rules or merges PRs |
| **KUNGEN** | Technique/catalogue metadata, practice-record validation, source attribution and safeguarding gates | KUNGEN owns the learning content; metadata validation is not qualification or instruction for unsupervised contact practice |

## Reaper ecosystem federation

The nine adapters are defined in `ecosystem/*.rpr` and indexed by `ecosystem/repository_federation.v2.json`. Each peer currently has five Reaper reference-runtime systems, for a total of 45. The cross-repository entry point is `backend/repository_federation.v2.rpr`; the positive/negative runtime fixture is `examples/ecosystem_federation_smoke.rpr`.

The count is a current integration tranche, not a ceiling. Each adapter can grow to 86 systems through additive, versioned APIs and fixtures. New systems must remain domain-owned, tested and bounded; adding registry rows alone does not establish implementation.

## Integration requirements

1. Keep source parsing and policy evaluation deterministic and bounded. Define input, token, nesting, instruction, output and timeout limits at the boundary.
2. Keep I/O and host effects outside pure Reaper expressions unless a separately reviewed capability contract explicitly authorizes them.
3. Prefer a process boundary for CLI/Studio integration. Use a fixed argument vector, `shell=False`, explicit working directory, bounded timeout and bounded captured output.
4. Use the C ABI only when its version is checked and the operator selects the exact library path. Do not search `PATH`, the current directory or implicit plugin locations.
5. Validate source files with Reaper's own checker. Do not reimplement the grammar in each specialist application.
6. Keep domain engines native to their repositories: processor inspection in Pytyliki, read-only package/device evidence in OPlague, offline DSP/audio generation in VentuSample, platform execution in Duck, exact K3/research records in Kaskad, archive/proof engines in Ynifed, RIFT persistence in MEMENTO, GitHub operations in SAM, and learning content in KUNGEN.
7. Test both success and failure paths: invalid source, unsupported syntax, overflow, resource limits, missing runtime, ABI mismatch, invalid path and timeout.
8. Pin cross-repository source dependencies to immutable commit SHAs in CI and manifests. Update those pins deliberately with a reviewed change.
9. Report capabilities as implemented, partial, experimental or planned. Never infer implementation from a design document, token catalogue, feature registry or screenshot.
10. Preserve `Span` provenance through lowering, optimization and diagnostics. An optimization that changes instruction shape must keep the original source range that explains the resulting operation.

## Verification matrix

| Contract | Required evidence |
|---|---|
| Language correctness | Reaper lexer/parser/runtime/IR tests and differential tests for supported backends |
| Source provenance | UTF-8 offset tests, Unicode column tests and IR source-map tests |
| Host integration | subprocess argument/timeout/source-validation tests |
| Native integration | ABI version tests, explicit library-path tests and real shared-library CI build |
| Domain integrity | specialist project's own unit, native build, sanitizer and product-contract suites |
| Ecosystem adapters | positive/negative Reaper reference-runtime fixtures, unique system IDs, pinned peer revisions and explicit effect-boundary checks |

This standard is a cross-repository architecture contract. It does not claim that every feature listed in the language roadmap is already available in every backend.

## Repository-language symbiosis v1

The five-project table above records the established language/runtime integration boundaries; it is not the complete federation catalogue. The ten-project capability profiles and 23 directed peer contracts are now defined by [REPO-LANG-SYMBIOSIS v1](REPO_LANG_SYMBIOSIS_V1.md) and its canonical registry at `../federation/repo-lang-symbiosis.v1.json`.

The new registry extends the earlier adoption contract without promoting planned or specified-only interfaces to implemented integrations. It preserves the specialist ownership rules above and uses proposal-first, reviewed-build-time language evolution. A local profile is descriptive contract data; it does not by itself create a runtime adapter.

