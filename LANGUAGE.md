# Reaper language — quick reference

**Normative specification:** [Reaper Language Canon v1](docs/LANGUAGE_CANON.md)  
**Machine-readable contract:** [language/language-canon.v1.json](language/language-canon.v1.json)
**Evolution capability profile:** [Reaper Evolution Profile v1](docs/REAPER_EVOLUTION_PROFILE_V1.md) · [machine-readable inventory](reaper/evolution_profile.v1.json)

Inspect the versioned capability map with `python -m reaper --language-capabilities`; search a capability or Russian trait with `python -m reaper --language-capability QUERY`. Each entry states its maturity, implementation mechanism, evidence and scope limit.

Inspect the versioned capability map with `python -m reaper --language-capabilities`; search a capability or Russian trait with `python -m reaper --language-capability QUERY`. Each entry states its maturity, implementation mechanism, evidence and scope limit.

Reaper is one language with one semantic core. The canonical source extension is `.rpr`; the canonical flow operator is `::`. The Russian МОСТ (`.most`) and Ukrainian КА (`.ka`) profiles supply exact aliases for the same Reaper tokens and do not create separate grammars. Both use the same pinned Unicode XID identifier rules in the Python frontend and C17 lexer; see [Unicode identifier contract](docs/UNICODE_IDENTIFIERS.md).

## Core syntax

| Syntax | Meaning |
|---|---|
| `craft name(args) { ... }` | function |
| `happy craft name(args) { ... }` | function with a truthy-result contract |
| `superhappy craft name(args) { ... }` | function with an exact-true result contract |
| `make name := value` | immutable binding |
| `make name: u32 := value` | immutable fixed-width integer binding (checked) |
| `vary name := value` | mutable binding |
| `vary name: i16 := value` | mutable fixed-width integer binding (checked) |
| `change name := value` | reassignment |
| `yield value` | function result |
| `emit value` | explicit console output |
| `value :: op(args)` | pass value as first argument |
| `match value { case pattern if guard { ... } }` | ordered structural dispatch with arm-local bindings |
| `[a,b] :: map(fn)` | collection flow |
| `subject :: full_match_text(pattern)` | proposed bounded RPS full-text match; design only |

```reaper
craft double(x) {
    yield x * 2
}

make total := [1, 2, 3] :: map(double) :: sum()
emit "total = " ++ text(total)
```

Rules: explicit effects; no implicit file/network/clock access in ordinary expressions; no silent coercion; bounded steps, call depth and collections. See [runtime limits](docs/RUNTIME_PLATFORM.md). The [Reaper Pattern System v1](docs/REAPER_PATTERN_SYSTEM_V1.md) specifies SNOBOL-inspired pattern values, transactional captures, scanning, text replacement and bounded tables; it is a design proposal, not a current runtime feature.\n\n## Static type analysis\n\nThe optional `reaper typecheck program.rpr` command runs conservative type inference over the existing AST. It checks supported numeric and text operators, collection indexes and iteration, mutable bindings, known call arity, declared function signatures, and the current v1 effect contracts. The checker reports direct and transitive effects for known builtins, user-function calls, selected collection callbacks and `::` pipeline calls; JSON output includes per-function declared and inferred effect sets. Unknown values at module and host boundaries remain `Any`. The effect analysis is intentionally partial: unresolved imports and arbitrary dynamic calls are not closed-world proofs, and an `effects(...)` annotation is a requirement contract rather than a capability grant. This remains a conservative semantic-analysis slice, not a complete sound type system with whole-program module inference, null-flow refinement or exhaustive pattern matching. See [Polyglot capability layer](docs/POLYGLOT_CAPABILITY_LAYER.md) for the capability map and implementation status.

From lowest to highest: `::`, `or`, `and`, comparisons, `++`, `+ -`, `* / // %`, `**`. Exponentiation is right-associative; the other binary operators are left-associative. The word forms `and` and `or` are canonical.

`|>` and `~>` are not pipeline aliases. `->` is not a pipeline operator. C17 lexer/parser recognition of additional spellings does not make those spellings part of the reference language.

## Dual-anchor Prism runtime v1

The reference runtime exposes the bounded two-anchor Prism API through ordinary
built-ins: `osnova(...)`, `vtoraya(...)`, `prism(...)`, `saturate(...)`,
`project_slice(...)`, `refract(...)`, `synthesize(...)`, `guard_step(...)`, and the binding,
composition, inspection and rollback helpers. Both anchors are mandatory;
secondary capabilities are explicit Reaper callables. The API is available
through the common interpreter call path for tree-walk and VM execution. This
does not add Prism grammar productions or imply native `.rpr` compiler
lowering. See [Prism Dual-Anchor Runtime v1](docs/PRISM_DUAL_ANCHOR_RUNTIME_V1.md)
and [the executable example](examples/prism_dual_anchor.rpr).

## Backend structural markers — specified

The design contract defines three context-sensitive backend markers: `-` binds a function declaration to a backend target, `:` introduces a typed aggregate/cluster, and `--` prefixes a class-composition stack. Their exact contracts are in [Backend Structural Markers v1](docs/BACKEND_STRUCTURAL_MARKERS_V1.md).

**These forms are design-only and are not accepted by the current parser.** Existing subtraction, type annotations, map separators, collection literals and `::` flow semantics remain unchanged until a versioned grammar and backend conformance release promotes the feature.


## Semantic declaration modifiers — specified

Reaper's modifier proposal defines two composable families: **Sanctity** (purity, determinism, capabilities, ABI and verification contracts) and **Departure** (single-use calls, async tasks, cancellation, ownership transfer, rollback, disposal and scope teardown). Canonical spellings include `holy`, `sacred`, `godly`, `journey`, `retreat`, `migration` and `taking_leave`.

