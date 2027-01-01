# Reaper 2027 Language Quality Standard

**Status:** normative quality target and evidence ledger  
**Baseline:** `main` at `8cd83ced6f7f27aa7ddeff211c85e640c01871ff` · 19 December 2026  
**Target horizon:** 2027  
**Owner:** Reaper Language Engineering

## 1. Purpose

This standard translates the 300 qualities in the 2027 language brief into engineering outcomes for the whole Reaper language platform: source syntax, semantic core, type/effect model, AST/IR, compiler passes, reference runtime, VM, native subsets, standard library, tooling, Studio, LSP/DAP, packaging, documentation and CI.

The 300 descriptors are not 300 marketing claims. Each descriptor is an individually tracked requirement linked to one of six acceptance gates and assigned an evidence-based maturity state. The registry is machine-readable in [`language/reaper-2027-standard.v1.json`](../language/reaper-2027-standard.v1.json); its contract is [`schemas/reaper-language-quality-standard.v1.schema.json`](../schemas/reaper-language-quality-standard.v1.schema.json).

## 2. Maturity rules — no decorative completion

| State | Meaning | What qualifies |
|---|---|---|
| `verified` | Verified for a declared scope | Integrated implementation, positive/negative/boundary tests, fresh CI evidence, exact commit, command and target matrix. |
| `partial` | Partially implemented | A bounded implementation or contract exists, but gaps/parity/target coverage are documented. |
| `planned` | Not yet demonstrated | A proposal, parser token, design note or catalogue entry alone is not implementation. |
| `non-goal` | Literal guarantee rejected | Absolute promises such as “zero bugs”, “unbreakable” or “forever current” are replaced by measurable SLOs and explicit support boundaries. |

The initial classification is **204 partial, 88 planned, 8 non-goal and 0 verified** out of 300. The first baseline deliberately creates **no `verified` adjective-level claims**. Existing subsystems do have tests and CI, but they do not prove each adjective across every Reaper feature, runtime and backend. A narrower feature may be verified by its own test suite without upgrading its entire quality adjective.

## 3. Six acceptance gates

| Gate | Scope | Baseline | Required evidence |
|---|---|---|---|
| GATE-SEC | Safety, reliability, predictability (1–50) | Partial | Semantic/conformance tests, diagnostics, resource bounds, capability denial, deterministic replay and a defensible memory model. |
| GATE-ERG | Ergonomics and expressiveness (51–100) | Partial | Formatter idempotence, AST/syntax goldens, executable examples, clear diagnostics and coherent composition. |
| GATE-PERF | Performance and hardware (101–150) | Partial | Reproducible benchmarks for latency, throughput, memory, allocation and energy; race/bounds tests; target-specific hardware evidence. |
| GATE-AI | AI-native tooling (151–200) | Partial | Versioned AST/IR/source maps, LSP/DAP contracts, safe code actions, deterministic builds and the same verification gates for generated changes. |
| GATE-ECO | Ecosystem and lifecycle (201–250) | Partial | Clean install/build, compatibility and migration contracts, localization, dependency provenance, offline workflows and reviewable changes. |
| GATE-FUT | Future concepts and human trust (251–300) | Planned | Formal semantics, unknown/error states, privacy/threat review, simulation/property tests and end-to-end adapters for advanced models. |

The detailed interpretation, current evidence anchors and concrete gate for each group live in the registry. The anchors identify where to work and what to run; they do not themselves certify completion.

## 4. Baseline findings from the repository

The existing project is substantial and must be evolved without confusing implementation layers:

- **Language core:** Flow composition via `::`, parser, semantic checks, stable diagnostics, conformance seed corpus and a Python reference execution path exist.
- **Execution surfaces:** tree-walk and bytecode VM are established compatibility surfaces; tests must continue to compare observable behavior.
- **Compiler:** typed IR and C17/native lowering exist as bounded subsets. Native compilation is not yet full source-language parity or a general-purpose machine-code backend.
- **Types and contracts:** conservative static analysis and selected typed contracts exist; this is not yet a whole-program proof system or a memory-safe-by-construction ownership model.
- **Tooling:** CLI, Studio, LSP and DAP are present with different maturity levels. Presence of a protocol server does not mean complete cross-file semantic intelligence or safe AI-agent autonomy.
- **Performance and hardware:** resource quotas, native APIs and target contracts exist, but GPU/NPU, real-time, cluster, energy and cross-architecture performance claims need target-specific measurements.
- **Advanced models:** probabilistic, distributed, privacy and future-facing concepts have specifications or bounded foundations; a specification is not a production runtime.

