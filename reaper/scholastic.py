"""Scholastic reasoning primitives for Reaper.

This module models arguments as inspectable objects. It deliberately separates
valid inference, truth of premises, and strength of evidence: a formally valid
proof with an unsupported premise is not reported as established knowledge.
"""
from __future__ import annotations

from dataclasses import asdict, dataclass, field
from enum import Enum
import json
import re
from typing import Iterable, Mapping, Sequence


class ScholasticError(ValueError):
    """A malformed argument or a violated reasoning contract."""

    def __init__(self, code: str, message: str) -> None:
        super().__init__(message)
        self.code = code


class Quantity(str, Enum):
    UNIVERSAL = "universal"
    PARTICULAR = "particular"


class Quality(str, Enum):
    AFFIRMATIVE = "affirmative"
    NEGATIVE = "negative"


class EpistemicStatus(str, Enum):
    AXIOM = "axiom"
    DEFINITION = "definition"
    OBSERVED = "observed"
    DERIVED = "derived"
    ASSUMED = "assumed"
    CONTESTED = "contested"
    UNKNOWN = "unknown"


class DisputationStatus(str, Enum):
    OPEN = "open"
    ANSWERED = "answered"
    DISTINGUISHED = "distinguished"
    WITHDRAWN = "withdrawn"
    UNRESOLVED = "unresolved"


class TermKind(str, Enum):
    SUBJECT = "subject"
    PREDICATE = "predicate"
    MIDDLE = "middle"
    CONCEPT = "concept"


def _bounded_text(value: str, field_name: str, limit: int = 240) -> str:
    if not isinstance(value, str):
        raise ScholasticError("RPR-SCH-0001", f"{field_name} must be text")
    normalized = value.strip()
    if not normalized or len(normalized) > limit or "\x00" in normalized:
        raise ScholasticError("RPR-SCH-0002", f"{field_name} is empty or too long")
    return normalized


def _identifier(value: str, field_name: str = "identifier") -> str:
    normalized = _bounded_text(value, field_name, 64)
    if not re.fullmatch(r"[a-zA-Z][a-zA-Z0-9._:-]*", normalized):
        raise ScholasticError("RPR-SCH-0003", f"{field_name} is not a stable identifier")
    return normalized


@dataclass(frozen=True, slots=True)
class Term:
    """A named concept with an explicit scope and semantic kind."""

    term_id: str
    label: str
    definition: str
    kind: TermKind = TermKind.CONCEPT
    scope: str = "declared"

    def __post_init__(self) -> None:
        object.__setattr__(self, "term_id", _identifier(self.term_id, "term_id"))
        object.__setattr__(self, "label", _bounded_text(self.label, "label", 120))
        object.__setattr__(self, "definition", _bounded_text(self.definition, "definition", 1000))
        object.__setattr__(self, "scope", _bounded_text(self.scope, "scope", 120))


