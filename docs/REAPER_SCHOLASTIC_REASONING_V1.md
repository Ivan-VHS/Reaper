# Reaper Scholastic Reasoning v1

**Contract:** `reaper.scholastic.proof/v1`  
**Disputation contract:** `reaper.scholastic.disputation/v1`  
**Implementation:** shared Reaper runtime built-ins (`treewalk` and bytecode VM)  
**Status:** implemented for the reference runtime; native AOT lowering is not claimed.

## Purpose

Scholastic Reasoning adds an explicit, machine-checkable way to formulate theses, record premises, derive consequences, verify proof steps, and organize a disputation. It is a language facility exposed as ordinary Reaper built-ins; it does not add reserved words or change the existing parser grammar.

The proof kernel implements **intuitionistic propositional natural deduction**. It does not claim first-order quantifier support, a complete Aristotelian syllogistic calculus, classical excluded middle, or an automated theorem prover. Formula input is bounded to 4,096 characters, 512 tokens and nesting depth 128; proof contexts are bounded to 2,048 steps.

## Formula language

Atoms are ASCII identifiers such as `P`, `Human`, or `human_is_mortal`. A proposition containing spaces or punctuation can be quoted as a JSON-style string. Parentheses control grouping.

| Meaning | Accepted spellings |
|---|---|
| Negation | `not P`, `¬P`, `!P` |
| Conjunction | `P and Q`, `P ∧ Q`, `P & Q` |
| Disjunction | `P or Q`, `P ∨ Q`, `P \| Q` |
| Implication | `P -> Q`, `P → Q`, `P implies Q` |
| Equivalence | `P <-> Q`, `P ↔ Q`, `P iff Q` |
| Truth / falsity | `true` / `top` / `⊤`; `false` / `bottom` / `⊥` |

Precedence, from tightest to loosest: negation, conjunction, disjunction, implication, equivalence. Implication is right-associative; equivalence is non-associative. Formula length is bounded.

## Proof API

Proof contexts are immutable values. Each operation returns a new context, so Reaper code can use `make` bindings without hidden mutation.

| Built-in | Purpose |
|---|---|
| `scholastic_context()` | Start an empty proof context |
| `scholastic_assume(ctx, label, formula)` | Add a scoped assumption |
| `scholastic_axiom(ctx, label, formula)` | Add an explicit axiom/premise |
| `scholastic_truth(ctx, label)` | Introduce `⊤` |
| `scholastic_modus_ponens(ctx, label, implication, antecedent)` | Derive the consequent |
| `scholastic_and_intro(ctx, label, left, right)` | Introduce conjunction |
| `scholastic_and_left/right(ctx, label, conjunction)` | Eliminate conjunction |
| `scholastic_or_left/right(ctx, label, source, alternative)` | Introduce disjunction |
| `scholastic_or_elim(ctx, label, disjunction, left_assumption, left_result, right_assumption, right_result)` | Eliminate disjunction by proving the same result in both branches |
| `scholastic_imp_intro(ctx, label, assumption, consequence)` | Discharge an assumption and introduce implication |
| `scholastic_contradiction(ctx, label, positive, negative)` | Derive `⊥` from `P` and `¬P` |
| `scholastic_not_intro(ctx, label, assumption, contradiction)` | Discharge an assumption and introduce negation |
| `scholastic_ex_falso(ctx, label, contradiction, target)` | Derive a target from `⊥` |
| `scholastic_iff_intro/left/right(...)` | Introduce or eliminate equivalence |
| `scholastic_theorem(ctx, title, proof_ref)` | Create a certificate for a closed derivation |
| `scholastic_verify(certificate)` | Re-check every inference and certificate digest |
| `scholastic_explain(certificate)` | Return a structured proof trace |
| `scholastic_steps(ctx)` | Return the derivation steps |
| `scholastic_normalize(formula)` | Parse and render a canonical formula |

Labels are unique within a proof context. References must point backward to existing steps. A theorem cannot be certified while its root derivation has open assumptions. The verifier recomputes inference validity and open-assumption sets; it does not trust the certificate's claimed conclusion or digest.

Axiom provenance is explicit: an axiom is accepted as a premise supplied by the program author. The kernel proves that the conclusion follows from those premises; it does **not** establish that an empirical or mathematical axiom is true. The SHA-256 digest is an integrity fingerprint, not a digital signature or proof of source authenticity.

## Disputation API

The structured disputation API models the scholastic order:

1. `scholastic_question(title, thesis)` — formulate the question and thesis.
2. `scholastic_objection(question, label, argument)` — record an objection.
3. `scholastic_sed_contra(question, label, argument)` — record a counterpoint.
4. `scholastic_respondeo(question, response)` — state the central answer.
5. `scholastic_reply(question, objection_label, response)` — answer an individual objection.
6. `scholastic_determine(question, certificate)` — determine the thesis only when a verified certificate proves it and every objection has a reply.
7. `scholastic_argument_report(question)` — export the structured argument.

Disputation values are immutable. Once determined, a disputation is closed to further edits. The written response and counterpoints are argumentative records, not machine-verified proof rules. Only the attached theorem certificate is checked by the proof kernel.

## Example

See [`examples/scholastic.rpr`](../examples/scholastic.rpr). It demonstrates an inference from two explicit premises and a complete structured objection/response sequence.

## Verification boundary

- Shared tree-walk/VM runtime built-ins are the supported execution surface.
- The current native AOT subset does not lower Scholastic objects or calls; no native compatibility is claimed.
- The kernel is deterministic and bounded to 2,048 proof steps and 4,096 characters per formula.
- No filesystem, network, process, FFI, or other host capability is introduced.
- Invalid references, mismatched premises, duplicate labels, open assumptions, malformed formulas, incomplete replies, or altered certificates fail explicitly.

Changes to this contract must update `reaper/scholastic.py`, the shared runtime registrations, tests, example, and this document together.
