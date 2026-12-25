# GodRa — cross-platform mathematical interlanguage

**Version:** 0.1.0  
**Source extension:** .gdr  
**Status:** experimental native front-end; syntax validation only  
**Canonical home:** Reaper  
**Conformance implementation:** Reaper C17 and Pytyliki C11

GodRa is a compact notation language for typed mathematical models, operator expressions and explicit proof obligations. Its visual style is deliberately terse and symbol-heavy, but every token has one grammar role. GodRa is not Brainfuck and does not inherit Brainfuck's tape-machine semantics.

The language is inspired by mathematical structures studied in the work of A. Yu. Konyaev and collaborators. It does not claim to reproduce their results or to prove a mathematical statement merely because that statement parses.

1. Keywords, identifiers and syntax tokens use ASCII only.
2. Identifiers match [A-Za-z_][A-Za-z0-9_]*.
3. Canonical keywords are lower-case English words: section, make, check, repeat.
4. Bindings use make; proof obligations use check; bounded blocks use repeat.
5. Operator lambdas use braces and the ASCII word maps_to.
6. Use ordinary operators: +, -, *, /, %, **, ==, !=, <= and >=.
7. Use named calls for operations that would otherwise need special glyphs: compose(a, b), tensor_product(a, b), direct_sum(a, b), compatible(a, b).
8. UTF-8 is allowed inside quoted strings and comments; non-ASCII source syntax is rejected.
9. There are no transliteration aliases, Unicode identifiers, visual sigils or alternate spellings.

1. **One language, two surfaces.** The symbolic and ASCII spellings denote the same syntax tree.
2. **Meaning before ornament.** A glyph is admitted only when its role and precedence are specified.
3. **Explicit mathematical obligations.** ⊢ P records a proposition to be discharged by a future checker; it is not a certificate that P is true.
4. **No false geometry.** A matrix is not automatically a Nijenhuis operator; a pair of Poisson tensors is not automatically compatible.
5. **No hidden effects.** Version 0.1 is a static front-end. It performs no file, network, clock, process or device operations.
6. **Bounded parsing.** Source bytes, token count, nesting and repetition syntax have fixed limits.
7. **Source fidelity.** UTF-8 is validated; diagnostics use one-based line and Unicode code-point column.

## 2. The visual surface

A compact Nijenhuis/Lax sketch:

    § nijenhuis.geometry
    ¤ M : SmoothManifold := manifold(4)
    ¤ N : End(T(M)) := op⟦X ↦ A · X⟧
    ⊢ torsion(N) ≡ 0
    ¤ P(λ) := N − λ · I
    ¤ Ldot := comm(P(λ), L)
    ⊢ compatible(P, π)

An ASCII mirror:

    section nijenhuis.geometry
    make M : SmoothManifold := manifold(4)
    make N : End(T(M)) := op{ X maps_to A * X }
    check torsion(N) == 0
    $P(lambda) := N - lambda * I
    $Ldot := comm(P(lambda), L)
    check compatible(P, pi)

The two forms are not two languages. They must produce equivalent token roles and parse decisions.

## 3. Core sigils

| Symbolic | ASCII | Role |
|---|---|---|
| § name | section name | Start a named section/module |
| ¤x | $x | Declare a binding |
| := | := | Bind a definition |
| ⊢ P | check P | Record a proposition/proof obligation |
| ↦ | -> | Map a parameter to an expression |
| ⟦x ↦ e⟧ | { x -> e } | Operator/lambda body |
| ⋈ | compatible | Compatibility relation |
| ≡ | == | Equality/propositional equivalence surface |
| ⟲ n { ... } | repeat n { ... } | Bounded repetition block |
| · | * | Product application (typed meaning is deferred) |
| ∘ | compose | Composition operator |

The ASCII forms are first-class, not fallback transliterations. Identifiers may contain UTF-8 letters, Greek symbols and combining marks, so names such as λ, π₀ and L̇ are valid.

## 4. Grammar (v0.1)

The grammar below is intentionally small and exact. Unsupported syntax must be rejected, never guessed.

    program        = { separator }, statement, { separator, statement }, { separator } ;
    separator      = newline | ";" ;
    statement      = section | binding | assertion | repeat ;
    section        = "§" qualified_name | "section" qualified_name ;
    binding        = ("¤" | "$"), identifier, [ parameters ], [ ":", type_expr ], ":=", expr ;
    parameters     = "(", [ identifier, { ",", identifier } ], ")" ;
    assertion      = "⊢" expr | "check" expr ;
    repeat         = ("⟲" | "repeat"), integer, block ;
    block          = "{", { separator }, [ statement, { separator, statement }, { separator } ], "}" ;
    qualified_name = identifier, { ".", identifier } ;
    identifier     = ( "A"..."Z" | "a"..."z" | "_" ), { "A"..."Z" | "a"..."z" | "0"..."9" | "_" } ;
    operator_lambda= "{", identifier, "maps_to", expr, "}" ;

Newlines terminate statements in v0.1. Multi-line expressions and implicit statement continuation are intentionally not inferred.

## 5. Operator binding

From weakest to strongest:

| Precedence | Operators |
|---:|---|
| 1 | ⇒ |
| 2 | ⋈, compatible |
| 3 | ≡, ==, !=, ≠, = |
| 4 | <, >, ≤, ≥, <=, >= |
| 5 | +, -, −, ⊕ |
| 6 | *, ·, /, %, ⊗, ∘, compose |
| 7 | ** (right associative) |

Unary +, -, −, ! and not bind more tightly than binary operators. Calls, indexing and member access bind most tightly.

## 6. Parser limits and diagnostics