@dataclass(frozen=True, slots=True)
class Proposition:
    """Categorical proposition: A/E/I/O with subject and predicate terms."""

    proposition_id: str
    subject: Term
    predicate: Term
    quantity: Quantity
    quality: Quality
    status: EpistemicStatus = EpistemicStatus.UNKNOWN
    source_ref: str | None = None
    note: str = ""

    def __post_init__(self) -> None:
        object.__setattr__(self, "proposition_id", _identifier(self.proposition_id, "proposition_id"))
        if self.subject.term_id == self.predicate.term_id:
            raise ScholasticError("RPR-SCH-0004", "subject and predicate must be distinct terms")
        if self.source_ref is not None:
            object.__setattr__(self, "source_ref", _bounded_text(self.source_ref, "source_ref", 500))
        if self.note:
            object.__setattr__(self, "note", _bounded_text(self.note, "note", 1000))

    @property
    def form(self) -> str:
        if self.quantity is Quantity.UNIVERSAL:
            return "A" if self.quality is Quality.AFFIRMATIVE else "E"
        return "I" if self.quality is Quality.AFFIRMATIVE else "O"

    @property
    def is_supported(self) -> bool:
        return self.status in {
            EpistemicStatus.AXIOM, EpistemicStatus.DEFINITION, EpistemicStatus.OBSERVED
        } and bool(self.source_ref or self.status in {EpistemicStatus.AXIOM, EpistemicStatus.DEFINITION})

    def render(self) -> str:
        quantifier = "All" if self.quantity is Quantity.UNIVERSAL else "Some"
        relation = "are" if self.quality is Quality.AFFIRMATIVE else "are not"
        return f"{quantifier} {self.subject.label} {relation} {self.predicate.label}"

    def obvert(self, proposition_id: str) -> "Proposition":
        """Return the logically equivalent obverse with a complemented predicate."""
        negated = Term(
            term_id=f"not:{self.predicate.term_id}",
            label=f"non-{self.predicate.label}",
            definition=f"Complement of {self.predicate.definition}",
            kind=self.predicate.kind,
            scope=self.predicate.scope,
        )
        return Proposition(
            proposition_id=proposition_id,
            subject=self.subject,
            predicate=negated,
            quantity=self.quantity,
            quality=Quality.NEGATIVE if self.quality is Quality.AFFIRMATIVE else Quality.AFFIRMATIVE,
            status=EpistemicStatus.DERIVED,
            source_ref=self.proposition_id,
            note="Obversion: change quality and replace the predicate with its complement.",
        )

    def conversion(self, proposition_id: str) -> "Proposition":
        """Convert E and I propositions; A converts only by limitation (not enabled here)."""
        if self.form not in {"E", "I"}:
            raise ScholasticError(
                "RPR-SCH-0101",
                "simple conversion is valid only for E and I propositions",
            )
        return Proposition(
            proposition_id=proposition_id,
            subject=self.predicate,
            predicate=self.subject,
            quantity=self.quantity,
            quality=self.quality,
            status=EpistemicStatus.DERIVED,
            source_ref=self.proposition_id,
            note="Simple conversion.",
        )


@dataclass(frozen=True, slots=True)
class InferenceRule:
    rule_id: str
    name: str
    premise_count: int
    description: str


RULES: Mapping[str, InferenceRule] = {
    "modus_ponens": InferenceRule("modus_ponens", "Modus ponens", 2,
        "From P and P implies Q, infer Q."),
    "modus_tollens": InferenceRule("modus_tollens", "Modus tollens", 2,
        "From P implies Q and not Q, infer not P."),
    "hypothetical_syllogism": InferenceRule("hypothetical_syllogism", "Hypothetical syllogism", 2,
        "From P implies Q and Q implies R, infer P implies R."),
    "disjunctive_syllogism": InferenceRule("disjunctive_syllogism", "Disjunctive syllogism", 2,
        "From P or Q and not P, infer Q."),
    "double_negation": InferenceRule("double_negation", "Double negation", 1,
        "From not-not P, infer P."),
    "conjunction": InferenceRule("conjunction", "Conjunction", 2,
        "From P and Q, infer P and Q."),
    "simplification": InferenceRule("simplification", "Simplification", 1,
        "From P and Q, infer either conjunct."),
    "disjunctive_addition": InferenceRule("disjunctive_addition", "Disjunctive addition", 1,
        "From P, infer P or Q."),
}


_FORMULA_TOKEN = re.compile(
    r"\s*(<->|->|=>|&&|\|\||[!~&|()]|[A-Za-z][A-Za-z0-9_]*)"
)
_FORMULA_OPERATORS = {
    "not": "not", "!": "not", "~": "not",
    "and": "and", "&&": "and", "&": "and",
    "or": "or", "||": "or", "|": "or",
    "->": "implies", "=>": "implies",
    "<->": "iff",
}
_FORMULA_PRECEDENCE = {"iff": 1, "implies": 2, "or": 3, "and": 4}


