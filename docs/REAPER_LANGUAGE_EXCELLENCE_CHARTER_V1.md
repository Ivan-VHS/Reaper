# Reaper Language Excellence Charter v1

**Status:** normative design target; implementation is incremental and evidence-gated  
**Owner:** Reaper language engineering  
**Applies to:** source language, compiler, runtime, standard library, CLI, REPL, diagnostics and Reaper Studio

## Purpose

Reaper should feel direct at the surface and rigorous underneath. Its ambition is not to win a slogan contest. Every claim about speed, simplicity, learning, correctness or native support must be tied to a measurable property and an executable acceptance test.

The charter translates the requested qualities into engineering rules. It does not claim that Reaper is already the fastest language, fully self-learning, or universally superior. Such claims require representative comparisons and repeatable evidence.

## The seven laws

### 1. Speed is measured, not advertised

Optimize the work users actually wait for:

- cold and warm compile time;
- incremental rebuild latency and cache hit rate;
- runtime throughput and tail latency;
- peak memory, allocation count and binary size;
- startup time and tool responsiveness.

Every benchmark records source revision, compiler build, target, flags, machine, input corpus, warm-up policy and variance. Compare equivalent semantics and optimization levels. Performance changes must preserve the semantic conformance corpus. A local win is not a universal ranking.

Compiler hot paths should avoid redundant traversals, unnecessary allocations and repeated parsing. Resource use must remain bounded. Prefer clear fast paths with a verifier and a conservative fallback over opaque "magic" optimization.

### 2. One obvious way to read ordinary code

The everyday language surface stays small and regular:

- a single canonical flow operator: `::`;
- explicit value creation and output;
- consistent function and block forms;
- a small number of predictable type and effect rules;
- no punctuation whose meaning changes secretly by context.

Convenience constructs are allowed when they remove real boilerplate. They must have one documented lowering into the canonical semantic core. Two spellings must not create two subtly different languages.

### 3. Layers hide ceremony, never meaning

Reaper is designed as progressive disclosure:

| Layer | What the programmer sees | Rule |
|---|---|---|
| L0 — semantic core | typed values, operations, effects, contracts and control flow | canonical meaning; stable and testable |
| L1 — standard building blocks | collections, text, files, tasks and common transformations | predictable APIs with explicit failures |
| L2 — concise workflows | readable pipelines and domain-oriented convenience forms | lower to L0/L1 without changing semantics |
| L3 — guided automation | IDE assistance, templates, learned hints and optional generation | opt-in; suggestions remain inspectable |

The second and higher layers should make common work shorter, not make the compiler harder to reason about. Every convenience form needs a desugaring example, source map and diagnostic path back to the authored line. The programmer can always inspect the expanded form.

The current `.rpr` flow style remains the baseline:

```rpr
craft double(value) {
    yield value * 2
}

make values := [1, 2, 3, 4, 5]
make doubled := values :: map(double)
emit doubled
```

Do not add syntax just to make the language appear novel. New syntax must improve clarity enough to justify grammar, tooling, documentation and compatibility costs.

### 4. Correctness is a first-class runtime feature

A correct-looking program is not proof of correctness. Reaper must make the following explicit where the operation requires it:

- types, ownership and lifetimes;
- effects and capabilities for I/O, state, processes, FFI and privileged work;
- overflow, bounds, encoding and resource limits;
- failure modes and recovery behavior;
- determinism, ordering and concurrency guarantees.

Unknown capability or adapter states deny execution by default. Checked arithmetic must never silently wrap. Diagnostics identify the source span, failed condition and next safe action. Unsupported backend behavior must fail clearly rather than quietly falling back to a different semantic model.

### 5. Learning is local, optional and non-semantic

"Auto-learning" is a controlled feedback loop, not an invisible rewrite engine.

The planned Reaper Learning Contract has two independent tracks:

1. **Developer-assistance learning:** learn project-local naming, formatting and workflow preferences from explicit user choices. Present suggestions with examples and confidence; never silently edit source.
2. **Performance learning:** use opt-in local profile data to tune cache behavior, optimization selection and build scheduling. Every selected transformation still passes the same verifier and conformance tests.

Privacy and control rules:

- local-only by default; no source upload or network training;
- explicit opt-in before collecting project-specific learning signals;
- inspect, export, reset and pause controls for learned state;
- per-project and per-target isolation;
- provenance for every recommendation: observed signal, sample count, confidence and compiler version;
- learned state may affect performance strategy, never language meaning or program output.

A learned hint is advice until the user accepts it. A learned optimization is admissible only when its semantic equivalence is independently verified. The model must abstain when evidence is weak.

### 6. Primitive core, powerful composition

"Primitive" means that the foundation has few moving parts, not that Reaper lacks expressive power. Keep the execution core compact, explicit and inspectable. Build higher capabilities from composable primitives with clear ownership and resource costs.

Avoid hidden global state, implicit network access, ambient privileges, surprise allocations in bounded contexts and frameworks that duplicate an existing owner. Prefer static knowledge and compile-time work when it is genuinely cheaper and simpler.

### 7. Bright tools, calm semantics

The language should feel vivid and quick to use through Reaper Studio, the REPL and its diagnostics:

- immediate syntax and type feedback;
- source-linked diagnostics and one-step safe fixes;
- clear execution traces and performance profiles;
- readable examples in the user's selected source profile;
- accessible contrast, keyboard navigation and predictable interaction.

Visual energy belongs in the tools, not in confusing syntax or noisy compiler output. A program's meaning must not depend on editor theme, locale or animation.

## Non-negotiable compiler contract

Every compiler pass declares:

1. accepted input invariant;
2. exact transformation;
3. invariants preserved;
4. typed failure cases;
5. post-verifier and the check that actually runs;
6. source-map preservation;
7. resource and determinism bounds.

A pass that cannot state these items does not enter the default pipeline. The canonical semantic tests remain authoritative across the Python reference runtime and native targets. Parser acceptance alone is never evidence of execution support.

## Scorecard and gates

| Goal | Evidence required before making a strong claim |
|---|---|
| Fast | reproducible compile/runtime benchmarks on named targets and representative corpora |
| Simple | newcomer task tests, syntax consistency review and low-friction examples |
| Clear | diagnostics review, source-map checks and semantic documentation parity |
| Responsible | negative, boundary, overflow, capability and failure-atomicity tests |
| Faithful | cross-backend conformance and stable compatibility tests |
| Auto-learning | opt-in/privacy tests, deterministic replay, provenance and reset/pause tests |
| Powerful but primitive | small semantic core, bounded runtime and compositional standard-library tests |

## Adoption status

This charter is the target contract. It does not by itself implement the learning subsystem, prove global performance superiority, certify every backend or establish full native parity. Each implementation increment must identify its exact changed behavior and fresh test evidence.

The first compiler increment associated with this charter removes an unnecessary optimizer fixed-point round and one temporary buffer for the current topological constant-folding pass. Its correctness and performance claims remain subject to native CI and benchmark evidence.
