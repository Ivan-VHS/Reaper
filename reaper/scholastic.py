"""Scholastic natural-deduction and disputation primitives for Reaper.

The proof kernel is deliberately small and auditable. It implements intuitionistic
propositional natural deduction; it does not claim first-order quantifier or
classical proof support.
"""
from __future__ import annotations

import hashlib
import json
import re
from dataclasses import dataclass
from typing import Any


SCHEMA = "reaper.scholastic.proof/v1"
MAX_PROOF_STEPS = 2048
MAX_FORMULA_LENGTH = 4096
MAX_FORMULA_TOKENS = 512
MAX_FORMULA_DEPTH = 128
MAX_LABEL_LENGTH = 128
MAX_ARGUMENT_LENGTH = 8192


class ScholasticError(ValueError):
    """Invalid formula, derivation step, or disputation transition."""


@dataclass(frozen=True, slots=True)
class Formula:
    kind: str
    args: tuple["Formula", ...] = ()
    atom: str | None = None

    def render(self) -> str:
        if self.kind == "atom":
            assert self.atom is not None
            return self.atom
        if self.kind == "top":
            return "⊤"
        if self.kind == "bottom":
            return "⊥"
        if self.kind == "not":
            return f"¬{self.args[0].render()}"
        symbols = {"and": "∧", "or": "∨", "implies": "→", "iff": "↔"}
        if self.kind not in symbols:
            raise ScholasticError(f"unknown formula kind: {self.kind}")
        return f"({self.args[0].render()} {symbols[self.kind]} {self.args[1].render()})"

    def to_data(self) -> dict[str, Any]:
        result: dict[str, Any] = {"kind": self.kind}
        if self.atom is not None:
            result["atom"] = self.atom
        if self.args:
            result["args"] = [argument.to_data() for argument in self.args]
        return result


_TOKEN = re.compile(
    r'\s*(<->|<=>|↔|->|=>|→|&&|\|\||[()!&|¬∧∨⊤⊥]|"(?:\\.|[^"\\])*"|[A-Za-z_][A-Za-z0-9_.]*)'
)


def _tokenize_formula(source: str) -> list[str]:
    if not isinstance(source, str):
        raise ScholasticError("a proposition must be supplied as text or Formula")
    if not source.strip():
        raise ScholasticError("a proposition cannot be empty")
    if len(source) > MAX_FORMULA_LENGTH:
        raise ScholasticError(f"formula length limit ({MAX_FORMULA_LENGTH}) exceeded")
    source = source.strip()

    tokens: list[str] = []
    offset = 0
    while offset < len(source):
        match = _TOKEN.match(source, offset)
        if match is None:
            raise ScholasticError(f"invalid formula token at character {offset + 1}")
        tokens.append(match.group(1))
        if len(tokens) > MAX_FORMULA_TOKENS:
            raise ScholasticError(f"formula token limit ({MAX_FORMULA_TOKENS}) exceeded")
        offset = match.end()

    nesting = 0
    maximum_nesting = 0
    unary_depth = 0
    maximum_unary_depth = 0
    implication_count = 0
    for token in tokens:
        if token == "(":
            nesting += 1
            maximum_nesting = max(maximum_nesting, nesting)
        elif token == ")":
            nesting -= 1
        if token in {"not", "¬", "!"}:
            unary_depth += 1
            maximum_unary_depth = max(maximum_unary_depth, unary_depth)
        else:
            unary_depth = 0
        if token in {"->", "=>", "→", "implies"}:
            implication_count += 1
    if max(maximum_nesting, maximum_unary_depth, implication_count) > MAX_FORMULA_DEPTH:
        raise ScholasticError(f"formula nesting limit ({MAX_FORMULA_DEPTH}) exceeded")
    return tokens


