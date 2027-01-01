# Mutual Saturation Protocol v1

**Status:** Implemented C17 vertical slice; ecosystem adoption remains maturity-gated.  
**Authority:** VHS Language Fabric. This protocol extends the existing Fabric; it does not replace it.

## Purpose

Mutual saturation is the controlled exchange of capabilities in both directions:

- A repository contributes domain-owned operations to a language through explicit exports.
- A language contributes syntax, typed abstractions, compiler services and native mechanisms to a repository through explicit imports.
- The receiving side adapts each contribution to its own domain, semantics, ABI, effects, resource limits and ownership rules.

The two directions are recorded independently. A repository export does not imply that another repository imports it. An imported interface does not transfer ownership of the implementation.

## The implementation boundary

The first executable slice is in:

- `include/reaper/saturation.h`
- `src/saturation.c`
- `include/reaper/typed_registry.h`
- `src/typed_registry.c`
- `tests/test_saturation.c`

The saturation layer reuses Reaper's fixed-storage typed operation registry. It is built as `reaper_typed_registry` and linked publicly by `reaper_core` and the BUA aggregate, so native core consumers receive the same API without inventing another registry. It does not create a second function table or a second ABI.

The saturation conformance fixture is registered as the CTest `native-mutual-saturation-v1`; a source file or documentation claim alone is not evidence until this CMake test passes on the target build.

The C17 API supports explicit export registration, immutable provider and consumer identity, ABI major/minor compatibility, transport identity, maturity, effect declarations, per-import grants, capability checks, source revision and manifest SHA-256 provenance. A registry must be sealed before imports can bind. Calls are delegated to the typed registry, which validates argument types, arity, value bounds, return values and native capability requirements.

The current executable transport is **C ABI only**. JSON, file and source-metadata edges remain catalogued contracts until their own verified adapters exist.

## Registration and binding lifecycle

1. The owning repository defines a versioned operation and its typed signature in its own implementation.
2. The owner supplies an export descriptor naming the provider, intended consumer, operation, ABI, transport, effect set, maturity, source commit and manifest digest.
3. The registration layer validates the descriptor and registers the typed operation in caller-owned bounded storage.
4. The host completes registration and seals the registry. Further registration is rejected.
5. A consumer declares the expected contract identity, provider, ABI floor, transport, allowed effects and grants.
6. Binding succeeds only when the export is marked `verified`, identities and ABI match, effects are both allowed and granted, and required capabilities are present.
7. Invocation rechecks the binding's capability/effect envelope and delegates to the typed registry. Typed argument and result checks remain authoritative.

An export marked `implemented` in the ecosystem map is not automatically `verified` for this runtime. Verified means that the exact adapter and operation have fresh, reproducible conformance evidence and pinned provenance. The C layer checks provenance field formats and stores the revision/digest; it does not contact GitHub, recompute the manifest digest or authenticate the provider. The trusted startup/adapter pipeline must verify those values before registering the descriptor.

## Maturity model

| Maturity | Meaning | Executable through this runtime |
|---|---|---:|
| `planned` | Intended work, not implemented | No |
| `specified_only` | Contract is documented, implementation is absent or incomplete | No |
| `partial` | Some implementation exists; required gates remain | No |
| `implemented` | The named implementation exists, but this alone is not proof of verified adapter parity | No |
| `verified` | Exact version, adapter, semantics, ABI, effects, provenance and conformance gates passed | Yes, subject to explicit grants |

## Effects and permissions

Effects are separate from native capabilities. The current mask names filesystem read/write, process, network, clock, environment, device read/write, memory mutation and unsafe behavior.

An import supplies an allow-list and explicit grants. Every effect declared by the export must be within both. Native capability bits are checked by the typed operation registry at binding and again during invocation. The default is no network and no hardware access. Device writes, driver changes, firmware operations and privileged host actions remain outside automatic saturation. The registry is not a sandbox against hostile C code running in the same process, and it has no internal locking; the host must finish registration, seal it and establish its own concurrency policy before exposing bindings to worker threads.

## Source discovery and code generation

The uploaded regular-expression extractor is intentionally not adopted. Regular expressions over source files cannot reliably establish function signatures, ownership, effects, overload resolution, calling convention, provenance or executable semantics. They may report symbol candidates, but they cannot turn arbitrary code into safe language primitives.

Exports are explicit contract descriptors tied to their source of truth. Future code generation may emit registration glue only from validated typed descriptors and a verified compiler/adapter pipeline. Generated output must remain reproducible and reviewable.

## Runtime and security rules

- No arbitrary runtime shared-library loading.
- No automatic execution of imported source or manifests.
- No mutable registry after sealing.
- No implicit global namespace or forced universal AST.
- No automatic network, filesystem, process, device or firmware privileges.
- Unknown languages and adapters remain inspect-only.
- Preserve single ownership of each domain module.
- Unsupported semantics must be represented by an explicit opaque/data-only boundary or rejected, never silently lowered to a similar-looking operation.

## Repository adoption map

The machine-readable map is `federation/mutual-saturation.v1.json`, validated by `federation/mutual-saturation.v1.schema.json`. It mirrors the existing Language Fabric adoption and language-federation sources rather than silently replacing them.

| Repository | Responsibility in the ecosystem | Current adoption |
|---|---|---|
| Reaper | Canonical language, typed IR, compiler coordination and workflow policy | Partial |
| Pytyliki | Native mechanisms, host ABI and target primitives | Partial |
| SAM | Language adapter catalogue and fixtures | Specified |
| DAK | OS runtime, kernel-facing integration and DABI64 | Partial |
| VentuSample | Audio graphs, DSP and offline rendering | Specified |
| OPlague | Read-only device/package inspection and evidence | Specified |
| Kaskad | Mathematical language, symbolic models and verification | Specified |
| Ynifed | YNI/YNF decision context and snapshots | Specified |
| MEMENTO | RIFT workflows, persistence and queries | Specified |
| Kungen | Documentation and methodology; no executable runtime surface was found in the inspected tree | Out of scope |

These labels are adoption states, not claims that all listed languages or contracts execute today. Kungen stays in the portfolio map without receiving artificial runtime code. Kaskad's mathematical claims and proofs remain authoritative source material; VentuSample retains audio-domain ownership; OPlague remains read-only; DAK retains OS-specific implementation ownership.

## What is not claimed

This change does not create a universal parser, dynamic macro compiler, JIT, WASM runtime, process supervisor, automatic cross-repository source synchronizer or self-hosting compiler. It does not make every language in SAM executable. It does not mass-port C/C++/Rust/Python implementations into Reaper or Pytyliki.

The protocol creates the verifiable boundary on which those later adapters can be built without confusing a catalogue entry with an executable feature.

## Verification

The native conformance fixture is `tests/test_saturation.c`. It covers registration, duplicate and malformed provenance, immutable sealing, inspect-only maturity, provider/consumer identity, ABI and transport mismatch, capability denial, effect consent, and a successful typed call. It is wired into CMake as `native-mutual-saturation-v1`.

The repository-level contract test is `tests/test_mutual_saturation_manifest.py`. CI results, rather than the presence of these fixtures, determine whether the implementation is considered verified.
