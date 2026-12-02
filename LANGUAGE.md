# Reaper language — quick reference

**Normative specification:** [Reaper Language Canon v1](docs/LANGUAGE_CANON.md)  
**Machine-readable contract:** [language/language-canon.v1.json](language/language-canon.v1.json)

Reaper is one language with one semantic core. The canonical source extension is `.rpr`; the canonical flow operator is `::`. The Russian МОСТ layer supplies exact aliases for the same Reaper tokens and does not create a second grammar.

## Core syntax

| Syntax | Meaning |
|---|---|
| `craft name(args) { ... }` | Function |
| `make name := value` | Immutable binding |
| `vary name := value` | Mutable binding |
| `change name := value` | Reassignment |
| `yield value` | Function result |
| `emit value` | Explicit output |
| `when condition { ... } otherwise { ... }` | Conditional |
| `each item in values { ... }` | Iteration |
| `loop while condition { ... }` | Bounded loop |
| `value :: operation(args)` | Pass value as the first argument |

```reaper
craft double(x) {
    yield x * 2
}

make total := [1, 2, 3] :: map(double) :: sum()
emit "total = " ++ text(total)
```

## Expressive syntax contract

Reaper favors concise composition without hidden semantics. The current `::` first-argument flow form remains the canonical pipeline operator; reusable patterns belong in named `craft` functions and standard-library combinators. Localized keyword aliases are explicit exact mappings, not fuzzy spelling rules. Every new syntax form must be specified and tested across the canonical frontend, runtime/VM, diagnostics and editor services before it is described as available. See [Expressive Precision: Syntax Design Rules v1](docs/EXPRESSIVE_PRECISION_SYNTAX_V1.md).

Rules: explicit effects; no implicit file/network/clock access in ordinary expressions; no silent coercion; bounded steps, call depth and collections. See [runtime limits](docs/RUNTIME_PLATFORM.md).\n\n## Static type analysis\n\nThe optional `reaper typecheck program.rpr` command runs conservative type inference over the existing AST. It checks supported numeric and text operators, collection indexes and iteration, mutable bindings, and known call arity. Unknown values at module and host boundaries remain `Any`. This is a first semantic-analysis slice, not yet a complete sound type system with source annotations, user generics, null-flow refinement or exhaustive pattern matching. See [Polyglot capability layer](docs/POLYGLOT_CAPABILITY_LAYER.md) for the capability map and implementation status.

From lowest to highest: `::`, `or`, `and`, comparisons, `++`, `+ -`, `* / // %`, `**`. Exponentiation is right-associative; the other binary operators are left-associative. The word forms `and` and `or` are canonical.

`|>` and `~>` are not pipeline aliases. `->` is not a pipeline operator. C17 lexer/parser recognition of additional spellings does not make those spellings part of the reference language.

## МОСТ

The alias registry contains 54 exact Russian mappings: 21 runtime-supported aliases and 33 lexically reserved aliases. Reserved aliases do not imply parser or runtime support. No stemming, inflection guessing or synonym resolution is performed. See [МОСТ implementation status](docs/MOST_IMPLEMENTATION_STATUS.md) and [alias registry](language/most_keyword_aliases.json).

## Implementation boundary

Lists, `each`, collection pipelines, closures, modules, decimals, `nothing`, dynamic dispatch, async/effects, and arbitrary FFI are deliberately outside this first native slice. The Python runtime remains authoritative for those constructs. The C17 MMIO adapter validates descriptors and capability grants through a host-supplied bus; it does not map physical memory. QCS remains a separate validation frontend. See [Native AOT Compiler](docs/NATIVE_COMPILER.md) and [Hardware Language](docs/HARDWARE_LANGUAGE.md).


## Nijra — operator-geometry notation

Reaper also provides the experimental Nijra front-end for compact mathematical models and explicit proof obligations. Nijra uses the .njr extension and does not change the existing .rpr grammar.

    § nijenhuis.geometry
    ¤ N : End(T(M)) := op⟦X ↦ A · X⟧
    ⊢ torsion(N) ≡ 0
    ¤ P(λ) := N − λ · I

The ASCII spelling is accepted by the same grammar:

    section nijenhuis.geometry
    $N : End(T(M)) := op{ X -> A * X }
    check torsion(N) == 0

Run the native syntax checker with:

    reaper-nijra examples/nijra_nijenhuis.njr

The v0.1 checker validates syntax and bounded source structure only. It does not execute programs, lower Nijra into Reaper IR, or prove torsion/Poisson/Lax identities. See docs/NIJRA_LANGUAGE_SPEC.md for the grammar, limits, operator precedence and staged mathematical semantics.