class _FormulaParser:
    def __init__(self, tokens: list[str]) -> None:
        self.tokens = tokens
        self.index = 0

    def parse(self) -> Formula:
        result = self._iff()
        if self.index != len(self.tokens):
            raise ScholasticError(f"unexpected formula token {self.tokens[self.index]!r}")
        return result

    def _peek(self) -> str | None:
        return self.tokens[self.index] if self.index < len(self.tokens) else None

    def _take(self) -> str:
        token = self._peek()
        if token is None:
            raise ScholasticError("formula ended where an expression was required")
        self.index += 1
        return token

    def _accept(self, *choices: str) -> str | None:
        if self._peek() in choices:
            return self._take()
        return None

    def _iff(self) -> Formula:
        left = self._implication()
        if self._accept("<->", "<=>", "↔", "iff"):
            right = self._implication()
            if self._peek() in {"<->", "<=>", "↔", "iff"}:
                raise ScholasticError("equivalence is non-associative; add parentheses")
            return Formula("iff", (left, right))
        return left

    def _implication(self) -> Formula:
        left = self._or()
        if self._accept("->", "=>", "→", "implies"):
            return Formula("implies", (left, self._implication()))
        return left

    def _or(self) -> Formula:
        left = self._and()
        while self._accept("or", "∨", "|", "||"):
            left = Formula("or", (left, self._and()))
        return left

    def _and(self) -> Formula:
        left = self._unary()
        while self._accept("and", "∧", "&", "&&"):
            left = Formula("and", (left, self._unary()))
        return left

    def _unary(self) -> Formula:
        if self._accept("not", "¬", "!"):
            return Formula("not", (self._unary(),))
        return self._primary()

    def _primary(self) -> Formula:
        token = self._take()
        if token == "(":
            result = self._iff()
            if not self._accept(")"):
                raise ScholasticError("expected ')' in formula")
            return result
        if token == ")":
            raise ScholasticError("unexpected ')' in formula")
        if token in {"⊤", "top", "true"}:
            return Formula("top")
        if token in {"⊥", "bottom", "false"}:
            return Formula("bottom")
        if token.startswith('"'):
            try:
                value = json.loads(token)
            except json.JSONDecodeError as error:
                raise ScholasticError("invalid quoted proposition name") from error
            if not value:
                raise ScholasticError("a quoted proposition name cannot be empty")
            return Formula("atom", atom=value)
        if token in {"and", "or", "implies", "iff", "->", "=>", "→", "<->", "<=>"}:
            raise ScholasticError(f"operator {token!r} has no left operand")
        return Formula("atom", atom=token)


def parse_formula(source: str | Formula) -> Formula:
    if isinstance(source, Formula):
        return source
    return _FormulaParser(_tokenize_formula(source)).parse()


def _label(value: Any, name: str = "label") -> str:
    if not isinstance(value, str) or not value.strip():
        raise ScholasticError(f"{name} must be non-empty text")
    normalized = value.strip()
    if len(normalized) > MAX_LABEL_LENGTH:
        raise ScholasticError(f"{name} exceeds {MAX_LABEL_LENGTH} characters")
    return normalized


@dataclass(frozen=True, slots=True)
class ProofStep:
    label: str
    rule: str
    conclusion: Formula
    premises: tuple[str, ...] = ()
    extra: Formula | None = None

    def to_data(self) -> dict[str, Any]:
        result: dict[str, Any] = {
            "label": self.label,
            "rule": self.rule,
            "conclusion": self.conclusion.to_data(),
            "premises": list(self.premises),
        }
        if self.extra is not None:
            result["extra"] = self.extra.to_data()
        return result


@dataclass(frozen=True, slots=True)
class ProofContext:
    steps: tuple[ProofStep, ...] = ()


@dataclass(frozen=True, slots=True)
class ProofCertificate:
    schema: str
    theorem: str
    root: str
    formula: Formula
    steps: tuple[ProofStep, ...]
    digest: str

    def to_data(self) -> dict[str, Any]:
        return {
            "schema": self.schema,
            "theorem": self.theorem,
            "root": self.root,
            "formula": self.formula.to_data(),
            "steps": [step.to_data() for step in self.steps],
            "digest": self.digest,
        }


def _step_map(context: ProofContext) -> dict[str, ProofStep]:
    return {step.label: step for step in context.steps}


