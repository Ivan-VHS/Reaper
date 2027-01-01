# Modular Monolith Architecture — Reaper

**Status:** Proposed integration baseline  
**Scope:** Reaper language, compiler, standard library and developer tooling  
**Relationship:** Complements `ARCHITECTURE.md`, `LANGUAGE.md`, `CONSTITUTION.md` and conformance contracts. The language name is always **Reaper**.

## Target shape

Reaper is one compiler product with one canonical semantic pipeline. Studio, CLI, LSP, DAP, formatters and build integrations are clients of shared compiler services—not independent parsers, type-checkers or code generators.

```text
Source → Tokens → Syntax → Resolved Model → Typed FlowIR
       → Verified Lowering → Target Pack → Artifact
                    ↘ Diagnostics / LSP / DAP / Studio
```

The modular monolith is the compiler and toolchain boundary. Target-specific runtimes and external platform services remain explicit, versioned contracts.

## Canonical module ownership

| Module | Owns | Must not own |
|---|---|---|
| Frontend | Lexing, parsing, source profiles and source spans | Type semantics duplicated in tools |
| Meaning | Name resolution, types, overloads, effects and stable diagnostics | Backend-specific code generation |
| FlowIR | Typed, explicit control/data flow and transformations | UI or target-specific policy |
| Effect Gate / Verifier | Capability use, bounds, effect and IR invariants | Silent relaxation of source semantics |
| Lowering | Verified IR-to-target transformations | Parsing source again |
| Target Pack | Versioned ABI, object format, linker and runtime requirements | Kernel implementation or host probing |
| Standard Library | Canonical library APIs and runtime contracts | A second hidden runtime |
| Studio / CLI / LSP / DAP | Shared services, navigation, diagnostics and debugging | Competing compiler pipelines |

## Monolith rules

1. One parser, resolver, type system, diagnostic registry and canonical FlowIR feed every tool and target.
2. The source profile stays explicit: canonical source is `.rpr`; composition uses `::`. Tools must not invent incompatible dialects.
3. All transformations preserve source spans, stable diagnostic codes and deterministic behavior. Quick fixes are derived from diagnostic identity and validated edits.
4. Backends consume verified IR and declared target facts. Host hardware characterization belongs to Pytyliki; kernel and OS policy belong to Duck; audio/DSP belongs to VentuSample.
5. AOT is the default. Any future JIT is a separately gated and sandboxed execution mode, not a parallel compiler.
6. Studio, LSP, DAP, CLI and build scripts are adapters over shared compiler libraries. Optional adapters may be omitted from a build profile without creating alternate semantics.
7. One root build/test gate covers compiler stages, conformance, diagnostics, standard library, targets and packaged tools. Target suites remain independently runnable.

## Migration gates

- **Inventory:** map every parser/type/lowering/runtime entry point, diagnostic registry, tool client, target and compatibility profile.
- **Canonicalize:** consolidate duplicate semantics into the owning compiler module; preserve compatibility layers only with explicit versioning.
- **Integrate:** route all tools and targets through the canonical pipeline and publish one versioned target-pack contract per supported platform.
- **Prove:** test parser/IR invariants, diagnostic stability, capability/effect checks, reproducibility and cross-target conformance.
- **Release:** publish one Reaper toolchain manifest containing compiler revision, standard-library revision, target packs, ABI versions and verification results.

Applications using Reaper remain consumers. Game or graphics workloads do not justify a second compiler or an unrelated engine inside the language core.
