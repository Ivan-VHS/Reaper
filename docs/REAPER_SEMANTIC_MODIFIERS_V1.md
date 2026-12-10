# Reaper Semantic Declaration Modifiers v1

**Contract:** `reaper.semantic-modifiers.v1`  
**Status:** specified only; not accepted by the current `.rpr` parser  
**Canonical owner:** Reaper  
**Machine-readable registry:** [`language/semantic_modifiers.v1.json`](../language/semantic_modifiers.v1.json)  
**Normative parent:** [Reaper Language Canon v1](LANGUAGE_CANON.md)

## 1. Purpose

Semantic modifiers are declaration-level transforms. They do more than decorate a function or class name: each modifier contributes a typed execution, verification, capability, ownership, ABI or lifecycle contract to the declaration.

The intended analogy is musical swing: the underlying notes remain the same, but the performance envelope changes. In Reaper, the function/class body remains the source of its computation, while a verified modifier stack changes the rules around admission, execution, result handling and teardown.

A modifier is therefore **not**:
- an arbitrary annotation ignored by the compiler;
- a runtime privilege or capability grant;
- a textual synonym for another keyword;
- an optimizer promise that bypasses semantic checks;
- permission for a backend to invent its own meaning.

Every modifier has one canonical contract ID, allowed declaration targets, verifier requirements and lifecycle/effect requirements.

## 2. Canonical vocabulary

Canonical source spellings are lowercase ASCII, consistent with Reaper's source policy. The display spellings supplied by the author are normalized as follows:

| Display spelling | Canonical source spelling |
|---|---|
| Holy | `holy` |
| Sacred | `sacred` |
| Godly | `godly` |
| Heavenly | `heavenly` |
| Celestial | `celestial` |
| Sublime | `sublime` |
| Spiritual | `spiritual` |
| Supernatural | `supernatural` |
| Transcendent | `transcendent` |
| Godlike | `godlike` |
| Deific | `deific` |
| Hallowed | `hallowed` |
| Blessed | `blessed` |
| Consecrated | `consecrated` |
| Saintly | `saintly` |
| Numinous | `numinous` |
| Beatific | `beatific` |
| Ethereal | `ethereal` |
| Exalted | `exalted` |
| Angelic | `angelic` |
| Leaving | `leaving` |
| Exit | `exit` |
| Farewell | `farewell` |
| Divergence | `divergence` |
| Withdrawal | `withdrawal` |
| Retreat | `retreat` |
| Disembarkation | `disembarkation` |
| Evacuation | `evacuation` |
| Relocation | `relocation` |
| Removal | `removal` |
| Exitance | `exitance` |
| Separation | `separation` |
| Parting | `parting` |
| Journey | `journey` |
| Displacement | `displacement` |
| Migration | `migration` |
| Emigration | `emigration` |
| Outbound | `outbound` |
| Setting Off | `setting_off` |
| Taking Leave | `taking_leave` |

No stemming, case folding, fuzzy spelling, word splitting or synonym inference is permitted in canonical source. In particular, the two multiword display labels use the underscore forms above.

## 3. Syntax proposal

A modifier prefix is a whitespace-separated sequence of registered modifier identifiers immediately before a declaration:

```reaper
holy godly blessed craft normalize(value) {
    yield value
}

journey withdrawal angelic craft synchronize(context) {
    # body uses an explicit async/cancellation contract
    yield nothing
}

sacred hallowed class Account {
    # class declaration syntax is a separate language milestone
}
```

Proposed grammar:

```ebnf
modifier-prefix      = modifier-name, { modifier-name } ;
function-declaration = [ modifier-prefix ], "craft", function-header, block ;
class-declaration    = [ modifier-prefix ], "class", class-header, class-body ;
modifier-name        = registered-modifier-identifier ;
```

The lexer should continue to tokenize these spellings as identifiers. The parser recognizes them as modifiers only in declaration-prefix position and only when the sequence is followed by a supported declaration introducer. This preserves their use as ordinary identifiers in all other positions and avoids reserving forty new global keywords.

The current Reaper grammar has executable `craft` declarations but no general `class` declaration. Therefore:
- function-prefix syntax is the first parser/runtime promotion target;
- class-level modifier descriptors are specified here, but cannot be used in executable `.rpr` source until class syntax and a canonical typed class descriptor exist;
- the existing `--[` class-composition marker is not a substitute for a class declaration.

Modifiers may be combined. Duplicate modifiers are errors. Source order is retained for diagnostics, but application order is determined by the compiler's canonical phase order, not by arbitrary source order. Unknown words before a declaration are not silently interpreted as a modifier.