def _verify_context(context: ProofContext) -> tuple[dict[str, frozenset[str]], dict[str, ProofStep]]:
    if not isinstance(context, ProofContext):
        raise ScholasticError("expected a Scholastic proof context")
    if len(context.steps) > MAX_PROOF_STEPS:
        raise ScholasticError(f"proof step limit ({MAX_PROOF_STEPS}) exceeded")

    known: dict[str, ProofStep] = {}
    open_by_label: dict[str, frozenset[str]] = {}

    for step in context.steps:
        if not isinstance(step, ProofStep):
            raise ScholasticError("proof context contains an invalid step")
        if step.label in known:
            raise ScholasticError(f"duplicate proof label {step.label!r}")
        if not step.label or len(step.label) > MAX_LABEL_LENGTH:
            raise ScholasticError("proof step has an invalid label")
        if not isinstance(step.conclusion, Formula):
            raise ScholasticError(f"step {step.label!r} has an invalid conclusion")
        if any(reference not in known for reference in step.premises):
            raise ScholasticError(f"step {step.label!r} references an unknown or future step")

        premises = [known[reference] for reference in step.premises]
        premise_open = [open_by_label[reference] for reference in step.premises]
        open_assumptions = frozenset().union(*premise_open) if premise_open else frozenset()
        rule = step.rule

        if rule in {"assumption", "axiom", "truth_intro"}:
            if step.premises or step.extra is not None:
                raise ScholasticError(f"{rule} cannot have premises or extra data")
            if rule == "assumption":
                if step.conclusion.kind in {"top", "bottom"}:
                    raise ScholasticError("use truth_intro for truth; do not assume logical constants")
                open_assumptions = frozenset({step.label})
            elif rule == "truth_intro":
                if step.conclusion.kind != "top":
                    raise ScholasticError("truth_intro must conclude ⊤")
        elif rule == "modus_ponens":
            if len(premises) != 2 or step.extra is not None:
                raise ScholasticError("modus_ponens needs an implication and its antecedent")
            implication, antecedent = (item.conclusion for item in premises)
            if implication.kind != "implies" or implication.args[0] != antecedent:
                raise ScholasticError("modus_ponens antecedent does not match the implication")
            if step.conclusion != implication.args[1]:
                raise ScholasticError("modus_ponens conclusion does not match the implication")
        elif rule == "and_intro":
            if len(premises) != 2 or step.extra is not None:
                raise ScholasticError("and_intro needs exactly two premise references")
            expected = Formula("and", (premises[0].conclusion, premises[1].conclusion))
            if step.conclusion != expected:
                raise ScholasticError("and_intro conclusion does not match its premises")
        elif rule in {"and_left", "and_right"}:
            if len(premises) != 1 or step.extra is not None:
                raise ScholasticError(f"{rule} needs exactly one conjunction")
            conjunction = premises[0].conclusion
            index = 0 if rule == "and_left" else 1
            if conjunction.kind != "and" or step.conclusion != conjunction.args[index]:
                raise ScholasticError(f"{rule} conclusion does not match its conjunction")
        elif rule in {"or_left", "or_right"}:
            if len(premises) != 1 or step.extra is None:
                raise ScholasticError(f"{rule} needs one premise and an alternative formula")
            source = premises[0].conclusion
            expected = (
                Formula("or", (source, step.extra))
                if rule == "or_left"
                else Formula("or", (step.extra, source))
            )
            if step.conclusion != expected:
                raise ScholasticError(f"{rule} conclusion does not match its premise")
        elif rule == "imp_intro":
            if len(premises) != 2 or step.extra is not None:
                raise ScholasticError("imp_intro needs an assumption and a consequence")
            assumption, consequence = premises
            consequence_open = open_by_label[step.premises[1]]
            if assumption.rule != "assumption" or assumption.label not in consequence_open:
                raise ScholasticError("imp_intro must discharge an assumption used by the consequence")
            expected = Formula("implies", (assumption.conclusion, consequence.conclusion))
            if step.conclusion != expected:
                raise ScholasticError("imp_intro conclusion does not match the discharged proof")
            open_assumptions = frozenset(set(consequence_open) - {assumption.label})
        elif rule == "contradiction":
            if len(premises) != 2 or step.extra is not None:
                raise ScholasticError("contradiction needs a proposition and its negation")
            left, right = (item.conclusion for item in premises)
            valid = (
                left.kind == "not" and left.args[0] == right
            ) or (
                right.kind == "not" and right.args[0] == left
            )
            if not valid or step.conclusion.kind != "bottom":
                raise ScholasticError("contradiction requires P and ¬P and concludes ⊥")
        elif rule == "not_intro":
            if len(premises) != 2 or step.extra is not None:
                raise ScholasticError("not_intro needs an assumption and a contradiction")
            assumption, contradiction = premises
            contradiction_open = open_by_label[step.premises[1]]
            if assumption.rule != "assumption" or assumption.label not in contradiction_open:
                raise ScholasticError("not_intro must discharge an assumption used by the contradiction")
            if contradiction.conclusion.kind != "bottom":
                raise ScholasticError("not_intro requires a proof of ⊥")
            expected = Formula("not", (assumption.conclusion,))
            if step.conclusion != expected:
                raise ScholasticError("not_intro conclusion does not negate its assumption")
            open_assumptions = frozenset(set(contradiction_open) - {assumption.label})
        elif rule == "or_elim":
            if len(premises) != 5 or step.extra is not None:
                raise ScholasticError("or_elim needs a disjunction and two assumption/consequence branches")
            disjunction, left_assumption, left_consequence, right_assumption, right_consequence = premises
            if disjunction.conclusion.kind != "or":
                raise ScholasticError("or_elim source must be a disjunction")
            if left_assumption.rule != "assumption" or left_assumption.conclusion != disjunction.conclusion.args[0]:
                raise ScholasticError("or_elim left assumption must match the left disjunct")
            if right_assumption.rule != "assumption" or right_assumption.conclusion != disjunction.conclusion.args[1]:
                raise ScholasticError("or_elim right assumption must match the right disjunct")
            left_open = open_by_label[step.premises[2]]
            right_open = open_by_label[step.premises[4]]
            if left_assumption.label not in left_open or right_assumption.label not in right_open:
                raise ScholasticError("or_elim must use and discharge both branch assumptions")
            if left_consequence.conclusion != right_consequence.conclusion or step.conclusion != left_consequence.conclusion:
                raise ScholasticError("or_elim branches must prove the same conclusion")
            open_assumptions = frozenset(
                set(open_by_label[step.premises[0]])
                | (set(left_open) - {left_assumption.label})
                | (set(right_open) - {right_assumption.label})
            )
        elif rule == "ex_falso":
            if len(premises) != 1 or premises[0].conclusion.kind != "bottom" or step.extra is None:
                raise ScholasticError("ex_falso needs ⊥ and an explicit target proposition")
            if step.conclusion != step.extra:
                raise ScholasticError("ex_falso conclusion differs from its target proposition")
        elif rule == "iff_intro":
            if len(premises) != 2 or step.extra is not None:
                raise ScholasticError("iff_intro needs proofs in both directions")
            forward, backward = (item.conclusion for item in premises)
            if (
                forward.kind != "implies"
                or backward.kind != "implies"
                or forward.args != tuple(reversed(backward.args))
                or step.conclusion != Formula("iff", forward.args)
            ):
                raise ScholasticError("iff_intro requires A → B and B → A")
        elif rule in {"iff_left", "iff_right"}:
            if len(premises) != 1 or step.extra is not None:
                raise ScholasticError(f"{rule} needs one equivalence")
            equivalence = premises[0].conclusion
            if equivalence.kind != "iff":
                raise ScholasticError(f"{rule} source must be an equivalence")
            expected_args = equivalence.args if rule == "iff_left" else tuple(reversed(equivalence.args))
            if step.conclusion != Formula("implies", expected_args):
                raise ScholasticError(f"{rule} conclusion does not match its equivalence")

        else:
            raise ScholasticError(f"unknown proof rule {rule!r}")

        known[step.label] = step
        open_by_label[step.label] = open_assumptions

    return open_by_label, known


