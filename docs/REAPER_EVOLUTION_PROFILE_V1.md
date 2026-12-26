# Reaper Evolution Profile v1

**Status:** versioned capability inventory and evolution contract  
**Machine-readable profile:** [`reaper/evolution_profile.v1.json`](../reaper/evolution_profile.v1.json)    
**Runnable contract example:** [`examples/language_evolution_contracts.rpr`](../examples/language_evolution_contracts.rpr) · [Russian contract notes](REAPER_LANGUAGE_EVOLUTION_CONTRACTS_V1_RU.md)  
**CLI:** `python -m reaper --language-capabilities` and `python -m reaper --language-capability QUERY`  
**Normative language authority:** [Language Canon v1](LANGUAGE_CANON.md)

## Purpose

The requested qualities describe several different things: language semantics, compiler properties, runtime behavior, deployment architecture, developer tooling, release maturity, visual identity and research goals. Reaper makes these qualities visible through one evidence-backed capability profile instead of turning every adjective into a keyword or an unsupported marketing promise.

The profile covers the supplied vocabulary by grouping related qualities into engineering dimensions: modernity and evolution; concise syntax; types and contracts; effects, security and privacy; bounded memory and resources; execution and optimization; concurrency and reactive flow; data and streams; distributed systems; portability and hardware; verification and observability; AI integration; advanced hardware research; developer lifecycle; human factors; sustainability and governance; programming paradigms; mathematical and algorithmic models; and visual presentation.

## Core rule: one language, selectable capabilities

Reaper keeps one canonical grammar and semantic core. The existing `.rpr` surface, source spans, pipeline operator `::`, evaluation rules and runtime safety boundaries remain governed by [Language Canon v1](LANGUAGE_CANON.md). A profile or adapter may select a supported spelling or target, but it must normalize to the same canonical AST and IR.

The adjective list contains mutually exclusive or context-dependent pairs. Reaper therefore treats them as explicit choices rather than simultaneous global promises:

| Dimension | Reaper rule |
|---|---|
| Static, dynamic, inferred and strict typing | Select a typing policy at a boundary. The current analyzer is conservative and leaves unknown host values as `Any`; full static soundness is not claimed. |
| Synchronous, asynchronous, parallel and reactive | Select the execution model per API/task. Cancellation, ownership, ordering and backpressure must be specified. |
| Centralized, decentralized and distributed | Select a deployment topology. Network effects, consistency, retries and failure domains remain explicit. |
| Deterministic and stochastic | Keep deterministic core operations separate from explicitly seeded or externally sourced probabilistic operations. |
| Anonymous, pseudonymous and auditable | Preserve privacy by default. Audit provenance does not imply permission to identify a person. |
| Minimal and expressive | Keep the grammatical spine small; place domain breadth in types, modules, libraries and adapters. |
| Classic, retro, modern and experimental | Treat visual style and release maturity as presentation/release choices, never as semantic modes. |

## Capability maturity

Every capability in the machine-readable profile has a stable ID, a maturity state, a concrete mechanism, evidence or a design reference, and a scope boundary.

| Status | Meaning |
|---|---|
| `implemented` | Executable or test-backed in the named surface and only within that scope. |
| `partial` | A real implementation exists, but language, backend, host or target coverage is incomplete. |
| `specified` | A versioned design exists; it is not necessarily executable. |
| `planned` | Accepted direction without a complete implementation. |
| `research` | Exploratory work only; no production capability is claimed. |
| `host_concern` | Belongs to an IDE, workflow, deployment or governance layer, not the language core. |

A registry entry never promotes a reserved token into grammar or makes an incomplete backend executable. Native support requires parser, typed representation, verifier, diagnostics, tests and target evidence. A passing test proves only its tested cases.

## What the profile makes explicit today

The current repository provides a meaningful base:

- A canonical `::` data-flow operator and a versioned grammar/semantic authority.
- A Python reference runtime with tree-walk and bytecode VM execution paths and bounded resource controls.
- Conservative static analysis, stable source diagnostics, language-service and debug-adapter surfaces.
- Explicit host-effect and capability boundaries, opt-in native FFI and a hash-chained local audit journal.
- A verified native C17 compilation slice and selected DAK/DABI64 toolchain components, both with clearly bounded coverage.
- Host-side typed channels and actor supervision utilities; these do not yet establish general source-level async or native multicore parity.

The machine-readable profile identifies the concrete evidence paths and maturity for each entry. It deliberately does not claim hard real-time behavior, universal native parity, complete ownership checking, full async syntax, cloud-native distribution, sentient/self-learning behavior, quantum/photonic execution, carbon neutrality or absolute security.

## Excluded and carefully bounded claims

Some submitted terms should not become language capabilities:

1. **Infinite, limitless or eternal.** Real programs consume finite time, memory, energy and external resources. Reaper makes budgets explicit instead.
2. **Deanonymization.** Reaper does not add a primitive that reverses anonymity or infers a person's identity. Any exceptional identity disclosure belongs to a separately governed external system.
3. **Self-learning, emotional or empathetic runtime.** AI integrations are external services. Their output is untrusted data, not language authority or proof of sentience.
4. **Quantum, photonic or bionic execution.** These remain research directions until a named backend, hardware target, conformance suite and reproducible measurements exist.
5. **Perfect safety, universal certification or patentability.** These require independent evidence, certification bodies or legal processes; they cannot be asserted by a compiler.
6. **Alpha, beta, prototype and production-ready.** These describe a specific component or release, not a permanent semantic property.
7. **Git workflow verbs.** Branching, committing, rebasing, merging, pushing and deploying are authenticated developer-tool operations, not implicit language keywords or ambient source effects.

## Explicit profile discovery

The complete profile is discoverable in the installed CLI:

```sh
python -m reaper --language-capabilities
python -m reaper --language-capability effects
python -m reaper --language-capability native
python -m reaper --language-capability квантовый
```

The first command emits the versioned catalogue and maturity counts as JSON. The lookup command searches IDs, capability names, mechanisms, scopes, dimension names and Russian trait labels. These commands are inspection-only: they do not execute project code, request network access or activate capabilities.

## Source-syntax policy

This profile does not silently add new source keywords. In particular, do not copy the entire adjective list into `.rpr` as decoration. New source syntax must satisfy [Expressive Precision](EXPRESSIVE_PRECISION_SYNTAX_V1.md), be versioned in the canon, normalize to the canonical AST/IR, and pass positive/negative parser tests, type/effect checks, verifier tests, runtime conformance and backend gates.

A future project manifest may select a named capability profile (for example, `systems`, `server`, `embedded` or `research`). Such a manifest remains configuration metadata until its schema, CLI behavior and build integration are explicitly implemented. The capability inventory is available now; unimplemented profile switching is not implied.

## Acceptance gates for future additions

A new capability can move to `implemented` only when it has:

1. A stable capability ID and a single semantic owner.
2. A precise contract for types, effects, ordering, memory and failure.
3. Positive and negative conformance cases, including resource and boundary cases.
4. A canonical AST/IR representation or an explicit declaration that it is host-only.
5. Verified implementation and backend/target scope.
6. Stable diagnostics and source provenance where applicable.
7. Documentation, CLI/editor visibility and CI evidence.
8. A migration and compatibility note when source or behavior changes.

The profile is an engineering dashboard and contract map—not a promise that every listed research direction is already shipped.
