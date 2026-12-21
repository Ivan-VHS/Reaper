# REPO-LANG-SYMBIOSIS v1

**Portfolio standard:** Ivan-VHS repository and language symbiosis  
**Canonical architecture:** VHS Language Fabric v1  
**Coordinator:** Reaper  
**Control language:** Reaper  
**Native mechanism language:** Pytyliki  
**Version:** 1.0.0

## Purpose

REPO-LANG-SYMBIOSIS makes each repository enrich its own language and makes each language expose useful domain capabilities of its owning repository. It is a portfolio contract, not a universal parser and not a requirement to connect every repository to every other repository.

The governing rule is **one owner per capability, explicit contracts between owners, and evidence before promotion**. A repository contributes domain models, invariants, workflows, tests, diagnostics and native operations to its language surface. The language contributes typed composition, validation, orchestration, reproducible execution and reusable tooling back to that repository. Both directions are recorded as versioned, reviewable contracts.

This standard extends VHS Language Fabric; it does not replace the four-language federation or any repository's existing local language contracts.

## 1. Architecture

| Layer | Owner | Responsibility |
|---|---|---|
| Product policy, general workflows, language semantics and cross-domain orchestration | Reaper | Canonical control language and coordination |
| Bounded native mechanisms, host services, target-specific operations and resource accounting | Pytyliki | Canonical native-mechanism language |
| OS-specific implementation and privileged system ownership | DAK / Duck | Boot, kernel, memory, drivers, services and target integration |
| Domain implementation | Owning specialist repository | Audio, device evidence, mathematics, decisions, merge policy or methodology |
| Language interchange and module calls | VHS Language Fabric | Typed values, source provenance, ownership, effects, capabilities and budgets |
| Portfolio integration | Directed contract registry | Declares only real provider/consumer relationships |

The standard distinguishes three workstreams: Language Engineering, Hardware & Native Engineering, and Domain & Integration Engineering. Each task selects exactly one primary workstream and one canonical owner. A second repository joins only when a concrete interface crosses its boundary.

### Mutual enrichment

**Repository to language:** export domain types, validated data contracts, diagnostics, invariants, pure operations and bounded host capabilities through the repository's owned language or a versioned adapter.

**Language to repository:** provide typed composition, reusable standard-library functions, static checks, source-mapped diagnostics, deterministic test fixtures, migration tools and explicit orchestration. These functions call the owning repository through its contract; the language does not copy or take ownership of the domain implementation.

A registry entry is not an implementation claim. An adapter is usable only at the maturity supported by its frontend, semantics, backend, conformance evidence and security policy.

## 2. What is deliberately not universal

- No all-to-all synchronization. The portfolio graph contains only declared provider/consumer edges.
- No forced grammar unification. Reaper, Pytyliki, OPL, OPLAG, VENTU, YNI, YNQ and other local domain surfaces keep their own syntax and owners.
- No automatic source copying or code execution when a repository is discovered.
- No promotion from catalogued, specified or source-pinned to implemented without executable evidence.
- No arbitrary runtime grammar mutation or registration of raw code strings.
- No mechanical rewrite of established C/C++, Rust, Python bootstrap, SQL, policy, mathematical, audio or documentation sources.
- No migration that erases provenance, API/ABI compatibility, numeric behavior, ordering, effects, ownership or resource bounds.

## 3. The ten repository profiles

The central machine-readable portfolio registry is .vhs/repo-language-symbiosis.portfolio.v1.json. Each repository has a local profile at .vhs/repo-language-symbiosis.v1.json. The central schema is schemas/repo-language-symbiosis.v1.schema.json.

| Repository | Primary responsibility | What it contributes | What it consumes |
|---|---|---|---|
| Reaper | Language platform and coordinator | General language semantics, typed workflow contracts, source mapping and bounded policy | Verified native, device-evidence, audio, research and decision contracts |
| Pytyliki | Native systems and hardware mechanisms | Processor, memory, ABI, bounded measurement and native host services | Reaper policy/ABI and declared OS target contracts |
| OPlague | Read-only device/driver evidence | Bounded OPL inspection, package metadata and provenance-bearing snapshots | Reaper's bounded expression/policy boundary |
| VentuSample | Offline audio generation and DSP | VENTU and Audio Script semantics, native DSP and deterministic rendering | Reaper orchestration only through a versioned audio contract |
| DAK | Duck OS and platform | OS-specific boot, kernel, services, device and target contracts | Reaper policy and Pytyliki target/layout validation |
| Kaskad | Mathematical research and computational evidence | K3 notation, finite operations, definitions, proofs, claims and reference vectors | Only explicitly declared research-workflow or exact-computation interfaces |
| Ynifed | Decision archive and bounded federation DSLs | YNI topology manifests, YNQ records, provenance and decision lifecycle | Reaper-owned workflow semantics; no remote repository execution |
| MEMENTO | Local-first RIFT data and lifecycle | Typed records, state transitions, deterministic projections and recovery contracts | Reaper reference runtime for source-level demonstrations |
| SAM | Safe auto-merge policy | One canonical Reaper queue policy and tested polyglot adapters | Reaper policy validation/runtime; only its GitHub adapter has network effects |
| Kungen | Methodology and documentation corpus | Authored method, curriculum, sources and editorial structures | No executable language dependency is required |

