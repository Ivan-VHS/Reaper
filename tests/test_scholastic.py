from __future__ import annotations

import inspect
import unittest
from reaper.runtime import Interpreter
from reaper.compiler import _BUILTINS, compile_source
from reaper.language_service import BUILTINS as LANGUAGE_BUILTINS
from reaper.scholastic import (
    ScholasticError,
    parse_formula,
    scholastic_argument_report,
    scholastic_assume,
    scholastic_axiom,
    scholastic_contradiction,
    scholastic_context,
    scholastic_determine,
    scholastic_explain,
    scholastic_imp_intro,
    scholastic_modus_ponens,
    scholastic_or_elim,
    scholastic_not_intro,
    scholastic_objection,
    scholastic_question,
    scholastic_reply,
    scholastic_respondeo,
    scholastic_sed_contra,
    scholastic_theorem,
    scholastic_verify,
)


class ScholasticFormulaTests(unittest.TestCase):
    def test_operator_precedence_and_unicode_aliases(self) -> None:
        formula = parse_formula("P and Q -> not R")
        self.assertEqual(formula.render(), "((P ∧ Q) → ¬R)")
        self.assertEqual(parse_formula("P → Q").render(), "(P → Q)")
        self.assertEqual(parse_formula('"Socrates is mortal"').render(), "Socrates is mortal")

    def test_rejects_incomplete_and_unknown_formula_tokens(self) -> None:
        for source in ("P ->", "and P", "P @ Q", "(P and Q"):
            with self.subTest(source=source):
                with self.assertRaises(ScholasticError):
                    parse_formula(source)


class ScholasticProofTests(unittest.TestCase):
    def test_modus_ponens_produces_verifiable_certificate(self) -> None:
        context = scholastic_context()
        context = scholastic_axiom(context, "p", "P")
        context = scholastic_axiom(context, "p_implies_q", "P -> Q")
        context = scholastic_modus_ponens(context, "q", "p_implies_q", "p")

        certificate = scholastic_theorem(context, "Modus ponens", "q")

        self.assertTrue(scholastic_verify(certificate))
        self.assertEqual(scholastic_explain(certificate)["formula"], "Q")
        self.assertEqual(certificate.schema, "reaper.scholastic.proof/v1")

    def test_implication_introduction_discharges_used_assumption(self) -> None:
        context = scholastic_context()
        context = scholastic_assume(context, "p_assumption", "P")
        context = scholastic_imp_intro(context, "identity", "p_assumption", "p_assumption")
        certificate = scholastic_theorem(context, "Identity", "identity")
        self.assertEqual(certificate.formula.render(), "(P → P)")
        self.assertTrue(scholastic_verify(certificate))

    def test_implication_introduction_cannot_discharge_unused_assumption(self) -> None:
        context = scholastic_assume(scholastic_context(), "p_assumption", "P")
        context = scholastic_axiom(context, "q_axiom", "Q")
        with self.assertRaisesRegex(ScholasticError, "used by the consequence"):
            scholastic_imp_intro(context, "invalid", "p_assumption", "q_axiom")

    def test_negation_introduction_requires_real_contradiction(self) -> None:
        context = scholastic_context()
        context = scholastic_assume(context, "p_assumption", "P")
        context = scholastic_axiom(context, "not_p_axiom", "not P")
        context = scholastic_contradiction(context, "clash", "p_assumption", "not_p_axiom")
        context = scholastic_not_intro(context, "not_p", "p_assumption", "clash")
        certificate = scholastic_theorem(context, "Negation", "not_p")
        self.assertEqual(certificate.formula.render(), "¬P")
        self.assertTrue(scholastic_verify(certificate))

    def test_theorem_rejects_open_assumptions(self) -> None:
        context = scholastic_assume(scholastic_context(), "open_p", "P")
        with self.assertRaisesRegex(ScholasticError, "undischarged assumptions"):
            scholastic_theorem(context, "Not yet a theorem", "open_p")

    def test_disjunction_elimination_discharges_both_branches(self) -> None:
        context = scholastic_context()
        context = scholastic_axiom(context, "pq", "P or Q")
        context = scholastic_axiom(context, "p_to_r", "P -> R")
        context = scholastic_axiom(context, "q_to_r", "Q -> R")
        context = scholastic_assume(context, "assume_p", "P")
        context = scholastic_modus_ponens(context, "r_from_p", "p_to_r", "assume_p")
        context = scholastic_assume(context, "assume_q", "Q")
        context = scholastic_modus_ponens(context, "r_from_q", "q_to_r", "assume_q")
        context = scholastic_or_elim(context, "r", "pq", "assume_p", "r_from_p", "assume_q", "r_from_q")
        certificate = scholastic_theorem(context, "Disjunction elimination", "r")
        self.assertEqual(certificate.formula.render(), "R")
        self.assertTrue(scholastic_verify(certificate))

    def test_formula_parser_rejects_excessive_nesting(self) -> None:
        with self.assertRaisesRegex(ScholasticError, "nesting limit"):
            parse_formula("not " * 129 + "P")
    def test_modus_ponens_rejects_mismatched_antecedent(self) -> None:
        context = scholastic_axiom(scholastic_context(), "imp", "P -> Q")
        context = scholastic_axiom(context, "r", "R")
        with self.assertRaisesRegex(ScholasticError, "does not match"):
            scholastic_modus_ponens(context, "bad", "imp", "r")

    def test_certificate_digest_detects_tampering(self) -> None:
        from dataclasses import replace

        context = scholastic_axiom(scholastic_context(), "p", "P")
        certificate = scholastic_theorem(context, "P", "p")
        changed = replace(certificate, theorem="Changed title")
        self.assertTrue(scholastic_verify(certificate))
        self.assertFalse(scholastic_verify(changed))


