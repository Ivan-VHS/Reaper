# ZDMO — Zero, Dash, Medal & Obscura

**Contract:** `reaper.zdmo-semantics/v1`  
**Machine-readable definition:** [`language/zdmo.v1.json`](../language/zdmo.v1.json)  
**Reference implementation:** [`reaper/zdmo.py`](../reaper/zdmo.py)  
**Native C17 API:** [`include/reaper/zdmo.h`](../include/reaper/zdmo.h) and [`src/zdmo.c`](../src/zdmo.c)

ZDMO is a four-operator semantic extension. It is not a bag of unrelated language features. Its common denominator is one contract pipeline:

```text
source glyph
  -> atomic token
  -> concrete grammar
  -> AST node
  -> type/effect/ownership contract
  -> executable semantic rule
  -> verified IR / native lowering
  -> source-mapped result and diagnostics
```

Each operator has its own meaning, but all four share left-to-right evaluation, explicit types, explicit effects, provenance and bounded resource rules.

## 1. The four objects

| Glyph | Object | Core rule | Effect |
|---|---|---|---|
| `+-` | Zero Balance | Equal numeric balances produce the additive identity `0` | Pure, checked |
| `--` | Double Dash | `left - (2 * right)` | Pure, checked |
| `=+` | Medal Assignment | Wrap a value in an immutable medal/provenance record | Wrapper allocation |
| `=$=` | Obscura Accretion | Pair a value with a small, finite-lived scratch reservation | Bounded pool allocation |

### `+-` — Zero Balance

```rpr
make closing := 24 +- 24
emit closing
# 0
```

The operator requires two numeric operands; booleans are not numeric operands. The values must be equal. A mismatch is an explicit `unbalanced` runtime diagnostic, not a partial result or silent coercion.

Operational rule:

```text
evaluate(left)
evaluate(right)
require numeric(left) and numeric(right)
require left == right
return 0
```

The invariant is `left == right => result == 0`. This gives the operator a compact use in balance checks, conservation laws, transaction settlement, proof obligations and deterministic reconciliation. It is not a general-purpose synonym for `left + right - left - right`.

### `--` — Double Dash

```rpr
make adjusted := 17 -- 5
emit adjusted
# 7
```

Its rule is deliberately unambiguous:

[
a mathbin{--} b = a - 2b
]

The operation is pure and does not mutate either operand. The reference runtime rejects nonnumeric inputs, mismatched fixed-width integer types, overflow in fixed-width values and non-finite floating-point results. The C17 core performs checked signed-i64 arithmetic.

**Prefix compatibility:** the earlier design note reserved prefix `--` for an ordered backend-composition stack. That prefix production remains reserved and is not activated here. This extension adds only the infix `left -- right` form; two consecutive unary minus signs must not be silently reinterpreted.

### `=+` — Medal Assignment

```rpr
make award := "verified compiler" =+ {
    rank: "gold",
    reason: "all declared invariants hold"
}

emit award.value
emit award.medal.rank
emit award.medal.reason
```

The left operand remains the payload. The right operand is a specification map:

| Field | Required | Rule |
|---|---|---|
| `rank` | No | `bronze`, `silver`, `gold`, `obscura` or `diamond`; defaults to `bronze` |
| `reason` | No | 1–256 characters; defaults to `semantic achievement` |
| `id` | No | 1–128 characters; otherwise assigned a deterministic per-interpreter ID |

The result is `MedaledValue<T>`, an immutable wrapper with `value` and `medal`. Its medal contains an ID, rank, reason, issue tick and source location. The payload is preserved; the operator does not inspect arbitrary host-object attributes or alter the payload's value.

### `=$=` — Obscura Accretion

```rpr
make hidden := award =$= {
    bytes: 16,
    ttl: 64,
    tag: "semantic-shadow"
}

emit hidden.value.medal.rank
emit hidden.receipt.bytes
emit hidden.receipt.tag
emit hidden.live
```

The specification accepts:

| Field | Default | Bound |
|---|---:|---:|
| `bytes` | 8 | 1–64 bytes |
| `ttl` | 64 | 1–1,000,000 interpreter instruction ticks |
| `tag` | `obscura` | 1–128 characters |

The interpreter pool is capped at 4 KiB and 128 active entries, additionally constrained by the interpreter's configured heap limit. A reservation is zero-filled, visible in the heap ledger, identified by a receipt and released when its expiry tick is reached or the interpreter run ends. The pool has explicit byte and entry budgets. An exhausted budget fails; the runtime never grows the pool silently.

This is **bounded scratch allocation**, not a memory leak and not a permanent increase in an object's hidden storage. A returned wrapper may still be inspected after execution, but its receipt reports that the scratch allocation has been released.

## 2. Grammar and precedence

The new operator lexemes are atomic:

- Two-character tokens: `+-`, `--`, `=+`.
- Three-character token: `=$=`.

The Python lexer recognizes `=$=` before the general reserved-catalogue path. The C17 lexer does the same. This prevents the three-character sigil from being split or classified as a reserved, non-executable catalogue token.