Kungen is intentionally documentation-first. MEMENTO's RIFT contract is a data model, not a new general-purpose language. SAM's language adapters are complementary implementations of one policy, not competing authorities. Ynifed's YNI/YNQ surfaces remain bounded local DSLs and do not join the four-language compiler federation as another general-purpose language.

## 4. Directed integration contracts

The central registry lists each interface with providers, consumers, transport, status, effects, evidence and promotion gates. Current maturity boundaries include:

| Contract | Status | Meaning |
|---|---|---|
| pytyliki.c-abi.v1 | Implemented | Explicit trusted Pytyliki C ABI consumed by Reaper |
| reaper.c-abi.v1 | Partial | Optional build-time Reaper ABI linked by Pytyliki |
| oplage.device-snapshot.v1 | Implemented | Read-only evidence snapshot imported by Reaper |
| reaper.oplage-native-expression.v1 | Implemented | Bounded native-expression ABI; not arbitrary host execution |
| ventu.quantum-audio-chain.v1 | Specified only | Audio-chain exchange remains a declared contract, not a fully qualified adapter |
| dak.hardware-inventory.v1 | Partial | Bounded inventory relation requires complete provider/consumer evidence |
| dak.reaper-os-heritage.v1 | Partial | Pinned and adapted OS heritage; component qualification remains open |
| dak.reaper-pytyliki-bridge.v1 | Specified only | Contract-only Plan IR / target-layout bridge with unimplemented gates |
| pytyliki.dak-target-layout.v1 | Source-pinned only | A source pin is not a verified runtime dependency |
| yni.topology-manifest.v1 | Specified only | YNI manifest semantics exist; automated Reaper importer is not established |
| reaper.memento-reference-runtime.v1 | Partial | Reaper reference-runtime examples run RIFT workflows; no native parity claim |
| sam.reaper-policy-source.v1 | Implemented | SAM's canonical Reaper policy is checked by the Reaper reference CLI |

The registry also records planned DAK toolchain and Kaskad research interfaces with explicit acceptance gates. A planned link is not an installed dependency. An absent edge is not an implied interface.

## 5. Task-time language evolution

The request to improve the language while doing a repository task is interpreted as **evidence-driven staged evolution**, not self-modifying runtime grammar.

1. **Discover:** inspect the task, source owner, current language profile, callers, tests and repository constraints.
2. **Classify:** choose one primary workstream and identify the smallest missing language or repository capability.
3. **Specify:** write the missing capability as a source-controlled extension proposal with an owner, signature, types, effects, ABI/data contract and compatibility note.
4. **Implement:** add it to the owning language or repository module. If it requires a compiler/runtime change, implement that change in the canonical language/toolchain owner first; do not pretend the current process already understands new syntax.
5. **Validate:** run parsing, semantic/type/effect checks, resource-budget checks, positive/negative/malformed/boundary tests and differential or reference-vector tests where applicable.
6. **Qualify:** build the intended backend/adapter and record its exact platform, toolchain, source revision and test evidence.
7. **Activate:** make the extension available only after review, merge and a qualified build. Runtime loading remains restricted to verified adapters with explicit trust and capabilities.
8. **Reciprocate:** update the local profile and the portfolio contract only when the other side's provider/consumer behavior and tests are ready.

A task may create a proposal and use an already-supported subset immediately. A new grammar construct cannot be used in the same runtime process before that runtime has been rebuilt with the construct.

### Extension lifecycle

proposed → validated → accepted → active → deprecated

Each transition requires evidence. Rollback retains the previous active contract and version. Incompatible changes receive a new contract/version; no silent mutation of the active schema, ABI or grammar is allowed.

## 6. Safety, capability and reproducibility

- Default mode is inspect. Unknown adapters, missing capability declarations and unsupported constructs fail closed.
- Network, native library loading, filesystem writes, process creation, device access, firmware, MMIO, DMA and driver lifecycle are separate effects; no language profile grants them implicitly.
- Native FFI is explicit and trusted. Imported source and packages are data until an adapter is admitted.
- Every boundary declares value types, source provenance, ownership/lifetime, error mapping, effects, budgets and version.
- Inputs are bounded by byte size, depth, element count, recursion, runtime steps and wall time as appropriate.
- Mathematical evidence, audio output, device reports, OS boot artifacts and merge decisions retain their own verification standards. One repository's test result does not certify another repository's behavior.

## 7. Verification and maintenance

Validate the central registry and Reaper local profile with the REPO-LANG-SYMBIOSIS contract workflow. A scheduled/manual portfolio check fetches each peer profile from its default branch and verifies repository identity, schema, contract references and provider/consumer symmetry.

For every integration change:
- update the provider and consumer profiles together;
- update the central registry and evidence paths;
- run tests in both owners where code or behavior changes;
- preserve exact implementation maturity;
- use topic branches and pull requests; do not write directly to main.

The current implementation establishes the versioned registry, JSON Schema, local profile format and CI gates. It does **not** claim to implement every planned adapter, compile every language, eliminate bootstrap tools or provide live runtime self-modification.
