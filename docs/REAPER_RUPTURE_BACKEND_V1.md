# Reaper Rupture Symbolic Backend v1

**Contract:** reaper.rupture.v1  
**Profile ID:** reaper-rupture  
**Proposed extension:** .rrpt  
**Status:** specified; a Reaper-authored structural registry validator is the first partial implementation  
**Owner:** Reaper language/compiler

## 1. Purpose and admission boundary

Rupture is a profile for symbolic source that combines type-shaped slots, compound prefixes, qualified mathematical descriptors, geometric relations, operation-family declarations, ordered action chains and total::: assembly declarations. It preserves the deliberately uneven source rhythm while making every token, relation and descriptor unambiguous to a compiler.

Rupture is not a second runtime and does not replace the Reaper Semantic Core. It is an isolated frontend profile whose executable subset must lower into Reaper-owned typed representations and pass existing verification. The proposed .rrpt extension is not registered for compilation until a real lexer, parser, lossless CST, AST producer, resolver, diagnostics and conformance path are admitted.

The maturity terms are strict:
- implemented: code and executable verification exist for the stated behavior;
- partial: only the explicitly described slice is implemented;
- specified: the contract exists, but executable behavior does not;
- unresolved: the source form is preserved, but its meaning is not guessed.

## 2. Backend placement

    .rrpt source
      -> Symbolic Lexer
      -> ordered token tape + trivia + UTF-8 byte/codepoint spans
      -> Rupture Parser
      -> lossless CST
      -> Canonical Symbolic AST
      -> name/type/math/geometry/operation resolution
      -> typed operation and action plans
      -> Reaper Typed AST / canonical typed IR adapter
      -> existing verifier
      -> HIR -> MIR -> target LIR where supported
      -> qualified Reaper backend

The lexer owns token boundaries and source provenance. The parser owns syntax and recovery. The AST owns structure. Registries own meaning and maturity. The geometric engine owns dimension/unit/metric checks. The action composer owns ordered type/effect composition. The assembly engine owns manifests. Verified lowering owns the adapter into Reaper representations. The conformance generator owns reproducible acceptance cases.

No Rupture layer may execute source during lexing/parsing, create a new runtime, mint host capabilities, or bypass Reaper's verifier. SemanticGraph remains a derived dependency view; authoritative control flow, state, effects and ownership stay in canonical compiler representations.

## 3. Symbolic Lexer

### Source model

The lexer consumes validated UTF-8 and preserves the exact source. Tokens have a stable ordinal, kind, exact lexeme, profile, leading trivia and half-open spans in UTF-8 bytes and Unicode codepoints, plus one-based line/column projections. Token order is immutable. CRLF/LF/CR handling is explicit. Offsets are never reconstructed from normalized token text.

The current bootstrap Typed AST stores codepoint offsets. An adapter must calculate byte offsets from the original source buffer; it must never relabel codepoint positions as UTF-8 byte positions.

### Identifiers and types

Canonical identifier segments use ASCII letters, digits and underscore, with a letter/underscore first. Qualified mathematical names use dot-separated segments. Names are case-sensitive and preserve source spelling: Euclide is not silently rewritten to Euclidean; Poincare is not silently normalized.

Hyphen is not a general identifier character. It separates atoms only in declared action-chain and assembly-name productions. Everywhere else it remains an operator or a diagnostic.

The lexer recognizes iN, uN, fN, qN and charN as type-shaped lexemes. Recognition is not implementation. A concrete type requires a descriptor for width, representation, overflow, arithmetic, layout and target ABI. Floating-point types additionally require exponent/mantissa, rounding and exceptional-value semantics; fixed-point types require scale and rounding. Existing Reaper types remain governed by their current contracts.

Names such as q9, f166, i888, u8888, f64444, i646464 and longer charN/iN/uN spellings are symbolic candidates until those contracts exist. Width text has hard limits, is never truncated or wrapped, and is never coerced to the nearest supported width. Named slots such as int, float, bool, byte, str, ref, enum, void and ptr also require explicit Reaper type resolution.

### Compound prefixes and operators

Prefix recognition uses longest match and a profile-local catalog:

| Prefix | Token identity | Surface family |
|---|---|---|
| ## | RUP_PREFIX_ANCHOR | anchor / split |
| ~~ | RUP_PREFIX_FOLD | fold / carve |
| @@ | RUP_PREFIX_WEAVE | weave |
| %% | RUP_PREFIX_PROJECT | projection |
| ^^ | RUP_PREFIX_TRACE | trace / lift |
| ** | RUP_PREFIX_SLICE | slice / lock |
| ++ | RUP_PREFIX_COMPOSE | split / composition |
| << | RUP_PREFIX_WIDE | wide fold |
| >> | RUP_PREFIX_FAST | fast weave |