## 4. Sanctity family — callable/type guarantees

These modifiers constrain what a declaration is allowed to do, what can be proven about it, and which transformations are safe.

| Modifier | Contract | Required guarantee |
|---|---|---|
| `holy` | `purity` | No externally observable mutation or I/O/clock/network/process/host effects. |
| `sacred` | `sealed` | No replacement or override outside the defining module/type contract. |
| `godly` | `deterministic` | Equal explicit inputs and context produce equal results and effect traces. |
| `heavenly` | `non_blocking` | No blocking calls; waiting must use an admitted cooperative scheduler. |
| `celestial` | `parallel_safe` | Concurrent calls are race-free and do not depend on unsynchronized shared mutable state. |
| `sublime` | `optimization_candidate` | Optimization/specialization is permitted only after equivalence and effect preservation are proven. |
| `spiritual` | `explicit_context` | Required execution context is passed explicitly; ambient context lookup is forbidden. |
| `supernatural` | `host_adapter_boundary` | External behavior is available only through a registered host adapter and granted capabilities. |
| `transcendent` | `target_independent` | No target-specific intrinsic, layout or ABI dependency is allowed. |
| `godlike` | `reentrant` | Nested/recursive invocation cannot corrupt invocation-local state. |
| `deific` | `const_evaluable` | Compile-time execution is allowed only for compile-time-safe inputs and reachable operations. |
| `hallowed` | `abi_stable` | Exported signature and visible layout are versioned and stable for the declared compatibility window. |
| `blessed` | `contracts_verified` | Preconditions, postconditions and invariants must be checked by the semantic verifier. |
| `consecrated` | `capability_limited` | Only the declaration's explicit, statically granted effect/capability set may be used. |
| `saintly` | `total` | Valid inputs produce a declared result; failure is represented in the result type, not an unmodelled trap. |
| `numinous` | `traceable` | Calls, lifecycle transitions and failures produce structured source-correlated trace events. |
| `beatific` | `idempotent` | Repeating the same call does not compound externally observable effects. |
| `ethereal` | `allocation_free` | No managed or host heap allocation occurs on the execution path. |
| `exalted` | `inline_candidate` | Inlining is permitted when target, code-size and semantic checks allow it; it is not guaranteed. |
| `angelic` | `failure_atomic` | A failed operation cannot expose partially committed state. |

For a class target, a modifier applies to the class descriptor and the members/instances covered by that contract. It does not silently synthesize constructors, locks, allocators, capabilities or ABI layouts.

## 5. Departure family — lifecycle and control-flow transforms

These modifiers govern how a callable or resource-bearing type enters, transfers, cancels, completes or leaves an execution/lifetime context.

| Modifier | Contract | Required guarantee |
|---|---|---|
| `leaving` | `once` | Single-use callable; invocation capability is atomically consumed before the body starts. |
| `exit` | `process_exit` | Requests process termination through the explicit `process.exit` capability; the modifier grants nothing by itself. |
| `farewell` | `graceful_close` | Stop admission, flush required state, run close hooks and report close status. |
| `divergence` | `noreturn` | No reachable normal-return path is permitted. |
| `withdrawal` | `cancellable` | Uses an explicit cancellation context and defines a cancellation-safe terminal result. |
| `retreat` | `rollback_on_failure` | Runs inside a transaction boundary and restores prior state on failure. |
| `disembarkation` | `detach_child_task` | Detaches a child task only with an explicit supervisor/ownership policy. |
| `evacuation` | `drain_before_close` | Drains admitted work and owned queues/resources before close completes. |
| `relocation` | `transfer_ownership` | Transfers exclusive ownership to a named destination; the source handle becomes invalid. |
| `removal` | `dispose_owned_resource` | Explicitly disposes an owned resource and records its terminal state. |
| `exitance` | `unwind_scope` | Leaves the current function/scope through the language unwinder and runs cleanup exactly once. |
| `separation` | `detach_borrow` | Ends a borrow/attachment and invalidates dependent views. |
| `parting` | `split_ownership` | Splits one owned aggregate into disjoint, verifier-checked ownership handles. |
| `journey` | `async_callable` | Returns a typed task/future handle rather than blocking the caller. |
| `displacement` | `move_storage_region` | Moves a value between declared storage regions without silent cloning or lifetime extension. |
| `migration` | `schema_migration` | Performs a versioned data/type migration with explicit source/destination schemas. |
| `emigration` | `module_unload` | Unloads a module only after calls, resources and exported references reach quiescence. |
| `outbound` | `outbound_message` | Sends a typed message through an explicit channel/port and reports delivery or failure. |
| `setting_off` | `spawn_task` | Starts a task on an explicit scheduler/supervisor and returns its handle. |
| `taking_leave` | `defer_scope_exit` | Registers cleanup for every normal or exceptional scope exit, exactly once. |

