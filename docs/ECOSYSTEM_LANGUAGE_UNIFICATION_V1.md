# Reaper cross-repository language unification v1

> **Migration policy update (11 December 2026):** Reaper is now the only target source language for repository-owned executable behavior across all nine repositories. This document continues to describe domain ownership and adapter boundaries; it no longer authorizes permanent foreign-language application/system implementations. See the [Reaper-only source migration standard](REAPER_ONLY_SOURCE_MIGRATION_V1.md).

**Status:** domain-adapter contract; the source-language target is superseded by [Reaper-only source migration v1](REAPER_ONLY_SOURCE_MIGRATION_V1.md)  
**Snapshot:** 11 December 2026  
**Machine-readable map:** `language/ecosystem-domain-map.v1.json`  
**Schema:** `schemas/ecosystem-domain-map.v1.schema.json`

## 1. Decision

Reaper is the single canonical grammar for new general-purpose application logic, cross-project orchestration, typed contracts and policy. Every supported Reaper source profile normalizes to the same canonical AST and semantic IR.

The ecosystem is unified at the language and contract level, not by mechanically copying every repository into the Reaper parser. Product-specific algorithms and native mechanisms remain with their owning repositories and are exposed through versioned typed adapters. Existing OPL/OPLAG, YNI/YNF and RIFT source formats are not renamed into Reaper tokens or silently treated as Reaper dialects.

This is the strongest form of unification that preserves tested behavior, public APIs, ABI, licensing, numerical semantics and security boundaries.

## 2. What “one grammar” means

The canonical Reaper surface remains the one defined by [Language Canon v1](LANGUAGE_CANON.md):

- source extension: `.rpr`;
- canonical flow operator: `::`;
- canonical declarations: `make`, `vary`, `change`;
- functions and control flow use the existing `craft`, `yield`, `when`, `otherwise`, `each`, and `loop while` productions;
- effects and host privileges are not granted by spelling a function name.

No domain name, feature label or catalogue row is automatically a keyword. A new grammar production is admitted only with a versioned language edition, lexer/parser changes, semantic analysis, canonical IR mapping, verifier rules, diagnostics, runtime/backend implementation and conformance fixtures.

### 2.1 Common call shape

Domain work should be expressed as ordinary Reaper values and function calls. The adapter contract—not a special punctuation form—defines types, effects, error behavior and version compatibility.

The following is a *shape illustration*, not an executable program or an importable standard library today:

```reaper
# Illustrative only: std.audio and audio.render are contracts, not shipped modules.
make request := audio.render_request(seed, profile, bounds)
make result := audio.render_offline(request)
```

It deliberately uses the current Reaper declaration and call style. The names above become executable only after the corresponding module, resolver entry, effect declarations, runtime adapter and tests are delivered.

## 3. Domain namespace map

The authoritative first-pass inventory is in `language/ecosystem-domain-map.v1.json`. The map covers all nine repositories visible to the connected GitHub account on the snapshot date. It is an architectural index based on repository entry points, READMEs and inspected source/contract anchors; it is not a file-by-file port or a claim that every listed capability is complete.

| Repository | Proposed Reaper namespace | Adapter state | Canonical responsibility |
|---|---|---|---|
| Reaper | `std.core`, `std.compiler`, `std.application` | Partial | Grammar, semantic core, compiler/runtime contracts and orchestration |
| Pytyliki | `std.hardware`, `std.native` | Partial | Bounded processor/native mechanisms and explicit ABI |
| DAK | `std.system`, `std.process`, `std.device` | Partial | OS/kernel contracts and read-only hardware snapshot audit |
| VentuSample | `std.audio`, `std.music` | Contract only | Offline audio generation, DSP, musical timebase and export |
| OPlague | `std.inspect`, `std.security.inspect` | Contract only | Read-only device/package inspection and evidence |
| Kaskad | `std.math.k3`, `std.math.exact` | Contract only | Exact finite K3 arithmetic and mathematical evidence |
| Ynifed | `std.repository`, `std.decision`, `std.contract` | Contract only | Typed repository graph, decision archive and bounded contract checks |
| MEMENTO | `std.records.rift`, `std.workspace` | Contract only | Typed local task/memo/alert records and workspace lifecycle |
| SAM | `std.queue`, `std.automation`, `std.neuro` | Contract only | Merge-queue orchestration, state machines, risk policy and neural-contract workflows |

The namespace identifiers are proposed public names. Reaper's current module loader resolves source paths; this registry does not add a built-in `std.*` resolver or claim these paths can already be imported.

## 4. Domain adaptation rules