The relation catalog includes :::, ->, =>, ~>, ::, /, \, |, !, ?, ^, &, %, $, #, ~, =, +, - and *. Roles are contextual productions, not global redefinitions:

- -> is a directed edge or a binding delimiter in its declared production.
- => is a value transformation relation.
- ~> is a queued hand-off and requires a bounded queue, ownership and cancellation contract.
- :: retains the existing Reaper meaning: the left value is passed as the first argument to the right operation.
- ::: is an independent assembly introducer and is recognized before ::.
- / and \ are registered geometric/inverse relations.
- | is a branch relation; ! and ? are guards/conditional transitions.
- ^, &, %, $, # and ~ need their declared contextual typed contracts.
- =, +, - and * retain grammar-context and type rules.

Unknown symbol sequences are diagnostics, not guessed aliases. The Rupture catalog does not modify Reaper's global punctuation registry. In Rupture, # is a symbolic token, not a comment marker; comments are // line comments and /* ... */ blocks.

## 4. Rupture Parser and lossless CST

The parser is deterministic over the immutable token tape. It builds a lossless CST with token ranges and recovery diagnostics; it does not evaluate math or execute operations. The bounded first grammar supports ordered frames composed from optional type slot, math directive, geometric relation, operation declaration, action sequence and assembly declaration.

A newline is a frame boundary only after the current production is complete. Newlines inside delimited lists do not split a frame. Missing delimiters, malformed compound prefixes and ambiguous operator positions are errors. Recovery is allowed only at declared synchronization points, such as a completed top-level newline or a matching close delimiter. It may not discard arbitrary bytes to find plausible syntax.

## 5. Canonical Symbolic AST v1

Machine schema: language/rupture_symbolic_ast.v1.schema.json. The module envelope contains schema identity, profile ID, source identity/digest/byte length/codepoint length, an ordered token tape and a program root. Nodes contain stable module-local IDs, node kind, exact span, half-open token range, structured payload and ordered children.

Node families include type slots, numeric types, math directives, qualified mathematical symbols, geometric terms/relations, operation declarations/invocations, action sequences/steps and assembly declarations/attributes. AST structure is not executable. Semantic identities are attached only during resolution. Unknown names remain unresolved or produce diagnostics; they are never fabricated.

## 6. Mathematical Registry

Each mathematical descriptor carries stable ID, namespace, exact symbol spelling, kind, domain/codomain types, dimensions, units, preconditions, maturity and provenance.

The seed namespaces include Euclide, Riemann, Gauss, Hilbert, Fourier, Minkowski, Lobachevsky, Banach, Cantor, Galois, Tarski, Noether, Poincare, Lebesgue, Dirichlet, Radon, Cauchy, Euler, Fermat, Abel, Arnoldi, Krylov, Hardy, Bessel, Markov, Wiener, Laguerre, Jordan, Chebyshev and Laplace.

A name such as Riemann.zero or Gauss.metric_3_k_v_q identifies a descriptor; it does not implement a zero finder or metric. Execution requires explicit domain/codomain, dimensions, units, algorithm/version, tolerance, preconditions and tested implementation. No theorem or result is inferred from a name.

## 7. Geometric Engine

Typed records include SpaceDescriptor, PointValue/VectorValue, MetricDescriptor, TransformDescriptor and ProjectionDescriptor. They carry stable identity, dimension, ordered axes, scalar field, units, domain, finite coordinate values, metric layout/definiteness, transform domain and residual/tolerance policies.

Decart L may declare axes X, Y, Z and L. The meaning and domain of L must be an explicit versioned descriptor; the compiler does not assume it is a fourth Euclidean axis, integer level or limit. Dimension/unit mismatch, non-finite coordinates, invalid metrics, singular transforms and unbounded results are rejected. A geometric transform is not mathematical proof of stability.

## 8. Operation Registry

Surface families include apex-op, grand-op, stark-op, raw-op, crown-fn, iron-fn, steel-fn, glass-fn, brass-fn, flint-fn, bone-fn, stone-fn, vast-method, supremed-method, prime-method, hard-method, keen-method, core-routine, deep-fn and high-rule.

A family is syntax, not an implementation. Each callable entry needs canonical operation ID/version, ordered parameter types, result type, effects, capability requirements, pre/postconditions, resource budget, target support, maturity and provenance. Existing Reaper effect/capability checks remain authoritative; source spelling cannot grant authority.

## 9. Action Composer

The parser retains a sequence such as:

    go pull wire-pull-bend-rail-lock-keel
    go snap cord-snap-now
    go cast link-cast-fast-raw-now-core

It produces one initial verb plus ordered action atoms, not a single giant identifier. Each action descriptor has input/output types, effects, ownership transitions, budget and cancellation point. Composition succeeds only when adjacent types and aggregate effects/resources are compatible.