def parse_formula(expression: str) -> tuple:
    """Parse bounded propositional logic into an immutable expression tree.

    Operators are NOT (!, ~, not), AND (&, &&, and), OR (|, ||, or),
    implication (->, =>), and equivalence (<->). Identifiers are case-sensitive.
    """
    source = _bounded_text(expression, "logical expression", 512)
    tokens: list[str] = []
    cursor = 0
    while cursor < len(source):
        match = _FORMULA_TOKEN.match(source, cursor)
        if match is None:
            raise ScholasticError("RPR-SCH-0601",
                                  f"unexpected formula character at offset {cursor}")
        tokens.append(match.group(1))
        cursor = match.end()
        if len(tokens) > 128:
            raise ScholasticError("RPR-SCH-0602", "formula exceeds the token limit")
    position = 0

    def current() -> str | None:
        return tokens[position] if position < len(tokens) else None

    def parse_prefix() -> tuple:
        nonlocal position
        token = current()
        if token is None:
            raise ScholasticError("RPR-SCH-0603", "formula ended where an operand was required")
        lowered = token.lower()
        if lowered in {"!", "~", "not"}:
            position += 1
            return ("not", parse_expression(5))
        if token == "(":
            position += 1
            nested = parse_expression(1)
            if current() != ")":
                raise ScholasticError("RPR-SCH-0604", "formula has an unmatched opening parenthesis")
            position += 1
            return nested
        if token in {"TRUE", "true"}:
            position += 1
            return ("constant", True)
        if token in {"FALSE", "false"}:
            position += 1
            return ("constant", False)
        if re.fullmatch(r"[A-Za-z][A-Za-z0-9_]*", token):
            position += 1
            return ("variable", token)
        raise ScholasticError("RPR-SCH-0605", f"unexpected formula token: {token}")

    def parse_expression(minimum: int) -> tuple:
        nonlocal position
        left = parse_prefix()
        while (token := current()) is not None:
            operator = _FORMULA_OPERATORS.get(token.lower(), _FORMULA_OPERATORS.get(token))
            if operator not in _FORMULA_PRECEDENCE:
                break
            precedence = _FORMULA_PRECEDENCE[operator]
            if precedence < minimum:
                break
            position += 1
            right_minimum = precedence if operator in {"implies", "iff"} else precedence + 1
            right = parse_expression(right_minimum)
            left = (operator, left, right)
        return left

    result = parse_expression(1)
    if position != len(tokens):
        raise ScholasticError("RPR-SCH-0606", f"unexpected trailing formula token: {tokens[position]}")
    variables = formula_variables(result)
    if len(variables) > 16:
        raise ScholasticError("RPR-SCH-0607", "formula exceeds the 16-variable truth-table limit")
    return result


def formula_variables(formula: tuple) -> frozenset[str]:
    operation = formula[0]
    if operation == "variable":
        return frozenset({formula[1]})
    if operation == "constant":
        return frozenset()
    if operation == "not":
        return formula_variables(formula[1])
    return formula_variables(formula[1]) | formula_variables(formula[2])


def evaluate_formula(formula: tuple, assignment: Mapping[str, bool]) -> bool:
    """Evaluate a parsed expression under a complete variable assignment."""
    operation = formula[0]
    if operation == "constant":
        return bool(formula[1])
    if operation == "variable":
        if formula[1] not in assignment:
            raise ScholasticError("RPR-SCH-0608",
                                  f"truth assignment omits variable {formula[1]}")
        return bool(assignment[formula[1]])
    if operation == "not":
        return not evaluate_formula(formula[1], assignment)
    left = evaluate_formula(formula[1], assignment)
    right = evaluate_formula(formula[2], assignment)
    if operation == "and":
        return left and right
    if operation == "or":
        return left or right
    if operation == "implies":
        return not left or right
    if operation == "iff":
        return left == right
    raise ScholasticError("RPR-SCH-0609", f"unknown formula operation: {operation}")


def formula_entails(premises: Sequence[str], conclusion: str) -> bool:
    """Return whether every truth assignment satisfying premises satisfies conclusion."""
    parsed_premises = tuple(parse_formula(item) for item in premises)
    parsed_conclusion = parse_formula(conclusion)
    variables = sorted(
        set().union(*(formula_variables(item) for item in parsed_premises),
                    formula_variables(parsed_conclusion))
    )
    if len(variables) > 16:
        raise ScholasticError("RPR-SCH-0607", "argument exceeds the 16-variable truth-table limit")
    for mask in range(1 << len(variables)):
        assignment = {name: bool(mask & (1 << index))
                      for index, name in enumerate(variables)}
        if all(evaluate_formula(item, assignment) for item in parsed_premises):
            if not evaluate_formula(parsed_conclusion, assignment):
                return False
    return True