These boundaries are also reflected in [Feature Matrix](FEATURES.md), [Semantic Core](REAPER_SEMANTIC_CORE_V1.md), [Compiler Pipeline](COMPILER_PIPELINE_V1.md) and [Conformance Corpus](../conformance/README.md).

## 5. Implementation doctrine

1. **One semantic authority.** The Semantic Core defines language behavior. Frontends, tree-walk, VM, typed IR, native backends, LSP and DAP must not silently invent different meanings.
2. **Every compiler pass is a contract.** Declare preconditions, preserved invariants, typed failures and an executed post-verifier. Keep source spans and provenance through lowering.
3. **Safety is opt-out only where justified.** Effects, FFI, filesystem, process, network, native loading and hardware access require explicit capability contracts and fail closed when authorization or an adapter is absent.
4. **Resource bounds are observable.** Steps, recursion/calls, collection/text size, heap and handles must have explicit budgets, stable errors and boundary tests.
5. **Determinism is specified.** Fix evaluation order, canonical serialization, stable ordering, reproducible builds and replay semantics; never let random seeds alter semantic acceptance.
6. **Performance claims are measured.** Publish input corpus, compiler flags, target, CPU/OS, warm-up, sample count and percentile methodology. Avoid unqualified “instant”, “zero-copy” or energy claims.
7. **AI is an untrusted contributor.** Generated source is parsed, analyzed, reviewed and tested like human source. The language server must expose structured diagnostics and source ranges, not conversational assurances.
8. **Compatibility is deliberate.** Version syntax, AST/IR, package metadata, ABI and diagnostics; record migrations and reject unknown versions instead of guessing.
9. **Human ergonomics are measurable.** Keep examples short, formatter stable, errors actionable, documentation coherent and Studio workflows keyboard-accessible.
10. **Advanced models must remain honest.** Probabilistic, Bayesian, CRDT, privacy-preserving and distributed constructs need explicit uncertainty, consistency, threat and failure semantics before executable promotion.

## 6. Scope and ownership boundaries

Reaper owns language grammar, semantics, compiler policy, typed IR, reference runtime, language tools and general application logic. Bounded native mechanisms and target-specific host operations remain behind the Reaper/Pytyliki boundary. Duck owns OS/kernel implementation; Reaper owns target contracts and compiler interfaces. VentuSample owns audio DSP/rendering. OPlague owns read-only device evidence. Do not duplicate delegated implementations in Reaper merely to make the repository appear self-contained.

The standard applies to all Reaper-owned artifacts, not just the parser: source modules, compiler passes, runtimes, standard library, examples, tests, APIs, tools, packages, editor integrations, docs, build scripts and CI. Each subsystem inherits its relevant acceptance gate and must retain its own ownership and compatibility boundary.

## 7. Conformance and CI

The dedicated workflow `Reaper 2027 Language Quality Standard` checks:

- exactly 300 unique requirement IDs;
- exactly 50 descriptors in each of the six categories;
- every descriptor maps to an existing acceptance gate and a known maturity state;
- all source and verification evidence paths referenced by gates exist;
- a future `verified` record cannot be added without a separate evidence record.

This is a **registry-integrity check**, not a proof that all 300 qualities are implemented. Feature-level verification still requires the executable tests, CI, benchmarks and target evidence defined by each gate.

Run the same registry check locally with:

```sh
node -e "const fs=require('node:fs'); const r=JSON.parse(fs.readFileSync('language/reaper-2027-standard.v1.json')); const c={}; for(const x of r.requirements)c[x.category]=(c[x.category]||0)+1; if(r.requirements.length!==300 || Object.values(c).some(n=>n!==50)) process.exit(1); console.log(c)"
```

## 8. Non-promises and engineering translation

“Bug-free”, “zero-error”, “unbreakable”, “flawless” and “forever current” are not literal engineering guarantees. They are represented as `non-goal` and should be replaced with measurable defect SLOs, regression coverage, recovery bounds, supported-version policy and update cadence. “Quantum-ready”, GPU/NPU, hard real-time, differential privacy, CRDT and self-healing are not considered supported because their names appear in a catalogue or design document.

**The intended outcome:** Reaper should become safer without becoming ceremonial, expressive without becoming ambiguous, faster without hiding hardware costs, AI-friendly without trusting generated output, and future-facing without sacrificing evidence or human readability.