def scholastic_context() -> ProofContext:
    return ProofContext()


def _append(
    context: ProofContext,
    label: Any,
    rule: str,
    conclusion: Formula,
    premises: tuple[str, ...] = (),
    extra: Formula | None = None,
) -> ProofContext:
    _verify_context(context)
    normalized_label = _label(label)
    if normalized_label in _step_map(context):
        raise ScholasticError(f"proof label {normalized_label!r} already exists")
    if len(context.steps) >= MAX_PROOF_STEPS:
        raise ScholasticError(f"proof step limit ({MAX_PROOF_STEPS}) exceeded")
    updated = ProofContext(context.steps + (
        ProofStep(normalized_label, rule, conclusion, premises, extra),
    ))
    _verify_context(updated)
    return updated


def scholastic_assume(context: ProofContext, label: str, proposition: str | Formula) -> ProofContext:
    return _append(context, label, "assumption", parse_formula(proposition))


def scholastic_axiom(context: ProofContext, label: str, proposition: str | Formula) -> ProofContext:
    return _append(context, label, "axiom", parse_formula(proposition))


def scholastic_truth(context: ProofContext, label: str) -> ProofContext:
    return _append(context, label, "truth_intro", Formula("top"))


def scholastic_modus_ponens(
    context: ProofContext, label: str, implication_ref: str, antecedent_ref: str
) -> ProofContext:
    _, steps = _verify_context(context)
    implication = _reference(steps, implication_ref)
    antecedent = _reference(steps, antecedent_ref)
    if implication.conclusion.kind != "implies" or implication.conclusion.args[0] != antecedent.conclusion:
        raise ScholasticError("modus_ponens antecedent does not match the implication")
    return _append(context, label, "modus_ponens", implication.conclusion.args[1],
                   (_label(implication_ref), _label(antecedent_ref)))