The terms are deliberately not treated as free synonyms. For example, `journey` creates an asynchronous callable contract, while `setting_off` starts a task; `farewell` defines graceful close, while `taking_leave` registers deferred cleanup; `exit` requests process termination, while `exitance` unwinds a language scope.

## 6. Composition and execution model

A modifier stack is normalized into a typed `ModifierSet` attached to the canonical declaration descriptor. Backends must never reinterpret raw source words independently.

The canonical call/lifecycle pipeline is:

1. **Declaration validation** — resolve names, targets, duplicates and incompatible modifier combinations.
2. **Contract verification** — purity, determinism, totality, idempotence, ABI and allocation constraints.
3. **Capability admission** — validate the explicit grants needed by host/lifecycle operations; modifiers never create grants.
4. **Lifecycle admission** — check single-use, cancellation, ownership and closed/disposed states.
5. **Execution preparation** — establish transaction, context, scheduler or tracing state as required.
6. **Body execution** — run the original function body under the verified contract.
7. **Result and commit** — validate the result, commit or roll back transactional state, and complete task/message delivery.
8. **Teardown** — unwind scopes, run deferred cleanup and finalize owned resources exactly once.
9. **Trace completion** — emit structured completion/failure events when requested.

The implementation must reject conflicting stacks before execution. Examples include:
- `holy outbound craft ...`: purity conflicts with an outbound message effect;
- `divergence journey craft ...`: a non-returning callable cannot satisfy the normal task-result contract without a separately specified never-completing task type;
- `leaving setting_off craft ...`: a one-shot task factory needs an explicit policy for whether the one-shot capability is consumed before or after successful task admission;
- `ethereal craft ...`: rejected if any reachable path allocates, including hidden runtime or host allocations.

The conflict checker is data-driven from each modifier's required/forbidden effects, target constraints and lifecycle states. A compiler must not maintain backend-specific ad-hoc interpretations.

## 7. Class and function boundaries

The same registry serves function and class declarations, but applicability is explicit per modifier. Function modifiers constrain invocation. Class modifiers constrain the type descriptor, its construction, public layout, methods and owned instance lifecycle.

Class support requires a canonical class AST/typed descriptor, construction/destruction rules, method dispatch, inheritance/composition policy, field ownership and layout contracts. Until those exist, class examples in this document are design examples only. The current parser's backend class-composition marker does not establish first-class class declarations.

## 8. Machine-readable registry and diagnostics

The registry is `language/semantic_modifiers.v1.json`. Every record contains:
- canonical spelling and family;
- stable semantic contract ID;
- allowed targets;
- a normative meaning;
- implementation status and the compiler phase responsible for enforcement.

Planned diagnostic families:
- `RPR-MOD-E001` — unknown modifier in modifier-prefix position;
- `RPR-MOD-E002` — duplicate modifier;
- `RPR-MOD-E003` — modifier not valid for declaration target;
- `RPR-MOD-E004` — conflicting effect/lifecycle requirements;
- `RPR-MOD-E005` — modifier contract cannot be proven;
- `RPR-MOD-E006` — required capability/context/scheduler/ownership contract is missing.

Diagnostics must carry the modifier token's source span and the declaration span. The exact numeric suffixes are reserved by this proposal and must be frozen before implementation.

## 9. Promotion gates

This contract remains specified-only until all applicable gates pass:

1. Versioned grammar/profile entry and lexer/parser positive, negative, duplicate, unknown and malformed-prefix tests.
2. Canonical AST and typed `ModifierSet` schema with full source provenance.
3. Semantic/effect/capability/lifecycle verifier and deterministic conflict matrix.
4. Tree-walk and VM parity tests for every executable modifier.
5. Native C17 lowering or explicit pre-execution rejection for every modifier/target combination.
6. Ownership, cancellation, task, unwind, disposal, migration and module-quiescence tests for departure modifiers.
7. Formatter, LSP semantic tokens, hover/completion, diagnostics and source-map support.
8. Feature registry and language canon synchronization.

A token-catalog entry, syntax example, documentation page or lexer recognition is not proof of executable support. Until these gates pass, the existing `implemented-v1` grammar and runtime behavior remain unchanged.
