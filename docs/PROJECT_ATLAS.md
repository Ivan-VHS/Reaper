# Project Atlas — Reaper

> A navigable systems map for the Reaper language, compiler, runtime, Studio and `.rpr` application ecosystem.

**Purpose.** Reaper is a flow-first programming language and toolchain. This atlas connects the authoring surfaces to the compiler pipeline, runtime contract, applications, and conformance evidence. It is a map of the repository's declared architecture, not a claim that every listed backend or runtime feature is production-complete.

## Start here

| Need | Canonical source |
|---|---|
| Product overview | [README](README.md) |
| First build and workflows | [Getting Started](GETTING_STARTED.md) |
| System boundaries | [Architecture](ARCHITECTURE.md) |
| Language and source-file contract | [Language specification](LANGUAGE.md) |
| Interactive module catalogue | [Control Center](control-center/index.html) · [catalog data](control-center/catalog.json) |
| Knowledge navigation | [Knowledge graph](.knowledge/graph.json) |
| Verification | [Repository verification](scripts/verify-all.sh) · [CI workflows](.github/workflows) |

## The execution spine

The central path is intentionally shown as one readable chain. Studio and CLI are two operator surfaces over the same language services; neither is a separate language implementation.

```mermaid
flowchart LR
    A["Reaper Studio / CLI"] --> B[".rpr source"]
    B --> C["Flow frontend"]
    C --> D["Meaning / semantic core"]
    D --> E["FlowIR + verifier"]
    E --> F["Lowering + target packs"]
    F --> G["Reference runtime + stdlib"]
    G --> H["Conformance + tests"]
    H --> I["Applications / release"]
```

| Stage | Source of truth | Responsibility |
|---|---|---|
| Authoring | [Studio](reaper_desktop.py) · [CLI and runtime entry points](reaper) | Edit, inspect, check and execute projects through shared services. |
| Language input | [Language sources](language) · [`.rpr` applications](applications) | Preserve the readable project and source contract. |
| Frontend | [Compiler source](src) | Lexing, parsing, source recovery and syntax diagnostics. |
| Semantic layer | [Semantic implementation](src) | Symbols, types, scopes, effects and stable diagnostics. |
| Intermediate representation | [FlowIR and verifier source](src) | Type-checked lowering boundary and explicit invariants. |
| Target generation | [Backend packs](backend) · [targets](targets) | Platform and ABI-specific lowering; unsupported operations must fail explicitly. |
| Execution | [Reference runtime](reaper) · [standard library](stdlib) | Runtime semantics and reusable language services. |
| Proof of compatibility | [Conformance corpus](conformance) · [tests](tests) | Golden, negative and differential checks across supported surfaces. |
| Product surface | [Applications](applications) · [Frameworks](frameworks) | Real projects and reusable domain capabilities built on the language. |

## Module constellation

The existing [Control Center catalogue](control-center/catalog.json) remains the source of truth for the full component inventory, source paths and maturity labels. Its groups form the following product view:

| Layer | What it connects |
|---|---|
| Applications | Studio Experience, VHS Foundry, OMNI and the Reaper Applet Deck. |
| Product core | Studio, frontend, semantic core, FlowIR, backends, runtime, CLI/REPL, LSP, DAP and project APIs. |
| Frameworks | Versioned framework manifests and the canonical language specification. |
| Native and platform surfaces | Backend packs, targets, runtime and platform-specific contracts. |
| Quality | Conformance corpus, tests, repository verification and CI workflows. |
| Design | Studio identity, tokens and architecture artwork. |

## Integration contracts

- **One semantic authority:** CLI, Studio, LSP and build tooling must consume the same language services and diagnostic identities.
- **One checked intermediate boundary:** a backend may only lower operations represented and validated by the supported FlowIR contract.
- **Explicit capability limits:** target packs must report unsupported constructs; they must not silently emulate or discard them.
- **Runtime compatibility:** the reference runtime and standard library are checked against the conformance corpus.
- **Application traceability:** each `.rpr` project should point to its manifest, dependencies, test profile and generated artifacts.
- **Safe automation:** RVoid or other assistants may propose changes, but writing files or launching commands remains behind explicit operator approval.

## Verification route

1. Run the repository's [verification entry point](scripts/verify-all.sh).
2. Validate the [Control Center catalogue](control-center/validate.py).
3. Run the supported compiler/runtime checks described in [Getting Started](GETTING_STARTED.md).
4. Treat [CI](https://github.com/Ivan-VHS/Reaper/actions) as the authoritative recorded result for the commit under review.

## Maturity semantics

The Control Center labels remain authoritative: **primary** means a designated main implementation, **host** means a host-side application surface, **partial** means incomplete or in-progress, **docs** means a contract or documentation artefact, and **tool** means an engineering utility. A path, manifest or diagram edge is not runtime evidence by itself.

---
*Atlas schema: v1 · Repository: `Ivan-VHS/Reaper` · Updated: 2026-12-27*