def scholastic_and_intro(
    context: ProofContext, label: str, left_ref: str, right_ref: str
) -> ProofContext:
    _, steps = _verify_context(context)
    left = _reference(steps, left_ref)
    right = _reference(steps, right_ref)
    return _append(context, label, "and_intro",
                   Formula("and", (left.conclusion, right.conclusion)),
                   (_label(left_ref), _label(right_ref)))


def _and_elim(context: ProofContext, label: str, conjunction_ref: str, side: int) -> ProofContext:
    _, steps = _verify_context(context)
    conjunction = _reference(steps, conjunction_ref)
    if conjunction.conclusion.kind != "and":
        raise ScholasticError("conjunction elimination requires an A ∧ B premise")
    rule = "and_left" if side == 0 else "and_right"
    return _append(context, label, rule, conjunction.conclusion.args[side], (_label(conjunction_ref),))


def scholastic_and_left(context: ProofContext, label: str, conjunction_ref: str) -> ProofContext:
    return _and_elim(context, label, conjunction_ref, 0)


def scholastic_and_right(context: ProofContext, label: str, conjunction_ref: str) -> ProofContext:
    return _and_elim(context, label, conjunction_ref, 1)


def scholastic_or_left(
    context: ProofContext, label: str, source_ref: str, alternative: str | Formula
) -> ProofContext:
    _, steps = _verify_context(context)
    source = _reference(steps, source_ref)
    other = parse_formula(alternative)
    return _append(context, label, "or_left",
                   Formula("or", (source.conclusion, other)), (_label(source_ref),), other)


def scholastic_or_right(
    context: ProofContext, label: str, alternative: str | Formula, source_ref: str
) -> ProofContext:
    _, steps = _verify_context(context)
    source = _reference(steps, source_ref)
    other = parse_formula(alternative)
    return _append(context, label, "or_right",
                   Formula("or", (other, source.conclusion)), (_label(source_ref),), other)


def scholastic_or_elim(
    context: ProofContext, label: str, disjunction_ref: str,
    left_assumption_ref: str, left_consequence_ref: str,
    right_assumption_ref: str, right_consequence_ref: str,
) -> ProofContext:
    _, steps = _verify_context(context)
    refs = (disjunction_ref, left_assumption_ref, left_consequence_ref,
            right_assumption_ref, right_consequence_ref)
    resolved = [_reference(steps, reference) for reference in refs]
    disjunction, left_assumption, left_consequence, right_assumption, right_consequence = resolved
    if disjunction.conclusion.kind != "or":
        raise ScholasticError("or_elim source must be a disjunction")
    if left_assumption.rule != "assumption" or left_assumption.conclusion != disjunction.conclusion.args[0]:
        raise ScholasticError("or_elim left assumption must match the left disjunct")
    if right_assumption.rule != "assumption" or right_assumption.conclusion != disjunction.conclusion.args[1]:
        raise ScholasticError("or_elim right assumption must match the right disjunct")
    if left_consequence.conclusion != right_consequence.conclusion:
        raise ScholasticError("or_elim branches must prove the same conclusion")
    return _append(context, label, "or_elim", left_consequence.conclusion,
                   tuple(_label(reference) for reference in refs))