The reference parser uses the following precedence additions:

| Precedence | Operators | Associativity |
|---:|---|---|
| 2 | `or`, `=+`, `=$=` | `or` left; the two wrapper operators right |
| 6 | `+`, `-`, `+-`, `--` | left |

All existing call and index postfix operations remain tighter than infix operators. Member access is added as a postfix form:

```ebnf
member-suffix = ".", IDENT ;
postfix       = primary, { call-suffix | index-suffix | member-suffix } ;
```

The ZDMO expression productions are:

```ebnf
zero-balance       = numeric-expression, "+-", numeric-expression ;
double-dash        = numeric-expression, "--", numeric-expression ;
medal-assignment   = value-expression, "=+", medal-specification ;
obscura-accretion  = value-expression, "=$=", obscura-specification ;
medal-specification = "{", [ "rank", ":", STRING ],
                          [ ",", "reason", ":", STRING ],
                          [ ",", "id", ":", STRING ], "}" ;
obscura-specification = "{", [ "bytes", ":", NUMBER ],
                            [ ",", "ttl", ":", NUMBER ],
                            [ ",", "tag", ":", STRING ], "}" ;
```

The implementation accepts map-field order independently of the illustrative EBNF order and supplies defaults for omitted fields. The authoritative runtime validators define the exact accepted keys and value bounds. Unknown wrapper members produce a language diagnostic; there is no arbitrary reflection fallback.

## 3. Common semantic denominator

Every ZDMO operator is specified across the same semantic dimensions:

| Dimension | Required question | ZDMO application |
|---|---|---|
| Lexical | Is the glyph one token? | Longest/explicit match before generic catalogue handling |
| Concrete syntax | Where may it appear? | Infix productions with stated precedence and associativity |
| Abstract syntax | What does the parser produce? | A binary operator node; member access is a postfix member node |
| Static contract | What values are admissible? | Numeric operands or validated specification maps |
| Operational semantics | What steps happen? | Left-to-right evaluation and explicit runtime checks |
| Denotational semantics | What value does it mean? | Zero, paired debit, medaled value or obscura value |
| Axiomatic semantics | What must remain true? | Balance, payload preservation, finite quotas and expiry |
| Effects | What can it change? | Pure arithmetic versus wrapper/pool allocation |
| Ownership | Who releases storage? | Wrapper ownership and pool-owned scratch reservation |
| Lowering | Can this backend implement it exactly? | Exact lowering or an explicit unsupported-feature error |
| Diagnostics | What failed and where? | Token/source location and stable runtime/compile diagnostic |

### Type and effect rules

The conceptual type signatures are:

```text
+-  : Number × Number -> NumberZero
--  : Number × Number -> Number
=+  : T × MedalSpec -> Medaled<T>
=$= : T × ObscuraSpec -> Obscura<T>
```

`Medaled<T>` preserves the type and identity of its payload while adding an immutable metadata witness. `Obscura<T>` preserves the payload and adds a receipt for a separately owned scratch allocation. Neither wrapper implies a complete dependent type system, a proof assistant or arbitrary host reflection.

The operator/effect boundary is important:

- `+-` and `--` are pure numeric operations.
- `=+` allocates an immutable wrapper and carries provenance.
- `=$=` allocates scratch storage and mutates only the bounded Obscura pool.
- Native AOT must not replace either wrapper operation with a no-op or silently discard metadata.

## 4. Compressing the wider language concepts into ZDMO

The long list of language-theory and implementation ideas is consolidated into twelve orthogonal design axes. Each axis informs one or more operator contracts; it does **not** imply that every item is already implemented.

| Shared axis | Concepts consolidated | Where it informs ZDMO |
|---|---|---|
| Formal language | BNF, EBNF, CFG, context-sensitive grammar, lexical structure, CST, AST, syntax sugar/salt/poison, grammar ambiguity, left recursion, dangling else | Atomic token rules, parser precedence, AST nodes and diagnostics |
| Semantic models | Operational, denotational, axiomatic, static and dynamic semantics; lambda calculus; combinators; Turing machines; halting and Rice results | Explicit per-operator reduction rules and limits on what static analysis can decide |
| Type theory | HM, unification, parametric/ad-hoc/subtype polymorphism, HKT, dependent, linear, affine, session, ADT, sum/product, GADT, variance, Rank-N, existential, singleton, phantom and row types | Value wrapper types, specification validation, ownership and future typed-IR rules |
| Composition and effects | Functors, applicatives, monoids, monads, arrows, transformers, algebraic effects, handlers, continuations, call/cc, multimethods and dispatch | Pure arithmetic versus allocation effects; structured transformation and evidence composition |
| Evaluation and control | Eager/lazy, normal/applicative order, call-by-value/reference/name/need, closures, scope, currying, partial application, TCO, trampolining, folds and recursion schemes | Deterministic operand order and composable value wrappers |
| Metaprogramming | Hygienic/unhygienic, procedural/declarative macros, reflection, introspection, homoiconicity, DSL/eDSL, quasiquotation, splicing, CTFE and multi-stage programming | Future syntax/profile extensions; metadata never becomes an implicit execution capability |
| Advanced computation | Reversible, quantum, probabilistic, differentiable, automatic differentiation, logic, constraints, concatenative, stack, combinatorial and array programming | Conservation, checked transformations and future specialized domains |
| Parallel and reactive models | Actors, Pi-calculus, CCS, STM, dataflow, implicit/deterministic parallelism, FRP, synchronous/stream languages, generators and coroutines | Deterministic reconciliation and resource-lifetime rules for future concurrent runtimes |
| Verification | Model checking, theorem proving, Curry–Howard, intuitionistic and constructive logic, HoTT, contracts, symbolic execution, abstract interpretation, static analysis and sanitizers | Balance invariants, validated metadata, quotas and proof/provenance records |
| Ownership and memory | Linear/affine logic, borrowing, lifetimes, borrow checking, regions, shared/interior mutability, RAII and memory models | The Obscura pool's owner, byte cap, receipt, expiry and deterministic release |
| Architecture and complexity | Zero-cost abstractions, inversion of control, dependency injection, AOP, expression problem, fragile base class, dependency hell, type explosion, abstraction leakage and interpreter towers | Keep the four operators small, orthogonal and backend-verifiable |
| Evolution and tooling | Versioning, compatibility, deprecation, LSP, DAP, formatter, linter, incremental compiler, live coding and AST transforms | Stable grammar version, source mapping, tooling metadata and conformance fixtures |