@dataclass(frozen=True, slots=True)
class ProofPremise:
    proposition_id: str
    statement: str
    status: EpistemicStatus
    source_ref: str | None = None
    expression: str | None = None

    def __post_init__(self) -> None:
        object.__setattr__(self, "proposition_id", _identifier(self.proposition_id, "premise id"))
        object.__setattr__(self, "statement", _bounded_text(self.statement, "statement", 1000))
        if self.source_ref is not None:
            object.__setattr__(self, "source_ref", _bounded_text(self.source_ref, "source_ref", 500))
        if self.expression is not None:
            object.__setattr__(self, "expression", _bounded_text(self.expression, "expression", 512))
            parse_formula(self.expression)


@dataclass(frozen=True, slots=True)
class ProofStep:
    step_id: str
    rule_id: str
    premise_ids: tuple[str, ...]
    conclusion_id: str
    conclusion: str
    explanation: str = ""
    conclusion_expression: str | None = None

    def __post_init__(self) -> None:
        object.__setattr__(self, "step_id", _identifier(self.step_id, "step_id"))
        object.__setattr__(self, "conclusion_id", _identifier(self.conclusion_id, "conclusion_id"))
        object.__setattr__(self, "conclusion", _bounded_text(self.conclusion, "conclusion", 1000))
        if self.rule_id not in RULES:
            raise ScholasticError("RPR-SCH-0201", f"unknown inference rule: {self.rule_id}")
        if self.explanation:
            object.__setattr__(self, "explanation", _bounded_text(self.explanation, "explanation", 1000))
        if self.conclusion_expression is not None:
            object.__setattr__(self, "conclusion_expression",
                               _bounded_text(self.conclusion_expression, "conclusion_expression", 512))
            parse_formula(self.conclusion_expression)


@dataclass(frozen=True, slots=True)
class Proof:
    proof_id: str
    title: str
    premises: tuple[ProofPremise, ...]
    steps: tuple[ProofStep, ...]
    target_id: str
    target_statement: str

    def __post_init__(self) -> None:
        object.__setattr__(self, "proof_id", _identifier(self.proof_id, "proof_id"))
        object.__setattr__(self, "title", _bounded_text(self.title, "title", 240))
        object.__setattr__(self, "target_id", _identifier(self.target_id, "target_id"))
        object.__setattr__(self, "target_statement", _bounded_text(self.target_statement, "target_statement", 1000))


@dataclass(frozen=True, slots=True)
class ProofReport:
    proof_id: str
    valid: bool
    complete: bool
    supported: bool
    established: bool
    conclusion_id: str | None
    errors: tuple[str, ...]
    warnings: tuple[str, ...]
    trace: tuple[str, ...]

    def to_dict(self) -> dict[str, object]:
        return {
            "proof_id": self.proof_id,
            "valid": self.valid,
            "complete": self.complete,
            "supported": self.supported,
            "established": self.established,
            "conclusion_id": self.conclusion_id,
            "errors": list(self.errors),
            "warnings": list(self.warnings),
            "trace": list(self.trace),
        }