def scholastic_imp_intro(
    context: ProofContext, label: str, assumption_ref: str, consequence_ref: str
) -> ProofContext:
    _, steps = _verify_context(context)
    assumption = _reference(steps, assumption_ref)
    consequence = _reference(steps, consequence_ref)
    return _append(context, label, "imp_intro",
                   Formula("implies", (assumption.conclusion, consequence.conclusion)),
                   (_label(assumption_ref), _label(consequence_ref)))


def scholastic_contradiction(
    context: ProofContext, label: str, proposition_ref: str, negation_ref: str
) -> ProofContext:
    _, steps = _verify_context(context)
    left = _reference(steps, proposition_ref)
    right = _reference(steps, negation_ref)
    valid = (
        left.conclusion.kind == "not" and left.conclusion.args[0] == right.conclusion
    ) or (
        right.conclusion.kind == "not" and right.conclusion.args[0] == left.conclusion
    )
    if not valid:
        raise ScholasticError("contradiction requires P and ¬P")
    return _append(context, label, "contradiction", Formula("bottom"),
                   (_label(proposition_ref), _label(negation_ref)))


def scholastic_not_intro(
    context: ProofContext, label: str, assumption_ref: str, contradiction_ref: str
) -> ProofContext:
    open_by_label, steps = _verify_context(context)
    assumption = _reference(steps, assumption_ref)
    contradiction = _reference(steps, contradiction_ref)
    if (
        assumption.rule != "assumption"
        or contradiction.conclusion.kind != "bottom"
        or assumption.label not in open_by_label[_label(contradiction_ref)]
    ):
        raise ScholasticError("not_intro needs an assumption used by a proof of ⊥")
    return _append(context, label, "not_intro", Formula("not", (assumption.conclusion,)),
                   (_label(assumption_ref), _label(contradiction_ref)))


def scholastic_ex_falso(
    context: ProofContext, label: str, contradiction_ref: str, target: str | Formula
) -> ProofContext:
    _, steps = _verify_context(context)
    contradiction = _reference(steps, contradiction_ref)
    if contradiction.conclusion.kind != "bottom":
        raise ScholasticError("ex_falso requires a proof of ⊥")
    formula = parse_formula(target)
    return _append(context, label, "ex_falso", formula, (_label(contradiction_ref),), formula)


def scholastic_iff_intro(
    context: ProofContext, label: str, forward_ref: str, backward_ref: str
) -> ProofContext:
    _, steps = _verify_context(context)
    forward = _reference(steps, forward_ref).conclusion
    backward = _reference(steps, backward_ref).conclusion
    if forward.kind != "implies" or backward.kind != "implies" or forward.args != tuple(reversed(backward.args)):
        raise ScholasticError("iff_intro requires A → B and B → A")
    return _append(context, label, "iff_intro", Formula("iff", forward.args),
                   (_label(forward_ref), _label(backward_ref)))


def _iff_elim(context: ProofContext, label: str, equivalence_ref: str, side: int) -> ProofContext:
    _, steps = _verify_context(context)
    equivalence = _reference(steps, equivalence_ref).conclusion
    if equivalence.kind != "iff":
        raise ScholasticError("equivalence elimination requires A ↔ B")
    args = equivalence.args if side == 0 else tuple(reversed(equivalence.args))
    return _append(context, label, "iff_left" if side == 0 else "iff_right",
                   Formula("implies", args), (_label(equivalence_ref),))


def scholastic_iff_left(context: ProofContext, label: str, equivalence_ref: str) -> ProofContext:
    return _iff_elim(context, label, equivalence_ref, 0)