The modifier syntax and all 40 contracts are specified in [Semantic Declaration Modifiers v1](docs/REAPER_SEMANTIC_MODIFIERS_V1.md). **This is a design contract only:** current `.rpr` source does not yet accept modifier prefixes, and class declarations remain a separate implementation milestone.


## МОСТ

МОСТ v1.0 is the stable Russian source profile selected by `.most`: 108 exact aliases, of which 51 are accepted by the current reference grammar and 57 remain lexer-reserved. It supports Unicode identifiers and exact lexical matching only. KA v1.1 is the stable Ukrainian profile selected by `.ka`, with 108 exact aliases (51 accepted by the current reference grammar, 57 reserved) and Unicode identifiers. Both profiles share the same Reaper parser, AST, type rules, semantic IR and runtime. See [МОСТ status](docs/MOST_IMPLEMENTATION_STATUS.md), [МОСТ registry](language/most_keyword_aliases.json), and [KA profile](docs/KA_UKRAINIAN_CODING_PROFILE_V1.md).

## Implementation boundary

The reference runtime supports lists, `each`, collection pipelines, closures, modules, decimals, `nothing`, dynamic dispatch, typed recovery and pattern matching. These constructs are not all supported by the native AOT slice. General language-level async/await and arbitrary unrestricted FFI are not yet shipped. The Python-hosted reference runtime remains the compatibility implementation. The C17 MMIO adapter validates descriptors and capability grants through a host-supplied bus; it does not map physical memory. QCS remains a separate validation frontend. See [Native AOT Compiler](docs/NATIVE_COMPILER.md) and [Hardware Language](docs/HARDWARE_LANGUAGE.md).


## GodRa — operator-geometry notation

Reaper also provides the experimental GodRa front-end for compact mathematical models and explicit proof obligations. GodRa uses the .gdr extension and does not change the existing .rpr grammar.

    § nijenhuis.geometry
    ¤ N : End(T(M)) := op⟦X ↦ A · X⟧
    ⊢ torsion(N) ≡ 0
    ¤ P(λ) := N − λ · I

The ASCII spelling is accepted by the same grammar:

    section nijenhuis.geometry
    $N : End(T(M)) := op{ X -> A * X }
    check torsion(N) == 0

Run the native syntax checker with:

    reaper-godra examples/godra_nijenhuis.gdr

The checker validates syntax and bounded source structure only. It does not execute programs or prove mathematical identities. Symbolic v0.1 source forms are no longer accepted; see docs/GODRA_LANGUAGE_SPEC.md.

## System intrinsic backend v1

The native C17 backend now exposes a versioned catalogue and resolver for fifty
compiler/system intrinsic contracts. It validates value/type arity, target
profiles, effects and explicit capability grants, then returns a backend plan.
The catalogue routes filesystem/process/clock/thread operations to the existing
ReaperSystemHost ABI and low-level memory operations to the Pytyliki boundary.
It does not claim full source-level lowering or machine-code emission. See
[System Intrinsic Backend v1](docs/SYSTEM_INTRINSICS_BACKEND_V1.md).


## Void-Script-derived systems operators — proposal only

The Void-Script bridge defines a staged, type-safe path for fixed-width bitwise operators, shifts and lazy `Option<T>` coalescing while keeping `::` as Reaper's only canonical pipeline operator. It explicitly excludes raw numeric-address dereferencing, ambient globals and punctuation-based privilege/control-flow escapes. **The proposal does not change the implemented grammar or claim that these operators are executable yet.** See [Void-Script Integration into Reaper v1](docs/VOID_SCRIPT_REAPER_INTEGRATION_V1.md) for the source mapping, typed IR/backend requirements and implementation gates.

## Mobile-keyboard source rule

Canonical Reaper source uses lower-case English ASCII keywords and ASCII identifiers. Prefer word operators such as `and`, `or`, `not`, `implies` and named calls such as `compose(a, b)` over symbolic glyphs. Unicode is presentation-only for formulas; source comments and strings may remain UTF-8. See [Mobile-Keyboard Source Standard v1](docs/MOBILE_KEYBOARD_SOURCE_STANDARD_V1.md).

## Cross-repository domain modules

The Ivan-VHS repositories share **one canonical Reaper grammar** for new general-purpose logic and orchestration. Domain capabilities are exposed through typed, versioned adapters rather than promoted to new keywords. The first eight-repository inventory and its maturity labels are in [Cross-Repository Language Unification v1](docs/ECOSYSTEM_LANGUAGE_UNIFICATION_V1.md) and [the machine-readable domain map](language/ecosystem-domain-map.v1.json).

The `std.*` names in that map are contract identifiers, not a claim that all namespaces can already be imported. Current executable slices remain limited to the implementations and ABI bridges explicitly marked implemented or partial. OPL/OPLAG, YNI/YNF and RIFT keep their owner-specific formats; Reaper adapters normalize their data into canonical Reaper types and IR.

## Language Platform v2

The additive Language Platform v2 integration connects the lexer/parser, typed declaration
metadata, type analysis, transitive effect checks, typed-AST interchange and policy-driven
workspace runtime. It retains the current .rpr grammar profile and treats new type/effect
forms as supported only where parser and conformance fixtures exist. See
[Reaper Language Platform v2](docs/REAPER_LANGUAGE_PLATFORM_V2.md), the
[core-v2 EBNF](language/syntax.core-v2.ebnf) and the
[Typed AST v2 schema](language/typed_ast.v2.schema.json).

The bootstrap API is available through:

    python -m reaper.platform_v2 check path/to/program.rpr
    python -m reaper.platform_v2 run path/to/program.rpr
    python -m reaper.platform_v2 project-check path/to/project

