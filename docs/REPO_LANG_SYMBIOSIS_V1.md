# REPO-LANG-SYMBIOSIS v1

**Contract:** `ivan-vhs.repo-lang-symbiosis/v1`  
**Registry:** `federation/repo-lang-symbiosis.v1.json`  
**Schema:** `language/repo_lang_symbiosis.v1.schema.json`  
**Reaper policy:** `selfhost/repo_lang_symbiosis.rpr`

## Purpose

The earlier sketch correctly identified the desired relationship: each repository should contribute useful capabilities to its language surfaces, while its languages should contribute reusable semantics and tools back to the repository. It did not, however, implement a runtime. A TOML row that stores a function body as text does not create an AST node, compile that body, bind an executable function or prove its effects. An in-memory map is not a persistent registry. A hook name does not extend a grammar.

v1 replaces those claims with a versioned contract registry, ten repository-specific profiles, directed peer interfaces, an executable Reaper policy check and a dependency-free Node validator.

## Two-way enrichment

**Language → repository** records which language capabilities the project uses as actual domain operations, validators, typed contracts, native APIs, query plans or report formats.

**Repository → language** records which repository capabilities are exported as data or versioned interfaces to a language surface. Each contract has a stable ID, summary, binding, maturity and evidence pointer. The two directions can have different maturity; no implementation status is inferred from a catalogue entry or specification.

## The execution model

Language evolution is **proposal-first and reviewed at build time**, not hot mutation during a running task:

1. Inspect the owning repository, language semantics, runtime, effects and tests.
2. Propose a capability with an owner, stable ID and exact base revision.
3. Check grammar/IR compatibility, peer interfaces, resource limits and declared effects.
4. Implement it in the repository's authoritative language/runtime.
5. Add an adapter or typed data contract in that repository's own language surface.
6. Add positive, negative, bounds and compatibility tests.
7. Review and accept the patch; only then include it in a build.
8. Record the base revision, patch SHA-256, test IDs and review evidence in an append-only evolution record.

The normative policy is:

- `live_grammar_mutation = false`
- `automatic_apply = false`
- cross-repository synchronization is explicit and versioned;
- effectful operations require separately declared capabilities;
- arbitrary foreign code and function bodies stored as untyped strings are never executed.

This still supports self-hosting. Reaper-written compiler stages may replace reference-hosted stages after they pass the same semantic corpus and backend checks. That is a measured compiler migration, not an unreviewed mutation of the running interpreter.

## Project ownership

| Repository | Domain owner | Symbiosis boundary |
|---|---|---|
| Reaper | Language semantics, IR, compiler and policy | Canonical contract meanings and deterministic policy validation |
| Pytyliki | C11 processor diagnostics and measurements | Native host facts and bounded measurement evidence |
| OPlague | Read-only device/package inspection | Device and package evidence; no driver installation or mutation |
| VentuSample | Offline audio generation and DSP | Deterministic offline control; no real-time DSP dependency |
| DAK / Duck OS | Kernel and platform foundations, host shells | User-space contracts; no Reaper-granted kernel privilege |
| Kaskad | K3 mathematics and research evidence | Mathematical artifacts only, never runtime/build/OS coupling |
| MEMENTO | Local-first RIFT records | Typed records; MEMENTO remains persistence owner |
| SAM | Fail-closed merge and queue policy | Reaper policy semantics; GitHub owns provider-side side effects |
| Ynifed | YNI/YNQ and Nexus application/query contracts | Distinct domain languages connected by versioned contracts |
| KUNGEN | Okinawan New-School Shotokan methodology | Structured method/learning records, not a fabricated executable combat runtime |

The peer matrix distinguishes native FFI, bounded JSON, Reaper modules, policy contracts, knowledge records, mathematical artifacts and source pins. A source pin is not an executable integration. A specified interface is not a deployed service.

## Relationship to Repository OS

This standard extends the existing `reaper.repository-os/v1` model rather than creating another repository runtime. Reaper owns repository identity, contracts, evidence, KnowledgeIR, PlanIR and policy decisions. Pytyliki remains the bounded inventory/evidence collector. Duck OS remains responsible for system/platform authority and recovery. Specialist repositories retain their native engines.

Reaper validates meaning and admissibility; it does not silently become a Git client, package manager, signer, driver installer or privileged executor. Cross-repository sync is conflict-aware and explicit; no last-writer-wins mutation is permitted.

## Validation

- `node tools/validate_repo_lang_symbiosis.mjs` validates the central registry.
- `node tools/validate_repo_lang_symbiosis.mjs --profile .reaper/symbiosis.profile.v1.json` validates a local profile and requires it to match the canonical registry record.
- `selfhost/repo_lang_symbiosis.rpr` validates repository identities, peer transport/maturity, Kaskad's mathematical-only boundary and a safe-versus-unsafe evolution proposal.
- CI checks and executes the Reaper policy on the existing tree-walk reference engine and VM.

The Node validator uses only built-in modules. No new runtime dependency is introduced.

## Maturity and evidence

`implemented` means code and focused tests exist in the owning project. `partial` identifies a working slice with an explicit remaining boundary. `specified_only` records a contract without claiming a deployed adapter. `planned` is not executable. `source_pinned_only` is not a runtime integration.

Every language extension requires four evidence groups: `base_revision`, `patch_sha256`, `conformance_test_ids` and `review_evidence_id`. A pure contract must actually be pure; I/O, networking, provider writes and privileged operations cannot be relabelled pure.

## Current limits

This change does not remove Python from Reaper. Its Python reference runtime remains authoritative for supported semantics; native C17 coverage remains a limited subset. The new Reaper policy is executed through the existing reference runtime and VM. The registry does not claim to have created all peer adapters, remote synchronization, privileged operations or cross-language code generation. Those become implemented only after their owning projects land code and tests.

A symbiosis change is accepted only after registry validation, Reaper source check and execution on both reference engines, affected native test suites, interface/version checks and normal review.