def scholastic_iff_right(context: ProofContext, label: str, equivalence_ref: str) -> ProofContext:
    return _iff_elim(context, label, equivalence_ref, 1)


def _reference(steps: dict[str, ProofStep], reference: Any) -> ProofStep:
    name = _label(reference, "proof reference")
    try:
        return steps[name]
    except KeyError as error:
        raise ScholasticError(f"unknown proof reference {name!r}") from error


def scholastic_theorem(
    context: ProofContext, theorem: str, proof_ref: str
) -> ProofCertificate:
    open_by_label, steps = _verify_context(context)
    root = _label(proof_ref, "proof reference")
    try:
        proof = steps[root]
    except KeyError as error:
        raise ScholasticError(f"unknown proof reference {root!r}") from error
    unresolved = sorted(open_by_label[root])
    if unresolved:
        raise ScholasticError(
            "theorem has undischarged assumptions: " + ", ".join(unresolved)
        )
    theorem_name = _label(theorem, "theorem name")
    payload = {
        "schema": SCHEMA,
        "theorem": theorem_name,
        "root": root,
        "formula": proof.conclusion.to_data(),
        "steps": [step.to_data() for step in context.steps],
    }
    digest = hashlib.sha256(
        json.dumps(payload, ensure_ascii=False, sort_keys=True, separators=(",", ":")).encode("utf-8")
    ).hexdigest()
    return ProofCertificate(SCHEMA, theorem_name, root, proof.conclusion, context.steps, digest)


def scholastic_verify(certificate: Any) -> bool:
    try:
        if not isinstance(certificate, ProofCertificate) or certificate.schema != SCHEMA:
            return False
        context = ProofContext(certificate.steps)
        open_by_label, steps = _verify_context(context)
        root = _label(certificate.root, "proof reference")
        proof = _reference(steps, root)
        if open_by_label[root] or proof.conclusion != certificate.formula:
            return False
        payload = {
            "schema": certificate.schema,
            "theorem": _label(certificate.theorem, "theorem name"),
            "root": root,
            "formula": certificate.formula.to_data(),
            "steps": [step.to_data() for step in certificate.steps],
        }
        expected = hashlib.sha256(
            json.dumps(payload, ensure_ascii=False, sort_keys=True, separators=(",", ":")).encode("utf-8")
        ).hexdigest()
        return expected == certificate.digest
    except (ScholasticError, TypeError, ValueError, AttributeError):
        return False


def scholastic_explain(certificate: Any) -> dict[str, Any]:
    if not scholastic_verify(certificate):
        raise ScholasticError("cannot explain an invalid proof certificate")
    return {
        "theorem": certificate.theorem,
        "formula": certificate.formula.render(),
        "root": certificate.root,
        "steps": [step.to_data() for step in certificate.steps],
        "verified": True,
        "digest": certificate.digest,
    }


def scholastic_steps(context: ProofContext) -> list[dict[str, Any]]:
    _verify_context(context)
    return [step.to_data() for step in context.steps]


def scholastic_question(title: str, thesis: str | Formula) -> "Disputation":
    normalized_title = _label(title, "question title")
    return Disputation(normalized_title, parse_formula(thesis))


@dataclass(frozen=True, slots=True)
class Disputation:
    title: str
    thesis: Formula
    objections: tuple[tuple[str, str], ...] = ()
    counterpoints: tuple[tuple[str, str], ...] = ()
    response: str | None = None
    replies: tuple[tuple[str, str], ...] = ()
    determination: ProofCertificate | None = None


def _argument_text(value: Any, field_name: str) -> str:
    if not isinstance(value, str) or not value.strip():
        raise ScholasticError(f"{field_name} must be non-empty text")
    text = value.strip()
    if len(text) > MAX_ARGUMENT_LENGTH:
        raise ScholasticError(f"{field_name} exceeds {MAX_ARGUMENT_LENGTH} characters")
    return text


def scholastic_objection(
    question: Disputation, label: str, argument: str
) -> Disputation:
    _require_open_disputation(question)
    name = _label(label, "objection label")
    if any(existing == name for existing, _ in question.objections):
        raise ScholasticError(f"objection {name!r} already exists")
    return Disputation(
        question.title, question.thesis,
        question.objections + ((name, _argument_text(argument, "objection")),),
        question.counterpoints, question.response, question.replies, question.determination,
    )