def validate_proof(proof: Proof) -> ProofReport:
    """Validate reference order, rule arity, uniqueness and target reachability."""
    errors: list[str] = []
    warnings: list[str] = []
    trace: list[str] = []
    known: dict[str, EpistemicStatus] = {}
    expressions: dict[str, str | None] = {}
    premise_ids: set[str] = set()

    for premise in proof.premises:
        try:
            identifier = _identifier(premise.proposition_id, "premise id")
            _bounded_text(premise.statement, "premise statement", 1000)
            if identifier in known:
                errors.append(f"duplicate premise id: {identifier}")
                continue
            known[identifier] = premise.status
            expressions[identifier] = premise.expression
            premise_ids.add(identifier)
            if premise.expression is not None:
                parse_formula(premise.expression)
            trace.append(f"premise {identifier}: {premise.statement} [{premise.status.value}]")
            if premise.status in {EpistemicStatus.ASSUMED, EpistemicStatus.CONTESTED,
                                  EpistemicStatus.UNKNOWN}:
                warnings.append(f"premise {identifier} is not independently supported")
            if premise.status is EpistemicStatus.OBSERVED and not premise.source_ref:
                warnings.append(f"observed premise {identifier} has no source reference")
        except ScholasticError as exc:
            errors.append(f"{exc.code}: {exc}")

    step_ids: set[str] = set()
    for step in proof.steps:
        if step.step_id in step_ids:
            errors.append(f"duplicate step id: {step.step_id}")
            continue
        step_ids.add(step.step_id)
        rule = RULES.get(step.rule_id)
        if rule is None:
            errors.append(f"unknown rule: {step.rule_id}")
            continue
        if len(step.premise_ids) != rule.premise_count:
            errors.append(f"{step.step_id}: {rule.name} requires {rule.premise_count} premises")
            continue
        missing = [item for item in step.premise_ids if item not in known]
        if missing:
            errors.append(f"{step.step_id}: premises must precede the step: {', '.join(missing)}")
            continue
        if step.conclusion_id in known:
            errors.append(f"{step.step_id}: conclusion id already exists: {step.conclusion_id}")
            continue
        inherited = [known[item] for item in step.premise_ids]
        inherited_expressions = [expressions.get(item) for item in step.premise_ids]
        if step.conclusion_expression is not None and all(
            item is not None for item in inherited_expressions
        ):
            try:
                if not formula_entails(
                    [item for item in inherited_expressions if item is not None],
                    step.conclusion_expression,
                ):
                    errors.append(
                        f"{step.step_id}: conclusion is not entailed by its symbolic premises"
                    )
                else:
                    trace.append(f"{step.step_id}: truth-table entailment verified")
            except ScholasticError as exc:
                errors.append(f"{exc.code}: {exc}")
        else:
            warnings.append(
                f"{step.step_id}: formal entailment was not checked because symbolic expressions are incomplete"
            )
        if any(status in {EpistemicStatus.ASSUMED, EpistemicStatus.CONTESTED,
                          EpistemicStatus.UNKNOWN} for status in inherited):
            conclusion_status = EpistemicStatus.ASSUMED
        else:
            conclusion_status = EpistemicStatus.DERIVED
        known[step.conclusion_id] = conclusion_status
        expressions[step.conclusion_id] = step.conclusion_expression
        trace.append(
            f"{step.step_id}: {rule.name}({', '.join(step.premise_ids)}) "
            f"=> {step.conclusion_id}: {step.conclusion}"
        )

    target_reached = proof.target_id in known
    if not target_reached:
        errors.append(f"target conclusion is not derived: {proof.target_id}")
    elif known[proof.target_id] in {EpistemicStatus.ASSUMED, EpistemicStatus.CONTESTED,
                                    EpistemicStatus.UNKNOWN}:
        warnings.append("target depends on an unsupported or contested premise")

    valid = not errors
    complete = valid and target_reached
    supported = complete and not warnings
    established = supported and all(
        status in {EpistemicStatus.AXIOM, EpistemicStatus.DEFINITION, EpistemicStatus.OBSERVED}
        for status in (known[item] for item in premise_ids)
    )
    return ProofReport(
        proof_id=proof.proof_id,
        valid=valid,
        complete=complete,
        supported=supported,
        established=established,
        conclusion_id=proof.target_id if target_reached else None,
        errors=tuple(errors),
        warnings=tuple(dict.fromkeys(warnings)),
        trace=tuple(trace),
    )


VALID_SYLLOGISMS: Mapping[int, frozenset[str]] = {
    1: frozenset({"AAA", "EAE", "AII", "EIO"}),
    2: frozenset({"EAE", "AEE", "EIO", "AOO"}),
    3: frozenset({"IAI", "AII", "OAO", "EIO", "EAO", "AAI"}),
    4: frozenset({"AAI", "AEE", "IAI", "EIO", "EAO"}),
}


