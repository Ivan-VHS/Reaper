# Reaper Language Foundations v1

**Contract:** `reaper.language-foundations/v1`  
**Primary owner:** Reaper language engineering  
**Native implementation anchor:** C17  
**Status:** bounded algorithms and descriptor-level contracts; not a declaration that every listed language concept is a production parser, VM, or native-backend feature.

## Purpose

This increment consolidates reusable foundations behind the language concepts in the 2026-12-11 request. It deliberately extends the existing Reaper semantic core instead of introducing a parallel grammar or assigning new meanings to reserved tokens.

The current `.rpr` source grammar remains authoritative. This change does not make catalog-only words such as `match`, `enum`, `trait`, `async`, `await`, `comptime`, `unsafe`, or typed declaration forms executable syntax. New syntax requires a versioned grammar, lexer/parser, AST, typed IR, diagnostics, formatter, editor support and conformance updates together.

## Delivered mechanisms

### Formal grammar analysis

The C17 API in `include/reaper/language_foundations.h` and `src/language_foundations.c` accepts a bounded context-free grammar with indexed terminals/nonterminals and productions. It validates the grammar, computes nullable/FIRST/FOLLOW sets, detects left recursion (including recursion through nullable prefixes) and reports LL(1) prediction-set conflicts.

The production model can represent BNF directly. Epsilon is an empty right-hand side. EBNF repetition, optionality and grouping must be lowered into fresh nonterminals before analysis. Context-sensitive grammars are not treated as CFGs; they need an explicitly different recognizer and resource contract.

An LL(1) conflict is a useful predictive-parser diagnostic, not a proof that a grammar is ambiguous. General CFG ambiguity is undecidable.

### Type relations and unification

`selfhost/language_frontier.rpr` introduces bounded first-order type descriptors with variables, atoms and type constructors. Unification applies substitutions, recursively unifies matching constructors and uses an occurs-check to reject infinite types. The type relation layer supports nominal subtype edges and covariant, contravariant and invariant checks.

This is not yet Hindley–Milner inference for arbitrary Reaper programs, higher-kinded unification, dependent type checking, impredicative polymorphism, GADT refinement, or a production monomorphizing backend. Existing `type_system.rpr` and `generic_types.rpr` contracts remain the source of their own current supported subsets.

### Effects, ownership and borrowing

The frontier module delegates effect/capability checks to `selfhost/effects.rpr` and borrowing checks to `selfhost/ownership.rpr`. The C17 API also provides bounded set-inclusion and overlap checks. These validate declarations; they do not grant OS capabilities, map physical memory, or make the production VM enforce a borrow checker.

### Bounded model checking

A Reaper-native breadth-first reachability checker validates a finite state/transition graph, finds reachable forbidden states, reports when the supplied graph has been exhausted, and returns `INCONCLUSIVE` when its step budget is exhausted before exploration completes.

`SAFE_BOUNDED` means the supplied finite reachable graph was exhausted under the declared transition relation. It is not a claim about arbitrary programs or an unbounded state space.

## Soundness boundaries

- The halting problem and Rice's theorem rule out a total algorithm that decides those properties for all arbitrary programs. Bounded exploration, restricted languages, conservative static analysis and user-provided proofs remain useful.
- General CFG ambiguity has no complete decision procedure. FIRST/FOLLOW and LL(1) conflict analysis are finite grammar algorithms, not a general ambiguity oracle.
- Turing completeness is a statement about expressive power, not an optimization guarantee and not a way around undecidability.
- Zero-cost abstractions require evidence from optimized generated code and target benchmarks. A descriptor or frontend contract alone cannot prove zero overhead.
- Ownership descriptors, session-type-like protocols, algebraic effects, continuations, macros, reflection, CTFE, differentiable/quantum/probabilistic/reversible execution and advanced type features need separate executable semantics, backend support and conformance before they can be advertised as shipped.
- Reaper semantics must stay independent of OS services. Native mechanisms and target-specific execution remain behind explicit ABI/capability contracts.

## Verification

The C17 tests cover grammar validation, nullable/FIRST/FOLLOW, left recursion, LL(1) conflicts, variance, effect inclusion, and mutable/shared borrow conflicts. The Reaper conformance module covers unification and occurs-check, variance, grammar validation, finite-state reachability, budget exhaustion, effect/ownership delegation and decidability boundaries.

A green test suite proves only the exercised contract. It does not certify whole-language soundness, backend parity, self-hosting closure, performance leadership or support for every feature named in the request.