def scholastic_sed_contra(
    question: Disputation, label: str, argument: str
) -> Disputation:
    _require_open_disputation(question)
    name = _label(label, "counterpoint label")
    if any(existing == name for existing, _ in question.counterpoints):
        raise ScholasticError(f"counterpoint {name!r} already exists")
    return Disputation(
        question.title, question.thesis, question.objections,
        question.counterpoints + ((name, _argument_text(argument, "sed contra")),),
        question.response, question.replies, question.determination,
    )


def scholastic_respondeo(question: Disputation, response: str) -> Disputation:
    _require_open_disputation(question)
    if question.response is not None:
        raise ScholasticError("respondeo has already been supplied")
    return Disputation(
        question.title, question.thesis, question.objections, question.counterpoints,
        _argument_text(response, "respondeo"), question.replies, question.determination,
    )


def scholastic_reply(
    question: Disputation, objection_label: str, response: str
) -> Disputation:
    _require_open_disputation(question)
    name = _label(objection_label, "objection reference")
    if not any(existing == name for existing, _ in question.objections):
        raise ScholasticError(f"unknown objection {name!r}")
    if any(existing == name for existing, _ in question.replies):
        raise ScholasticError(f"objection {name!r} already has a reply")
    return Disputation(
        question.title, question.thesis, question.objections, question.counterpoints,
        question.response,
        question.replies + ((name, _argument_text(response, "reply")),),
        question.determination,
    )


def scholastic_determine(
    question: Disputation, certificate: ProofCertificate
) -> Disputation:
    _require_open_disputation(question)
    if question.response is None:
        raise ScholasticError("respondeo must be provided before determinatio")
    if not scholastic_verify(certificate):
        raise ScholasticError("determinatio requires a verified theorem certificate")
    if certificate.formula != question.thesis:
        raise ScholasticError("the proof certificate does not establish the stated thesis")
    if len(question.replies) != len(question.objections):
        raise ScholasticError("every objection must receive an explicit reply")
    return Disputation(
        question.title, question.thesis, question.objections, question.counterpoints,
        question.response, question.replies, certificate,
    )


def _require_disputation(value: Any) -> None:
    if not isinstance(value, Disputation):
        raise ScholasticError("expected a Scholastic disputation")


def _require_open_disputation(value: Any) -> None:
    _require_disputation(value)
    if value.determination is not None:
        raise ScholasticError("a determined disputation cannot be changed")


def scholastic_argument_report(question: Disputation) -> dict[str, Any]:
    _require_disputation(question)
    return {
        "schema": "reaper.scholastic.disputation/v1",
        "title": question.title,
        "thesis": question.thesis.render(),
        "objections": [{"label": label, "argument": text} for label, text in question.objections],
        "sed_contra": [{"label": label, "argument": text} for label, text in question.counterpoints],
        "respondeo": question.response,
        "replies": [{"objection": label, "response": text} for label, text in question.replies],
        "status": "determined" if question.determination is not None else "open",
        "determination": (
            scholastic_explain(question.determination)
            if question.determination is not None else None
        ),
    }


__all__ = [
    "Disputation", "Formula", "ProofCertificate", "ProofContext", "ProofStep",
    "ScholasticError", "parse_formula", "scholastic_context", "scholastic_assume",
    "scholastic_axiom", "scholastic_truth", "scholastic_modus_ponens",
    "scholastic_and_intro", "scholastic_and_left", "scholastic_and_right",
    "scholastic_or_left", "scholastic_or_right", "scholastic_or_elim", "scholastic_imp_intro",
    "scholastic_contradiction", "scholastic_not_intro", "scholastic_ex_falso",
    "scholastic_iff_intro", "scholastic_iff_left", "scholastic_iff_right",
    "scholastic_theorem", "scholastic_verify", "scholastic_explain",
    "scholastic_steps", "scholastic_question", "scholastic_objection",
    "scholastic_sed_contra", "scholastic_respondeo", "scholastic_reply",
    "scholastic_determine", "scholastic_argument_report",
]
