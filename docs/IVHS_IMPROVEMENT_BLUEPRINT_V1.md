# Reaper — one verified compiler spine around G_core

> Version: 1.0.0  
> Date: 2026-12-02  
> Status: compiler architecture proposal  
> Normative semantics: Reaper Semantic Core v1 and its versioned conformance corpus

## 1. Target

Unify the parser, reference execution, bytecode VM and experimental native compiler paths around one canonical, typed and verified intermediate representation: G_core.

The Semantic Core remains the authority for language behavior. Neither a runtime implementation nor an experimental backend may silently redefine it.

## 2. Compiler spine

~~~text
Source -> Tokens -> AST -> HIR -> MIR/SSA -> G_core
       -> Verified G_core -> Backend
~~~

Each stage preserves source identity and spans. Diagnostics map an IR node back to the original source range and, where available, macro/expansion provenance.

- **AST:** syntax only; no implicit semantic authority.
- **HIR:** resolved names, explicit types, control/effect structure and source locations.
- **MIR/SSA:** explicit control-flow graph, basic blocks, block parameters/phi values, typed operations and dominance-correct definitions.
- **G_core:** stable canonical operations, explicit effects/capabilities, memory ordering and checked numeric semantics.
- **Verifier:** checks structural well-formedness and declared invariants before any backend consumes the graph.
- **Backend:** bytecode VM first; additional backends preserve the same verified semantics.

## 3. Core IR invariants

A valid G_core module must satisfy:

1. Every value has one declared type and a unique definition.
2. Every operand dominates its use or is a valid block parameter.
3. Every control-flow edge targets a declared block with type-compatible arguments.
4. Every operation has a versioned signature and explicit overflow, volatility and memory-order semantics.
5. Effects such as file, process, network, clock, device, memory-mapped I/O and native calls are explicit and capability-gated.
6. Every potentially failing operation exposes a typed failure path; no hidden trap becomes an undocumented success.
7. Resource budgets and recursion/collection limits are explicit where execution is bounded.
8. Debug/source spans survive lowering and optimization.

The verifier rejects malformed IR before VM execution or native lowering. Backend code must never repair invalid IR by guessing intent.

## 4. Backend sequencing

The deterministic bytecode VM is the first reference backend for verified G_core. It defines a stable execution format only for the documented language subset.

Native lowering is a separate milestone. The experimental C17/AOT path must not be presented as complete parity, and production tasks must not depend on generated C17 as the authoritative execution route. A backend advances only after differential tests against the VM over the shared conformance corpus.

A future machine-code backend must specify calling convention, register/stack rules, relocation model, exception/unwind behavior, target features and reproducible artifact identity.

## 5. Flow-first language surface

Keep the source language readable and conventional while exposing effects and invariants:

~~~reaper
flow boot_sequence(input: BootInfo) -> Result<BootState, BootError> {
    let memory = validate_memory_map(input.memory_map)
    ensure memory.is_non_overlapping
    yield initialize_boot_state(memory)
}
~~~

This is illustrative syntax, not a claim that the example already compiles. Avoid symbol-dense Void-Script experiments as canonical source syntax. Syntax sugar is accepted only when its lowering to G_core is unambiguous and conformance-tested.

## 6. Differential conformance

For every Semantic Core feature, provide:

- accepted source fixture and expected typed IR;
- canonical verified G_core fixture;
- expected VM result, diagnostic or typed error;
- negative fixtures for wrong types, invalid control flow and forbidden effects;
- deterministic replay and resource-boundary tests.

The reference runtime remains a migration oracle only while required for parity. Do not add new permanent Python/JavaScript runtime dependencies. Retire a legacy path only after the native Reaper/Pytyliki replacement passes the same corpus and preserves diagnostics, source spans and error semantics.

## 7. Acceptance criteria

The compiler spine is implemented only when one source fixture traverses every declared stage, the verifier rejects invalid IR, the VM consumes only verified modules, and the same conformance corpus compares all supported backends. Self-hosting remains a separate milestone requiring a Reaper-built compiler to rebuild itself with reproducible output.