@dataclass(frozen=True, slots=True)
class Syllogism:
    syllogism_id: str
    mood: str
    figure: int
    major: Proposition
    minor: Proposition
    conclusion: Proposition

    def validate(self) -> tuple[bool, tuple[str, ...]]:
        errors: list[str] = []
        mood = self.mood.upper()
        if self.figure not in VALID_SYLLOGISMS:
            errors.append("figure must be between 1 and 4")
        if not re.fullmatch(r"[AEIO]{3}", mood):
            errors.append("mood must contain exactly three A/E/I/O letters")
        elif self.figure in VALID_SYLLOGISMS and mood not in VALID_SYLLOGISMS[self.figure]:
            errors.append(f"{mood} is not a canonical valid mood for figure {self.figure}")
        terms = {
            self.major.subject.term_id, self.major.predicate.term_id,
            self.minor.subject.term_id, self.minor.predicate.term_id,
            self.conclusion.subject.term_id, self.conclusion.predicate.term_id,
        }
        if len(terms) != 3:
            errors.append("a categorical syllogism must contain exactly three distinct terms")
        if re.fullmatch(r"[AEIO]{3}", mood) and (
            self.major.form != mood[0] or self.minor.form != mood[1] or
            self.conclusion.form != mood[2]
        ):
            errors.append("declared mood does not match the propositions' categorical forms")
        if self.major.status in {EpistemicStatus.ASSUMED, EpistemicStatus.CONTESTED,
                                 EpistemicStatus.UNKNOWN}:
            errors.append("major premise has unsupported epistemic status")
        if self.minor.status in {EpistemicStatus.ASSUMED, EpistemicStatus.CONTESTED,
                                 EpistemicStatus.UNKNOWN}:
            errors.append("minor premise has unsupported epistemic status")

        if len(terms) == 3 and self.figure in VALID_SYLLOGISMS:
            middle_candidates = terms - {
                self.conclusion.subject.term_id,
                self.conclusion.predicate.term_id,
            }
            if len(middle_candidates) == 1:
                middle = next(iter(middle_candidates))
                subject = self.conclusion.subject.term_id
                predicate = self.conclusion.predicate.term_id
                expected = {
                    1: (middle, predicate, subject, middle),
                    2: (predicate, middle, subject, middle),
                    3: (middle, predicate, middle, subject),
                    4: (predicate, middle, middle, subject),
                }[self.figure]
                actual = (
                    self.major.subject.term_id, self.major.predicate.term_id,
                    self.minor.subject.term_id, self.minor.predicate.term_id,
                )
                if actual != expected:
                    errors.append("major and minor term positions do not match the declared figure")

                def distributed(proposition: Proposition, term_id: str) -> bool:
                    distributes_subject = proposition.form in {"A", "E"}
                    distributes_predicate = proposition.form in {"E", "O"}
                    if proposition.subject.term_id == term_id and distributes_subject:
                        return True
                    return proposition.predicate.term_id == term_id and distributes_predicate

                if not (distributed(self.major, middle) or distributed(self.minor, middle)):
                    errors.append("middle term must be distributed in at least one premise")
                if (distributed(self.conclusion, predicate) and
                        not distributed(self.major, predicate)):
                    errors.append("illicit major: conclusion distributes the major term")
                if (distributed(self.conclusion, subject) and
                        not distributed(self.minor, subject)):
                    errors.append("illicit minor: conclusion distributes the minor term")

        negative_premises = sum(
            proposition.form in {"E", "O"} for proposition in (self.major, self.minor)
        )
        if negative_premises == 2:
            errors.append("two negative premises cannot yield a categorical conclusion")
        if negative_premises == 1 and self.conclusion.form not in {"E", "O"}:
            errors.append("a negative premise requires a negative conclusion")
        if negative_premises == 0 and self.conclusion.form in {"E", "O"}:
            errors.append("a negative conclusion requires a negative premise")
        if self.conclusion.form in {"A", "E"} and (
            self.major.form in {"I", "O"} or self.minor.form in {"I", "O"}
        ):
            errors.append("a universal conclusion cannot follow from a particular premise")
        if self.major.form in {"I", "O"} and self.minor.form in {"I", "O"}:
            errors.append("two particular premises do not support a categorical conclusion")
        return not errors, tuple(errors)


def logical_square(proposition: Proposition) -> dict[str, str]:
    """Return the classical square relations for the proposition's A/E/I/O form."""
    form = proposition.form
    relations = {
        "A": {"contrary": "E", "subaltern": "I", "contradictory": "O"},
        "E": {"contrary": "A", "subaltern": "O", "contradictory": "I"},
        "I": {"superaltern": "A", "subcontrary": "O", "contradictory": "E"},
        "O": {"superaltern": "E", "subcontrary": "I", "contradictory": "A"},
    }
    return dict(relations[form])


