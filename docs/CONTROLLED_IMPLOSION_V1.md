# Controlled Implosion Standard v1

**Status:** repository architecture and change-review standard; no language semantics or runtime behavior are changed by this documentation change.

## 1. Meaning and scope

*Implosion* has separate physical, phonetic and figurative meanings. Physically it is inward collapse under an imbalance of pressure or converging forces; in phonetics it names a class of glottalic-ingressive stop sounds; organizational research uses it for internally contributed system failure.

Reaper adopts **controlled implosion** as a local engineering method: converge overlapping syntax, semantic rules and backend assumptions into the smallest verified language core, while preserving explicit effect boundaries, source identity and independent backend qualification. This is an analogy defined here, not an established compiler theory term.

## 2. Canonical convergence target

`source (.rpr / .ka) → lexer/parser → semantic core → typed IR and verification → qualified backend`

The convergence point is the normative Semantic Core, grammar, typed contracts and versioned conformance corpus. The Python reference runtime remains the behavioral reference only to the extent stated by current maturity documentation; no compatibility path becomes authoritative merely by being widely used. The native C17, VM, LSP/DAP, Studio and VOLT//15 surfaces retain separate capability gates.

## 3. Non-negotiable invariants

- One canonical meaning for every accepted construct.
- `.rpr` and `.ka` profiles map to the same canonical semantics where the language contract says they do.
- Unsupported syntax or backend capability is rejected or reported as unsupported; it is never guessed.
- Effects such as I/O, state mutation, native FFI and privileged host operations stay explicit.
- Stable diagnostics and source spans remain available across tools.
- A successful build or parse is not proof of backend parity.
- Existing source compatibility, serialized IR, ABI and execution order survive unless a versioned migration authorizes change.

## 4. Application procedure

1. Map every construct to its grammar rule, semantic rule, IR representation, runtime behavior and conformance cases.
2. Mark each implementation as canonical, compatibility, experimental, partial or retired.
3. Identify semantic duplication between parser checks, runtime guards and backend-specific rules.
4. Move shared meaning into the normative contract; retain backend-specific implementation only where capability genuinely differs.
5. Add positive, negative, malformed-input, boundary and differential tests before changing the implementation.
6. Converge one semantic family at a time; preserve old behavior through an adapter or explicit version gate.
7. Retire duplicated logic only after all supported backends pass the same corpus.

## 5. Acceptance evidence

Require grammar and Semantic Core consistency, conformance corpus coverage, deterministic diagnostics, source-to-IR traceability, effect-boundary tests and backend-specific capability reporting. Compare dependency cycles, duplicate semantic predicates, number of competing sources of truth and conformance coverage before and after a change. Do not treat fewer files or fewer language features as success by themselves.

## 6. Stop conditions

Stop if a proposed simplification erases a distinction required by the language, weakens effect checking, makes a partial backend appear complete, loses source locations, silently changes ordering or numeric behavior, or makes the reference and native paths disagree without an explicit compatibility decision.

## 7. Terminology note

“Controlled implosion” in Reaper means disciplined semantic convergence. It does not describe phonetic articulation, a physical collapse, or a destructive rewrite of the language.

## Sources

- [Etymology of implosion](https://www.etymonline.com/word/implosion).
- [International Phonetic Association research: articulatory possibilities for implosives](https://www.cambridge.org/core/journals/journal-of-the-international-phonetic-association/article/abs/articulatory-possibilities-for-implosives/4B9C336830022F75F74A8EDA1524E5BC).
- [Bozeman, “Toward a Theory of Organizational Implosion”](https://doi.org/10.1177/0275074010381781).