### The language curse as a negative contract

“Language curse” is treated as a pathology and verification layer, not as a magical fifth operator. It classifies the failure modes that the extension must avoid:

- **Syntax curse:** ambiguous tokens, unbounded operator aliases, precedence surprises, grammar conflicts and non-terminating macro expansion.
- **Semantic curse:** hidden effects, inconsistent backend meanings, implicit coercions, non-deterministic evaluation and abstraction leaks.
- **Type curse:** inference explosions, unsound widening, uncontrolled subtyping and an unbounded proliferation of type-level features.
- **Resource curse:** hidden allocation, unbounded scratch retention, orphaned ownership, quota bypass and nondeterministic destruction.
- **Tooling curse:** source-map drift, formatter/parser disagreement, incompatible standards and incomplete conformance coverage.

“Syntactic sugar” improves readability; “syntactic salt” adds deliberate friction where ambiguity or unsafe capability is involved; “syntactic poison” is reserved for forms the parser/compiler must reject. Those labels are policy categories, not a license to introduce hidden runtime behavior.

## 5. Implementation and backend boundary

| Layer | Current status |
|---|---|
| Python lexer | Atomic `+-`, `--`, `=+`, `=$=` tokens; explicit three-character sigil handling |
| Python parser | Infix AST nodes, right-associative medal/obscura forms, postfix member access |
| Tree-walk runtime | All four operator rules; member access; validated wrappers; instruction-tick expiry |
| Canonical stack IR | Binary operator lowering and explicit `MEMBER` opcode; verifier accepts the new operator set |
| Bytecode VM | Same runtime operator implementation and member-resolution contract |
| Memory ledger | Tracks wrapper objects and payload references; explicit scratch-allocation release |
| C17 lexer/parser | Atomic operator tokens and matching expression precedence |
| C17 core library | Checked i64 arithmetic, scalar medal record, bounded Obscura pool with explicit release/expiry/destroy |
| Native AOT | Exact i64 lowering for `+-` and `--`; `=+` and `=$=` are not yet supported by AOT |

The current native AOT compiler is deliberately narrower than the reference runtime. AOT compilation of medaled/obscura wrappers must fail explicitly until the native value representation, ownership ABI, cleanup paths and backend conformance tests are implemented. It must never strip medal metadata or turn Obscura allocation into a no-op.

## 6. Conformance gates

The initial conformance suite covers:

1. Atomic lexing of all four glyphs in Python and C17.
2. Parsing/precedence of the four infix forms.
3. Equality requirement and zero result for `+-`.
4. Checked paired debit for `--`.
5. Medal field validation, immutable wrapper and member access.
6. Obscura byte/entry budgets, receipt fields, deterministic expiry and release.
7. Tree-walk/VM output parity.
8. Native C17 i64 execution parity for `+-` and `--`.
9. Negative tests for unbalanced values and quota exhaustion.

The larger research axes become separate profiles only after a syntax, type/effect model, executable implementation and independent conformance evidence exist. In particular, HoTT, quantum execution, general hygienic macro expansion, CTFE, full dependent typing, automatic theorem proving and a whole-language borrow checker remain future work.

## 7. Compatibility and migration

- Existing single `+` and `-` arithmetic is unchanged.
- The prefix class-composition interpretation previously reserved for `--` stays unimplemented; this version adds the infix operator only.
- `=+` and `=$=` are not assignment statements. They are expressions whose result is normally bound with `make` or `vary`.
- `=$=` storage is interpreter-run scoped. The value payload can outlive the scratch reservation, but its receipt becomes inactive.
- New backends must declare exact support per operator and type; unsupported forms produce diagnostics instead of silent degradation.