@dataclass(frozen=True, slots=True)
class Objection:
    objection_id: str
    claim: str
    target_ref: str
    status: DisputationStatus = DisputationStatus.OPEN
    response: str = ""
    distinction: str = ""

    def __post_init__(self) -> None:
        object.__setattr__(self, "objection_id", _identifier(self.objection_id, "objection_id"))
        object.__setattr__(self, "claim", _bounded_text(self.claim, "claim", 1000))
        object.__setattr__(self, "target_ref", _bounded_text(self.target_ref, "target_ref", 500))
        if self.response:
            object.__setattr__(self, "response", _bounded_text(self.response, "response", 1000))
        if self.distinction:
            object.__setattr__(self, "distinction", _bounded_text(self.distinction, "distinction", 1000))
        if self.status is DisputationStatus.ANSWERED and not self.response:
            raise ScholasticError("RPR-SCH-0301", "answered objection requires a response")
        if self.status is DisputationStatus.DISTINGUISHED and not self.distinction:
            raise ScholasticError("RPR-SCH-0302", "distinguished objection requires a distinction")


@dataclass(frozen=True, slots=True)
class Disputation:
    disputation_id: str
    thesis: str
    objections: tuple[Objection, ...] = field(default_factory=tuple)
    response: str = ""
    determination: str = ""

    def __post_init__(self) -> None:
        object.__setattr__(self, "disputation_id", _identifier(self.disputation_id, "disputation_id"))
        object.__setattr__(self, "thesis", _bounded_text(self.thesis, "thesis", 2000))
        if self.response:
            object.__setattr__(self, "response", _bounded_text(self.response, "response", 4000))
        if self.determination:
            object.__setattr__(self, "determination",
                               _bounded_text(self.determination, "determination", 2000))
        ids = [item.objection_id for item in self.objections]
        if len(ids) != len(set(ids)):
            raise ScholasticError("RPR-SCH-0303", "objection identifiers must be unique")

    @property
    def unresolved(self) -> tuple[str, ...]:
        return tuple(
            item.objection_id for item in self.objections
            if item.status in {DisputationStatus.OPEN, DisputationStatus.UNRESOLVED}
        )

    @property
    def resolved(self) -> bool:
        return not self.unresolved and bool(self.determination)


FALLACIES: Mapping[str, tuple[str, str]] = {
    "equivocation": ("Ambiguous term changes meaning within the argument.",
                     "Define the key term once and preserve its meaning."),
    "amphiboly": ("Grammatical ambiguity makes the premise support multiple readings.",
                  "Rewrite the premise with explicit scope and attachment."),
    "composition": ("A property of parts is incorrectly transferred to the whole.",
                    "Check whether the property is preserved under aggregation."),
    "division": ("A property of the whole is incorrectly assigned to every part.",
                 "Do not distribute a predicate without an independent premise."),
    "false_cause": ("Causal force is inferred from sequence or correlation alone.",
                    "Supply a causal mechanism and rule out relevant alternatives."),
    "begging_the_question": ("The conclusion is presupposed in a premise.",
                             "Replace circular support with an independent reason."),
    "false_dilemma": ("The argument presents an incomplete set of alternatives.",
                      "Enumerate plausible alternatives or prove exhaustiveness."),
    "straw_man": ("A weaker claim is substituted for the position under review.",
                  "State the original claim in a form its author would accept."),
    "ad_hominem": ("A personal characteristic is used instead of addressing the claim.",
                   "Evaluate the premise and inference, not the speaker."),
    "non_sequitur": ("The conclusion does not follow from the stated premises.",
                     "Name the missing premise or select a valid inference rule."),
    "affirming_consequent": ("From P implies Q and Q, P is inferred.",
                             "Use a valid causal or deductive argument; this form is invalid."),
    "denying_antecedent": ("From P implies Q and not P, not Q is inferred.",
                           "Recognize that Q may have other sufficient causes."),
}


@dataclass(frozen=True, slots=True)
class FallacyDiagnostic:
    fallacy_id: str
    excerpt: str
    rationale: str
    remediation: str