class ScholasticDisputationTests(unittest.TestCase):
    def test_complete_question_objection_response_and_determination(self) -> None:
        context = scholastic_axiom(scholastic_context(), "p", "P")
        certificate = scholastic_theorem(context, "Thesis", "p")

        question = scholastic_question("Is the thesis established?", "P")
        question = scholastic_objection(question, "objection-1", "An objection is raised.")
        question = scholastic_sed_contra(question, "counterpoint-1", "A contrary authority is cited.")
        question = scholastic_respondeo(question, "The central response resolves the distinction.")
        question = scholastic_reply(question, "objection-1", "The objection is answered.")
        question = scholastic_determine(question, certificate)

        report = scholastic_argument_report(question)
        self.assertEqual(report["status"], "determined")
        self.assertEqual(report["thesis"], "P")
        self.assertEqual(len(report["replies"]), 1)

    def test_determined_question_is_immutable(self) -> None:
        certificate = scholastic_theorem(
            scholastic_axiom(scholastic_context(), "p", "P"), "Thesis", "p"
        )
        question = scholastic_question("Question", "P")
        question = scholastic_respondeo(question, "Response.")
        question = scholastic_determine(question, certificate)
        with self.assertRaisesRegex(ScholasticError, "cannot be changed"):
            scholastic_objection(question, "late-objection", "Too late.")
    def test_determination_rejects_unanswered_objections(self) -> None:
        context = scholastic_axiom(scholastic_context(), "p", "P")
        certificate = scholastic_theorem(context, "Thesis", "p")
        question = scholastic_question("Question", "P")
        question = scholastic_objection(question, "objection-1", "Unanswered.")
        question = scholastic_respondeo(question, "Response.")
        with self.assertRaisesRegex(ScholasticError, "every objection"):
            scholastic_determine(question, certificate)


class ScholasticRuntimeIntegrationTests(unittest.TestCase):
    SOURCE = """\
make ctx0 := scholastic_context()
make ctx1 := scholastic_axiom(ctx0, "p", "P")
make ctx2 := scholastic_axiom(ctx1, "p_implies_q", "P -> Q")
make ctx3 := scholastic_modus_ponens(ctx2, "q", "p_implies_q", "p")
make certificate := scholastic_theorem(ctx3, "Q follows from P", "q")
emit scholastic_verify(certificate)
emit scholastic_normalize("Q")
"""

    EXPECTED = {
        "scholastic_normalize", "scholastic_context", "scholastic_assume",
        "scholastic_axiom", "scholastic_truth", "scholastic_modus_ponens",
        "scholastic_and_intro", "scholastic_and_left", "scholastic_and_right",
        "scholastic_or_left", "scholastic_or_right", "scholastic_or_elim",
        "scholastic_imp_intro", "scholastic_contradiction", "scholastic_not_intro",
        "scholastic_ex_falso", "scholastic_iff_intro", "scholastic_iff_left",
        "scholastic_iff_right", "scholastic_theorem", "scholastic_verify",
        "scholastic_explain", "scholastic_steps", "scholastic_question",
        "scholastic_objection", "scholastic_sed_contra", "scholastic_respondeo",
        "scholastic_reply", "scholastic_determine", "scholastic_argument_report",
    }

    def test_runtime_registers_the_scholastic_surface(self) -> None:
        source = inspect.getsource(Interpreter._install_builtins)
        for name in self.EXPECTED:
            with self.subTest(name=name):
                self.assertIn('register("' + name + '"', source)

    def test_static_checker_has_signatures_for_the_scholastic_surface(self) -> None:
        unit = compile_source(self.SOURCE, strict=True)
        self.assertEqual(unit.format_version, 1)
        self.assertTrue(self.EXPECTED.issubset(_BUILTINS))
        self.assertEqual(_BUILTINS["scholastic_context"], (0, 0, "ProofContext"))
        self.assertEqual(_BUILTINS["scholastic_or_elim"], (7, 7, "ProofContext"))
        self.assertEqual(_BUILTINS["scholastic_verify"], (1, 1, "Boolean"))

    def test_language_service_exposes_scholastic_completions(self) -> None:
        self.assertTrue(self.EXPECTED.issubset(LANGUAGE_BUILTINS))


if __name__ == "__main__":
    unittest.main()
