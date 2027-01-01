# Reaper language — quick reference

**Normative specification:** [Reaper Language Canon v1](docs/LANGUAGE_CANON.md)  
**Machine-readable contract:** [language/language-canon.v1.json](language/language-canon.v1.json)
**Evolution capability profile:** [Reaper Evolution Profile v1](docs/REAPER_EVOLUTION_PROFILE_V1.md) · [machine-readable inventory](reaper/evolution_profile.v1.json)
**2027 direction:** [Compact core, stronger guarantees](docs/REAPER_2027_COMPACT_CORE.md)

Inspect the versioned capability map with `python -m reaper --language-capabilities`; search a capability or Russian trait with `python -m reaper --language-capability QUERY`. Each entry states its maturity, implementation mechanism, evidence and scope limit.

Reaper is one language with one semantic core. The canonical source extension is `.rpr`; the canonical flow operator is `::`. The Russian МОСТ (`.most`) and Ukrainian КА (`.ka`) profiles supply exact aliases for the same Reaper tokens and do not create separate grammars. Both use the same pinned Unicode XID identifier rules in the Python frontend and C17 lexer; see [Unicode identifier contract](docs/UNICODE_IDENTIFIERS.md).

## Editor and hosted-language recognition

The VS Code package registers canonical `.rpr` and opt-in `.rpr2` sources under the dedicated `reaper` language ID. The Russian `.most` and Ukrainian `.ka` profiles retain separate editor IDs while sharing Reaper's language core. See [VS Code language support](editors/vscode/README.md).

GitHub Linguist recognition is a separate upstream process. Reaper already has a TextMate grammar, but its current `.rpr` usage does not meet Linguist's published usage and distribution threshold. See [GitHub Linguist readiness](docs/GITHUB_LINGUIST_READINESS.md). Do not describe GitHub's language bar or hosted syntax highlighting as enabled until the upstream Linguist change is accepted.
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

Rules: explicit effects; no implicit file/network/clock access in ordinary expressions; no silent coercion; bounded steps, call depth and collections. See [runtime limits](docs/RUNTIME_PLATFORM.md). The [Reaper Pattern Matching v1](docs/REAPER_PATTERN_MATCHING_V1.md) extension adds ordered `match`/`case` dispatch for literals, bindings, list/map shapes and built-in Option/Result variants in the Python tree-walk runtime. It does not claim VM or native C17 parity. The [Reaper Pattern System v1](docs/REAPER_PATTERN_SYSTEM_V1.md) specifies SNOBOL-inspired pattern values, transactional captures, scanning, text replacement and bounded tables; it is a design proposal, not a current runtime feature.

## Static type analysis

The optional `reaper typecheck program.rpr` command runs conservative type inference over the existing AST. It checks supported numeric and text operators, collection indexes and iteration, mutable bindings, and known call arity. Unknown values at module and host boundaries remain `Any`. This is a first semantic-analysis slice, not yet a complete sound type system with source annotations, user generics, null-flow refinement or exhaustive pattern matching. See [Polyglot capability layer](docs/POLYGLOT_CAPABILITY_LAYER.md) for the capability map and implementation status.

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

## KA — український профіль вихідного коду

KA — україномовний профіль Reaper. Розширення `.ka` автоматично вибирає точні українські
псевдоніми ключових слів і українські повідомлення діагностики; канонічні AST,
перевірка типів, IR і runtime залишаються спільними з Reaper. Див.
[специфікацію профілю KA v1](docs/KA_UKRAINIAN_PROFILE_V1.md) та
[реєстр точних псевдонімів](language/ka_keyword_aliases.json).

```ka
функція подвоїти(значення) {
    повернути значення * 2
}

нехай результат := подвоїти(21)
вивести результат
```

Очікуваний результат: `42`. Модуль C17 нормалізує точні українські ключові слова;
це не є заявою про повну підтримку KA у нативному C-парсері.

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

The `std.*` names in that map are contract identifiers, not a claim that all namespaces can already be imported. Current executable slices remain limited to the implementations and ABI bridges explicitly marked implemented or partial. OPL/OPLAG, YNI/YNF and RIFT data formats remain versioned compatibility formats, but repository-owned executable logic and their domain-specific DSL programs are migration inputs for canonical Reaper `.rpr` modules. Reaper adapters normalize retained external data and ABI values into canonical Reaper types and IR. See [Reaper-only source migration v1](docs/REAPER_ONLY_SOURCE_MIGRATION_V1.md).


## Repository Fabric v1

The standard library now includes a bounded repository-analysis and planning contract at
`reaper/stdlib/repository_fabric.rpr`. It provides a validated component registry,
canonical taxonomy, dependency/node analysis, dead-code candidates, adaptive resource
profiles, bundle and monolith plans, content-signature and metadata-drift reports, cross-target
admission, driver-ABI plans and documentation drafts. Diagnostics reuse the canonical
`reaper.error.v1` envelope. Every operation is data-only:
it does not edit source files, execute build tools, start a watcher or change devices.
See [Repository Fabric v1](docs/REAPER_REPOSITORY_FABRIC_V1.md) and
[its executable conformance fixture](tests/repository_fabric_v1.rpr).