### 4.1 Pytyliki — native and hardware boundary

Use `std.hardware` for processor profiles and bounded measurements, and `std.native` for versioned native calls. The existing Reaper-side Pytyliki ABI v1 bridge currently provides checked vector operations: norm, dot product, distance and orthogonality. Library loading requires an explicit absolute path and a version check.

CPU discovery and measurement are read-only. Frequency, voltage, affinity, MMIO, DMA, firmware and device changes are not inferred from a processor profile. Any write-capable operation requires a separate capability grant, target-specific adapter and qualification tests.

### 4.2 DAK — OS contracts

Use `std.system`, `std.process` and `std.device` for typed operating-system requests. The existing Reaper DAK bridge validates a read-only `dak.hardware-inventory.v1` snapshot. DAK kernel `.rpr` files are valuable Reaper-authored contracts, but their existence is not evidence of native kernel enforcement, a complete process ABI or a working boot path.

Keep freestanding kernel code, host desktop code and policy/runtime adapters distinct. Privileged operations must be mediated by DAK's actual target ABI and explicit permissions.

### 4.3 VentuSample — audio and music

Use `std.audio` for deterministic offline generation, sample slicing, resampling, DSP, routing, loudness analysis and export. Use `std.music` for musical coordinates, tempo maps, meter and arrangement metadata.

The current owner implementation includes C11 DSP and a C++20 core. The adapter must preserve PCM format limits, sample-rate bounds, deterministic seeds, numerical behavior and metadata. Offline processing is not a real-time audio callback guarantee and does not, by itself, mean a complete DAW arrangement engine.

A future `audio.realtime` effect must have separate real-time-safety rules: no unbounded allocation, blocking locks, filesystem access or unpredictable work in the callback path; test xrun behavior and thread ownership.

### 4.4 OPlague — read-only inspection

Use `std.inspect` for device and package metadata, and `std.security.inspect` for source-attributed signature and integrity evidence. Imported packages are untrusted input and must stay behind bounded parsers.

The adapter is read-only. It must not install, remove, enable, disable, load or execute driver/device payloads, write firmware or convert an identifier match into a compatibility verdict. OPL and OPLAG remain separately versioned owner formats until their own migration contract says otherwise.

### 4.5 Kaskad — exact mathematics

Use `std.math.k3` for K3 parsing, formatting, normalization, finite integer arithmetic and comparison. Use `std.math.exact` for exact rational operations and mathematical evidence records.

K3's radix is 1000; positional group separators and canonical zero preservation are part of its data contract. Exact finite arithmetic must not silently become floating-point arithmetic. A computational experiment, a verified finite calculation and a formal proof are different evidence classes.

### 4.6 Ynifed — repository graphs and decisions

Use `std.repository` for validated, bounded graph identities and typed relationships; `std.decision` for local decision records and revision history; and `std.contract` for the supported contract-checking boundary.

YNI and YNF remain owner-language surfaces and are not a fifth general-purpose Reaper runtime. The adapter must not fetch, authenticate with or mutate remote Git repositories. A local append-only hash chain establishes record integrity, not a digital signature.

### 4.7 MEMENTO — RIFT records

Use `std.records.rift` for typed task, memo and alert records, and `std.workspace` for local snapshots, graph relations, bounded history and lifecycle transitions.

Preserve schema versions, optimistic revision checks, terminal lifecycle rules and snapshot recovery behavior. Local persistence is not cloud synchronization. Clock-based notification projection must remain separate from delivery or scheduling until an explicit host adapter exists.

### 4.8 SAM — neural events and memory records

Use `std.neuro` for bounded neural-event envelopes and typed memory-record validation. The first Reaper adapter checks record shape, bounded scores and deterministic weighted aggregation. SAM retains ownership of its Go orchestrator, Python cognitive engine, native C memory layer, Lua support and persistence contracts. Passing a Reaper record check does not execute, train or reproduce the SAM cognitive runtime.

## 5. Shared types and effects

The shared vocabulary in the machine-readable map is the compatibility boundary, not a demand that every product use the same internal representation.

Core type families:

- `Core.Identity`: stable logical identity; never use a raw pointer, MMIO address or process handle as a durable identity.
- `Core.Measurement`: numeric value plus unit, source, host, configuration and measurement status.
- `Core.Evidence`: versioned, source-attributed facts; hash integrity does not imply signer trust.
- `Core.Resource`: ownership, bounds, lifetime and cleanup rules for handles, buffers and native resources.
- `Core.Result`: explicit success/error representation at language and ABI boundaries.