The first implementation uses these hard limits:

- Source: 2 MiB maximum.
- Tokens: 65,536 maximum.
- Parser nesting: 128 levels maximum.
- Repetition count in syntax: integer from 0 through 1,000,000.
- UTF-8: malformed, overlong, surrogate and out-of-range encodings are rejected.
- Strings: single-line quoted strings; escapes are validated; a string cannot cross a newline.

A repetition block is parsed and bounded; v0.1 does not execute it.

Errors include a stable diagnostic code, message, line and column. Invalid input must fail closed.

## 7. Mathematical vocabulary and future typed semantics

| Construct family | Intended carrier / obligation |
|---|---|
| SmoothManifold, T(M), End(T(M)) | Smooth manifold, tangent bundle, (1,1)-operator field |
| torsion(N) | Nijenhuis torsion; zero is a specific tensorial condition |
| haantjes(N) | Haantjes torsion; not interchangeable with Nijenhuis torsion |
| poisson(π), compatible(π₀, π₁) | Poisson bivector and Schouten-bracket compatibility |
| N − λ · I | Operator pencil; closure/compatibility requires hypotheses |
| comm(P, L) | Commutator used in a Lax equation |
| spectrum(L), spectral_curve(L) | Spectral invariants and spectral relation |
| lie_bracket, jacobi | Lie bracket and Jacobi identity |
| frobenius, unity | Multiplication, unit and their explicit axioms |
| stachel, killing | Separation/Stäckel and Killing-tensor domains |

In v0.1, these are ordinary identifiers and calls. Parsing them proves only syntactic well-formedness. A future semantic layer must define the carrier types, domains, regularity assumptions, coefficient fields and proof obligations before assigning mathematical meaning.

In particular:
- torsion(N) == 0 is a proof obligation, not a proven theorem.
- haantjes(N) == 0 does not silently imply torsion(N) == 0.
- A ⋈ B does not silently create a compatible pencil.
- A finite numeric test cannot certify a universal identity.

## 8. Relation to the Konyaev research register

The design uses the existing Kaskad crosswalk as the source map for possible semantic modules:

- KNY-01/02: Nijenhuis and Haantjes operators.
- KNY-03/04: Poisson–Nijenhuis structures and operator pencils.
- KNY-05/06: operator Frobenius algebras, duality and F-manifolds.
- KNY-07: Nijenhuis cohomology.
- KNY-08/09/10: hydrodynamic hierarchies, Lax pairs, finite-band and finite-gap reductions.
- KNY-11/12: Stäckel systems, geodesic equivalence and magnetic flows.
- KNY-13/14: Jordan–Chevalley, Lie-algebraic and spectral constructions.
- KNY-15/16: functional-analytic and deformation/quantization directions.

Every future bridge must retain the Kaskad status vocabulary DIRECT, CONDITIONAL, METHOD, ANALOGY, NO_DIRECT_BRIDGE. Similar notation is not a proof of equivalence.

## 9. Implementation boundary for 0.1

The initial native component is a UTF-8 lexer, bounded syntax parser, validation API, CLI checker and positive/negative C tests. Reaper owns the language specification and native C17 front-end. Pytyliki carries a byte-compatible C11 conformance implementation and can later bind verified numeric kernels.

Not included in 0.1: evaluator/VM, compiler lowering, type inference, symbolic algebra, automatic theorem proving, general Nijenhuis/Haantjes classification, Poisson verification, PDE solver, or claims of mathematical correctness. These are separate stages with their own contracts.


## 10. GodRa as the Reaper ↔ Pytyliki interlanguage

GodRa is the shared, platform-neutral boundary language between Reaper and Pytyliki. It is not a Reaper plugin syntax and not a Pytyliki-only macro language.

### Three layers

1. **GodRa source (.gdr).** The symbolic and ASCII surfaces above are the authoring syntax.
2. **GodRa Exchange Envelope (.gdx).** A portable, versioned container transports validated source bytes between tools. Its layout is fixed in GODRA_INTEROP.md.
3. **Native adapters.** Reaper consumes GodRa through a Reaper-IR adapter; Pytyliki consumes the same source/envelope through its C11 model and numeric-kernel adapter. Their internal representations may differ, but the shared syntax, types and semantic contract must not.

### Platform contract

The GodRa core is ISO C11-compatible, uses UTF-8 source bytes and fixed-width on-wire integers, and does not depend on Win32, POSIX, Apple frameworks, pointer width, native structure packing, host endianness, locale-specific character classification or Python.

The target matrix is Windows x64/ARM64, Linux x64/ARM64 and macOS x64/ARM64, using MSVC, GCC or Clang where supported. Project integrations are C17 (Reaper) and C11 (Pytyliki); the language contract is identical.

### Compatibility rules

- This specification owns grammar, aliases, precedence, diagnostics and source limits.
- The same conformance corpus must pass in both projects.
- Feature negotiation is explicit. Unsupported required features are rejected, never silently erased.
- The lexer retains token source-byte slices and one-based line/Unicode-code-point positions; public diagnostics report line and column. A future typed GodRa IR will formalize explicit byte-offset source spans. GDX payload length is an unsigned 32-bit byte count.
- Identifiers compare by exact UTF-8 byte sequence in v0.1. No locale-sensitive case folding or implicit Unicode normalization occurs.
- GDX carries validated source, not a claimed proof or a pre-verified AST.
- This milestone establishes source-level interoperability and deterministic validation. Full GodRa IR lowering and semantic kernel adapters are follow-on work and are not claimed as complete.

See [GodRa Interoperability Contract](GODRA_INTEROP.md) for the exchange format and adapter responsibilities.