Parsing never executes shell, process, filesystem, network, device or plugin commands. The word go has no ambient authority.

## 10. Assembly Engine

The form total:::bull-in-null[framework{create}] creates an AssemblyManifest, not a process launch. The manifest includes schema and assembly IDs, artifact kind, operation/action references, dependencies, typed inputs/outputs, effects, resource budget, provenance and maturity.

Hyphenated names are permitted only in this production. Serialization is deterministic; ordered action/dependency lists retain source order; sets are canonicalized. A digest is computed over canonical serialization and is not authentication. The assembler rejects duplicate IDs, dangling references, dependency cycles in DAG-only sections, incompatible types and undeclared effects. A valid manifest does not make an artifact implemented.

## 11. Verified Lowering

1. Validate profile, AST and source map.
2. Resolve type, mathematical, geometric, operation, action and assembly references.
3. Produce Reaper typed nodes only where semantics map explicitly.
4. Preserve exact token provenance and source spans.
5. Run existing Typed AST validation and canonical IR verifier.
6. Preserve control-flow, effect sequencing and ownership in authoritative IR/MIR.
7. Lower only the subset supported by the selected qualified backend.

No private executable IR is introduced. Existing Reaper Typed AST, reaper.ir.v1, HIR/MIR/LIR and legacy Python stack IR remain distinct contracts with their current maturity limits. Current Reaper-native HIR/MIR/LIR is a bounded subset, not full CFG/SSA, instruction selection or machine-code emission. Stop at the last verified boundary and emit an unsupported-lowering diagnostic.

Mapping policy: type slots/math directives are metadata; mathematical symbols are registry references; geometric relations require typed operations; operation invocations require registered signatures; action sequences require an ordered verified call chain; assembly declarations produce manifests/plans only.

## 12. Conformance Generator

The deterministic suite in conformance/rupture/manifest.v1.json defines lexer longest-match, UTF-8/source-map, numeric-boundary, parser/recovery, AST/provenance, mathematical resolution, geometric bounds, operation signatures/effects, action ordering/type continuity, assembly closure/determinism, lowering acceptance/rejection and generator reproducibility.

Case IDs are derived from suite/generator versions, seed and canonical case definition. Fuzz/property extensions require explicit source/token/case limits and reproducible shrinking. Cases marked specified are requirements, not passing tests, until an executable producer and runner consume them.

## 13. Limits, diagnostics and acceptance gates

Profile limits cover source bytes, token count, identifier/compound-name length, numeric-width text, candidate width, nesting, AST node count, registry entries and action steps. Diagnostic families are RPR-RUP-LEX, PARSE, AST, RES, MATH, GEO, OP, ACT, ASM, LOW and CONF; each diagnostic includes profile, source identity, primary span, offending token/descriptor and optional related spans. Unknown values never degrade to Any merely to keep lowering.

| Gate | Deliverable | Acceptance evidence |
|---|---|---|
| R0 | catalogs, schemas, ADR, structural validator | JSON/schema validation and clean diff |
| R1 | Symbolic Lexer | longest-match collisions; UTF-8/CRLF spans; malformed input |
| R2 | Parser/CST | positive/negative grammar; recovery; token-order round trips |
| R3 | AST producer | schema, stable IDs, provenance, deterministic serialization |
| R4 | registries/resolvers | unknown-name rejection; signatures; effects |
| R5 | geometry/actions | dimensions, units, type continuity, budgets |
| R6 | Assembly Engine | closure, determinism, cycle/duplicate rejection |
| R7 | Verified Lowering | existing verifier, spans, unsupported-target rejection |
| R8 | generator/profile admission | deterministic corpus, CI and editor integration |

Rollback is profile-local: disable Rupture profile selection and retain artifacts as experimental. Existing .rpr/.rflow semantics, Semantic Core v1, global operator catalog, IR schemas and ABIs remain unchanged.

## 14. Implementation ledger

| Component | Status in this change |
|---|---|
| Profile-local registries and structural record validators | partial; Reaper-authored source and tests added |
| Symbolic Lexer | specified |
| Rupture Parser / lossless CST | specified |
| Canonical Symbolic AST producer | specified; schema added |
| Mathematical Registry | specified; namespace seed, no executable mathematics |
| Geometric Engine | specified; descriptors/rules, no numeric engine |
| Operation Registry | specified; families, no generic executor |
| Action Composer | specified; type/effect contract, no execution |
| Assembly Engine | specified; manifest contract, no launch |
| Verified Lowering | specified; no source-to-IR producer |
| Conformance Generator | specified; manifest only, no automatic generator |

**Invariant:** preserve source exactly; normalize meaning once; lower only what Reaper can verify.