def diagnose_fallacies(
    fallacy_ids: Iterable[str], excerpt: str
) -> tuple[FallacyDiagnostic, ...]:
    """Create explicit, non-accusatory diagnostics from recognized fallacy names."""
    safe_excerpt = _bounded_text(excerpt, "excerpt", 2000)
    diagnostics: list[FallacyDiagnostic] = []
    for fallacy_id in dict.fromkeys(fallacy_ids):
        entry = FALLACIES.get(fallacy_id)
        if entry is None:
            raise ScholasticError("RPR-SCH-0401", f"unknown fallacy identifier: {fallacy_id}")
        diagnostics.append(FallacyDiagnostic(fallacy_id, safe_excerpt, *entry))
    return tuple(diagnostics)


def proof_to_json(proof: Proof, report: ProofReport | None = None) -> str:
    """Encode a proof in stable, versioned JSON suitable for IDE diagnostics."""
    payload = {
        "schema": "reaper.scholastic-proof.v1",
        "proof": {
            "id": proof.proof_id,
            "title": proof.title,
            "premises": [
                {
                    "id": p.proposition_id,
                    "statement": p.statement,
                    "status": p.status.value,
                    "source_ref": p.source_ref,
                    "expression": p.expression,
                }
                for p in proof.premises
            ],
            "steps": [
                {
                    "id": s.step_id,
                    "rule": s.rule_id,
                    "premises": list(s.premise_ids),
                    "conclusion_id": s.conclusion_id,
                    "conclusion": s.conclusion,
                    "explanation": s.explanation,
                    "conclusion_expression": s.conclusion_expression,
                }
                for s in proof.steps
            ],
            "target_id": proof.target_id,
            "target_statement": proof.target_statement,
        },
        "report": report.to_dict() if report else None,
    }
    return json.dumps(payload, ensure_ascii=False, sort_keys=True, separators=(",", ":"))


def load_proof_json(text: str) -> Proof:
    """Parse the public proof schema; reject unknown versions and malformed shapes."""
    try:
        payload = json.loads(text)
    except (TypeError, json.JSONDecodeError) as exc:
        raise ScholasticError("RPR-SCH-0501", "proof document is not valid JSON") from exc
    if not isinstance(payload, dict) or payload.get("schema") != "reaper.scholastic-proof.v1":
        raise ScholasticError("RPR-SCH-0502", "unsupported scholastic proof schema")
    raw = payload.get("proof")
    if not isinstance(raw, dict):
        raise ScholasticError("RPR-SCH-0503", "proof object is missing")
    premises_raw = raw.get("premises")
    steps_raw = raw.get("steps")
    if not isinstance(premises_raw, list) or not isinstance(steps_raw, list):
        raise ScholasticError("RPR-SCH-0504", "premises and steps must be arrays")
    try:
        premises = tuple(
            ProofPremise(
                proposition_id=str(item["id"]),
                statement=str(item["statement"]),
                status=EpistemicStatus(item["status"]),
                source_ref=item.get("source_ref"),
                expression=item.get("expression"),
            )
            for item in premises_raw
            if isinstance(item, dict)
        )
        if len(premises) != len(premises_raw):
            raise TypeError("premise entry must be an object")
        steps = tuple(
            ProofStep(
                step_id=str(item["id"]),
                rule_id=str(item["rule"]),
                premise_ids=tuple(str(value) for value in item["premises"]),
                conclusion_id=str(item["conclusion_id"]),
                conclusion=str(item["conclusion"]),
                explanation=str(item.get("explanation", "")),
                conclusion_expression=item.get("conclusion_expression"),
            )
            for item in steps_raw
            if isinstance(item, dict)
        )
        if len(steps) != len(steps_raw):
            raise TypeError("step entry must be an object")
        return Proof(
            proof_id=str(raw["id"]),
            title=str(raw["title"]),
            premises=premises,
            steps=steps,
            target_id=str(raw["target_id"]),
            target_statement=str(raw["target_statement"]),
        )
    except (KeyError, TypeError, ValueError) as exc:
        raise ScholasticError("RPR-SCH-0505", f"invalid proof object: {exc}") from exc


def available_rules() -> tuple[dict[str, object], ...]:
    """Return stable rule metadata for IDE completion and help panels."""
    return tuple(
        {
            "id": rule.rule_id,
            "name": rule.name,
            "premise_count": rule.premise_count,
            "description": rule.description,
        }
        for rule in sorted(RULES.values(), key=lambda item: item.rule_id)
    )
