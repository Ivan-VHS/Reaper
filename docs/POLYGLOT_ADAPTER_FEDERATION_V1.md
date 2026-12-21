# Polyglot Adapter Federation v1

**Catalog:** `language/polyglot-toolchain-catalog.v1.json`  
**Catalog schema:** `schemas/polyglot-toolchain-catalog.v1.schema.json`  
**Artifact contract:** `reaper.polyglot-artifact.v1`  
**Status:** catalog/design contract plus a bounded C17 runtime-adapter dispatcher; no third-party language runtime is bundled or enabled by this document.

The executable host boundary is implemented in [Polyglot Runtime Bridge v1](POLYGLOT_RUNTIME_BRIDGE_V1.md). It registers trusted callbacks, validates bounded request/response JSON and enforces exact language/runtime, capability and authorization gates. It does not implement the PCF-1 toolchain discovery stage or install/launch external runtimes.

## 1. Purpose and terminology

The 55 entries are a technology landscape, not 55 bundled compilers or language runtimes. The set deliberately includes programming languages, DSLs, visual environments, UI frameworks, proof assistants, query languages and build systems. A catalog entry identifies a capability reference and a possible integration boundary; it is not evidence that a tool is installed, licensed, supported, safe or executable.

The labels `Rustic`, `Ziggy` and `VoidScript` are preserved as user-defined capability concepts. They must not be treated as executable compiler identities or silently resolved to Rust, Zig or another tool. Likewise, React, SwiftUI, Jetpack Compose, ImGui, SQL, GraphQL, Regex, Make and CMake are classified by their actual architectural role rather than described as general-purpose programming languages.

## 2. Ownership

| Responsibility | Owner | Boundary |
|---|---|---|
| Language semantics, types, effect policy, canonical source identity and orchestration | Reaper | Reaper-authored source and versioned contracts |
| Native memory, numeric kernels, SIMD, DSP blocks, MMIO, DMA, IRQ and target-specific execution | Pytyliki | Explicit native contract; no application policy |
| Windowing, process identity, permissions, IPC and device authority | DAK / trusted host | Host-issued capabilities; no implicit privilege |
| Third-party compiler, proof assistant, UI framework or service | External toolchain | Opt-in, separately versioned and independently verified |

Reaper remains the canonical language. External languages do not become alternate front ends to product policy and do not acquire the right to bypass Reaper's type/effect checks.

## 3. Integration pipeline

A technology may move through these gates; it cannot skip a gate because its name appears in the catalog.

1. **Catalogued** — static metadata only. This is the state of all 55 entries in v1.
2. **Discovered** — a read-only probe reports an installed toolchain, exact version, target and canonical executable identity. Discovery must not execute project input, install software or mutate PATH.
3. **Contract validated** — adapter metadata, supported language subset, target ABI, dependency closure, source mapping, effects and resource limits pass validation.
4. **Artifact verified** — the produced artifact is bounded, its SHA-256 digest is recomputed, its target and ABI match, and provenance/licensing data is present.
5. **Conformance passed** — positive, negative, malformed-input, boundary, determinism and compatibility fixtures pass on the declared target.
6. **Enabled** — a host policy explicitly grants the minimum capabilities to this exact adapter version and artifact digest.
7. **Blocked** — a policy, signature, dependency, compatibility or conformance failure prevents use. A blocked adapter is never auto-reenabled.

Discovery, validation and artifact verification are distinct from execution. A successful compiler exit code is not an execution grant.

## 4. Reaper-side adapter boundary

The intended flow is:

`source -> adapter front end -> contract envelope -> verified IR or opaque artifact -> capability broker -> selected backend`

There are two acceptable integration forms:

- **Semantic import:** an adapter maps a documented subset into a future typed, effect-aware Reaper interchange IR. The mapping must preserve source identity, byte spans, SourceMap, evaluation order, types, effects, ownership and target-independent semantics.
- **Opaque artifact:** a toolchain produces a separately compiled artifact. Reaper treats it as opaque and calls it only through a reviewed, versioned host ABI.

The current `reaper.ir.v1` is a basic-block verifier format. Its documented limitations include string type names, no typed operand algebra, no effect/ownership facts, and bootstrap span coordinates that are not canonical UTF-8 byte offsets. It is therefore **not** a universal foreign-language interchange format. No adapter may claim full semantic import by serializing arbitrary source into v1. A typed successor contract and shared verifier are prerequisites for semantic import.

The artifact manifest schema binds an artifact to its technology ID, source digest, source-map digest, target, host ABI, capabilities, effects, resource limits and provenance. The manifest is descriptive evidence, not proof of authenticity: the host must recompute digests and validate signatures/identity independently.