Effects are explicit and capability-gated. The initial vocabulary distinguishes pure computation, local filesystem/database access, clock reads, process creation, network clients, FFI loading, hardware reads/writes, crypto verification, offline audio and real-time audio. A declared effect is a requirement, not a grant. The host must deny access unless an explicit capability is supplied.

Default policy:

1. pure operations are available without host privileges;
2. local reads and writes require the corresponding scoped resource capability;
3. FFI requires an explicitly selected trusted library, a pinned ABI and checked argument/result layouts;
4. hardware reads are read-only by default; hardware writes require target, permission and rollback contracts;
5. OPlague adapters remain read-only;
6. `audio.offline` and `audio.realtime` are different effect classes;
7. network and process effects must never appear implicitly in ordinary expressions.

## 6. Canonical IR and backend requirements

Every domain adapter must map inputs and outputs to versioned Reaper types and canonical IR operations. Foreign pointers, exceptions, callbacks, allocator state and thread-local objects must not cross the boundary as untyped values.

Each adapter must declare:

- contract/schema version and source revision;
- owner repository and authoritative source path;
- input/output types, units, bounds and serialization;
- effects and required capability grants;
- ownership, lifetime, threading and cleanup;
- diagnostic-code mapping and source provenance;
- deterministic behavior and error semantics;
- supported target/ABI and explicit unsupported targets.

The compiler may lower a capability only when its selected target backend has a verified lowering. Otherwise compilation must fail with a stable diagnostic; it must not silently replace a native operation with a host call, skip a permission check or emit a placeholder.

## 7. Maturity model

| Status | Meaning |
|---|---|
| Implemented | Source, tests and supported execution path establish the behavior |
| Partial | A bounded slice exists; unsupported operations and targets remain explicit |
| Contract only | The data/API boundary is described, but a Reaper module/runtime adapter is not shipped |
| Planned | Future work; no implementation claim |

A namespace can have multiple capability rows with different maturity. A partial bridge must not make every capability in that repository appear implemented.

The initial map records the existing Pytyliki vector ABI bridge and DAK read-only snapshot audit as partial integration. The other domain namespace families are contracts only until their adapters are implemented and tested. This is intentional: a catalogue, C header, sample program or design document is not executable integration evidence.

## 8. Migration and promotion gates

Promote one capability at a time:

1. identify the domain owner and pin its exact source revision;
2. review licenses and third-party notices before copying or vendoring code;
3. define a versioned contract and JSON/schema validation;
4. implement a thin adapter without duplicating the owner algorithm;
5. add positive, negative, malformed-input, boundary and deterministic replay tests;
6. qualify ABI, memory ownership, source maps, diagnostics and resource cleanup;
7. connect the capability registry, compiler lowering and runtime effect check;
8. demonstrate reference/native parity for the exact supported slice;
9. update this map, the language reference and the owning repository documentation together.

Do not mass-copy all source trees into Reaper. That would duplicate ownership, introduce incompatible build systems and ABIs, and make security and release claims harder to verify. The goal is a single language experience over interoperable, independently testable implementations—not one giant undifferentiated source tree.

## 9. Current limitations

This document and the registry establish the target architecture and correct the language-facing documentation. They do **not** add executable `std.*` modules, change the parser, add new grammar keywords, port every foreign-language implementation, complete native machine-code generation, implement privileged DAK operations, turn VentuSample into a real-time engine, or prove Kaskad conjectures.

The current native compiler remains a bounded compiler slice as described in [Compiler Pipeline v1](COMPILER_PIPELINE_V1.md). Runtime and native backend maturity must continue to be reported separately.

## 10. Canonical references

- [Language Canon v1](LANGUAGE_CANON.md)
- [Compiler Pipeline v1](COMPILER_PIPELINE_V1.md)
- [Ecosystem Coordination v1](ECOSYSTEM_COORDINATION_V1.md)
- [VHS Language Work Router v1](LANGUAGE_WORK_ROUTER_V1.md)
- [Machine-readable ecosystem domain map](../language/ecosystem-domain-map.v1.json)
- [Machine-readable schema](../schemas/ecosystem-domain-map.v1.schema.json)


## 8. SAM — merge orchestration and neural contracts

Use `std.merge_queue` for deterministic eligibility decisions over CI state, human approval, review-thread resolution, blocking labels, draft state, auto-merge intent and merge method. GitHub API mutations remain in the SAM controller; a passing Reaper policy does not itself merge a pull request. Use `std.neuro` for bounded model and tensor contracts while keeping provider execution and device access behind explicit host adapters.