## 5. Pytyliki boundary

Pytyliki remains a C11 native mechanism layer. Its current `pytyliki_ffi` ABI v1 is stable and additive; this federation does not change its layout or symbols.

For the first native integration stage:

- foreign compilers may be evaluated as offline build tools;
- generated native code may be considered only as a reviewed, build-time linked artifact;
- the artifact must expose an explicitly approved C ABI contract with fixed-width types, version and structure-size checks;
- caller/callee ownership, alignment, lifetime, failure semantics and numeric representation must be specified;
- the adapter may not retain caller-owned pointers unless a separate lifetime contract explicitly permits it;
- runtime dynamic loading, JIT compilation and arbitrary source execution remain disabled;
- no foreign runtime, shell, filesystem, network or process API enters the processor, audio, IRQ or MMIO path.

A DSP artifact is not real-time safe merely because its source language is used for audio. Real-time admission requires allocation-free bounded work, preallocated buffers, no blocking locks or I/O in the callback, target-specific deadline evidence, and tests under load. The default real-time eligibility of every catalog entry is false.

## 6. Domain-specific rules

### System and memory languages

Odin, Jai, Hare, V, Nim, Carbon and the Rustic/Ziggy concepts may inform native code generation and memory contracts. They do not replace Pytyliki ownership of MMIO, DMA, IRQ or processor-specific mechanisms. Toolchain target, ABI, integer widths, alignment, endianness and calling convention must be explicit.

### DSP and dataflow systems

Faust, Csound, ChucK and Axoloti are offline artifact candidates. Pure Data, Max/MSP, SuperCollider, TidalCycles and Sonic Pi are external patch/event hosts unless a separate host protocol is implemented. Their callbacks may not cross into hard-real-time or interrupt contexts without a dedicated bounded, lock-free and deadline-verified bridge.

### Formal verification

Coq, Agda, Idris, Lean and Isabelle/HOL may emit proof evidence. A proof record must bind the property to the exact source/IR/artifact digest, assumptions, tool version and checker format. The host must independently validate the accepted proof object or use a trusted minimal checker. A green status or textual theorem output is not proof acceptance.

### UI frameworks

QML, SwiftUI, Compose, Flutter, React, Svelte, Vue, Angular, Blazor and ImGui belong to Reaper Studio or DAK presentation boundaries. They do not define backend domain logic and must not be embedded into Pytyliki's processor or device core.

### Scripting and automation

Python is limited to existing migration/bootstrap tooling; this catalog does not authorize a new Python runtime dependency or Python test runner. Lua, JavaScript, TypeScript, Ruby, Perl, Tcl and Groovy require a separately approved host. Bash and PowerShell are explicit build/CI steps only. Never construct a shell command from untrusted strings; use a fixed executable, structured argv, fixed working directory and allowlisted environment.

### Queries, patterns and build systems

SQL uses parameterized statements, read-only defaults and row/time budgets. GraphQL requires an explicit network capability, endpoint allowlist, operation allowlist and response-size limit. Regex must use a linear-time engine where possible or a strict step/input budget. Make and CMake are build-time tools; they are not application runtime services.

## 7. Security and determinism invariants

- All adapter execution is disabled by default; all 55 v1 records are catalogued only.
- Tool discovery is read-only. No automatic download, installation, update or PATH mutation.
- No ambient filesystem, process, shell, network, clock, device or hardware authority.
- Every external effect is declared, requested and granted independently.
- Prefer structured arguments over command strings; reject path traversal and unbounded input.
- Pin toolchain version, target triple, flags, dependency closure and artifact digest.
- Bound source size, output size, recursion, memory, CPU time and IPC queues.
- Preserve source spans and error provenance across every adapter boundary.
- Reproducible builds and deterministic replay are required for deterministic claims.
- Licenses, notices, source provenance and authorship remain attached to each imported artifact.

## 8. Delivery sequence

| Stage | Deliverable | Acceptance evidence |
|---|---|---|
| PCF-0 | This catalog, schema and ownership contract | 55 unique IDs; schema-valid JSON |
| PCF-1 | Read-only toolchain discovery | version, target, executable identity; no mutation |
| PCF-2 | Artifact manifest validation | malformed, digest, limit and ABI negative tests |
| PCF-3 | First native artifact adapter | one technology, one target, fixed C ABI, reproducible build |
| PCF-4 | Reaper semantic import | typed successor IR, SourceMap and shared verifier fixtures |
| PCF-5 | Controlled host execution | explicit capability grant, isolation and measured conformance |

No stage is considered delivered by documentation or catalog metadata alone. The v1 change intentionally delivers PCF-0 and the Pytyliki host declaration only.
