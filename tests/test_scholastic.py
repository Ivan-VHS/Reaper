"""Regression tests for Reaper's scholastic reasoning contracts."""
from __future__ import annotations

import unittest

from reaper.scholastic import (
    Disputation, DisputationStatus, EpistemicStatus, FALLACIES, Objection,
    Proof, ProofPremise, ProofStep, Proposition, Quality, Quantity, ScholasticError,
    Syllogism, Term, TermKind, diagnose_fallacies, load_proof_json, logical_square,
    proof_to_json, validate_proof,
)


def term(identifier: str, label: str) -> Term:
    return Term(identifier, label, f"Declared meaning of {label}", TermKind.CONCEPT)


class TermTests(unittest.TestCase):
    def test_term_rejects_empty_identifier(self) -> None:
        with self.assertRaises(ScholasticError):
            term("", "person")

    def test_term_rejects_control_characters(self) -> None:
        with self.assertRaises(ScholasticError):
            Term("person", "person", "bad\x00definition")

    def test_term_trims_display_label(self) -> None:
        self.assertEqual(term("human", " human ").label, "human")

    def test_term_rejects_overlong_definition(self) -> None:
        with self.assertRaises(ScholasticError):
            Term("human", "human", "x" * 1001)


class PropositionTests(unittest.TestCase):
    def setUp(self) -> None:
        self.human = term("human", "human")
        self.mortal = term("mortal", "mortal")

    def make(self, quantity: Quantity, quality: Quality, identifier: str = "p") -> Proposition:
        return Proposition(identifier, self.human, self.mortal, quantity, quality)

    def test_four_categorical_forms(self) -> None:
        self.assertEqual(self.make(Quantity.UNIVERSAL, Quality.AFFIRMATIVE).form, "A")
        self.assertEqual(self.make(Quantity.UNIVERSAL, Quality.NEGATIVE).form, "E")
        self.assertEqual(self.make(Quantity.PARTICULAR, Quality.AFFIRMATIVE).form, "I")
        self.assertEqual(self.make(Quantity.PARTICULAR, Quality.NEGATIVE).form, "O")

    def test_conversion_of_e_and_i(self) -> None:
        for quantity in (Quantity.UNIVERSAL, Quantity.PARTICULAR):
            original = self.make(quantity, Quality.NEGATIVE if quantity is Quantity.UNIVERSAL
                                 else Quality.AFFIRMATIVE)
            converted = original.conversion("converted")
            self.assertEqual(converted.subject.term_id, original.predicate.term_id)
            self.assertEqual(converted.predicate.term_id, original.subject.term_id)
            self.assertEqual(converted.status, EpistemicStatus.DERIVED)

    def test_a_conversion_is_not_allowed_without_limitation(self) -> None:
        with self.assertRaises(ScholasticError):
            self.make(Quantity.UNIVERSAL, Quality.AFFIRMATIVE).conversion("bad")

    def test_obversion_changes_quality_and_complements_predicate(self) -> None:
        original = self.make(Quantity.UNIVERSAL, Quality.AFFIRMATIVE)
        obverse = original.obvert("obverse")
        self.assertEqual(obverse.quality, Quality.NEGATIVE)
        self.assertEqual(obverse.predicate.term_id, "not:mortal")
        self.assertEqual(obverse.quantity, original.quantity)

    def test_logical_square(self) -> None:
        proposition = self.make(Quantity.UNIVERSAL, Quality.AFFIRMATIVE)
        self.assertEqual(logical_square(proposition)["contradictory"], "O")
        self.assertEqual(logical_square(proposition)["contrary"], "E")

    def test_self_predication_is_rejected(self) -> None:
        with self.assertRaises(ScholasticError):
            Proposition("bad", self.human, self.human, Quantity.UNIVERSAL, Quality.AFFIRMATIVE)


class ProofTests(unittest.TestCase):
    def valid_proof(self) -> Proof:
        return Proof(
            proof_id="proof.mortality",
            title="A small valid inference",
            premises=(
                ProofPremise("p1", "Every human is mortal", EpistemicStatus.DEFINITION),
                ProofPremise("p2", "Socrates is human", EpistemicStatus.OBSERVED, "sample://soc"),
                ProofPremise("p3", "If Socrates is human then Socrates is mortal",
                             EpistemicStatus.AXIOM),
            ),
            steps=(
                ProofStep("s1", "modus_ponens", ("p2", "p3"), "c1",
                          "Socrates is mortal", "Apply the conditional."),
            ),
            target_id="c1",
            target_statement="Socrates is mortal",
        )

    def test_valid_proof_is_complete(self) -> None:
        report = validate_proof(self.valid_proof())
        self.assertTrue(report.valid)
        self.assertTrue(report.complete)
        self.assertTrue(report.supported)
        self.assertTrue(report.established)
        self.assertEqual(report.conclusion_id, "c1")

    def test_unknown_premise_blocks_step(self) -> None:
        proof = Proof(
            "proof.bad", "Forward reference",
            (ProofPremise("p", "P", EpistemicStatus.AXIOM),),
            (ProofStep("s", "modus_ponens", ("p", "later"), "c", "Q"),),
            "c", "Q",
        )
        report = validate_proof(proof)
        self.assertFalse(report.valid)
        self.assertTrue(any("later" in error for error in report.errors))

    def test_unsupported_premise_never_establishes_target(self) -> None:
        proof = Proof(
            "proof.assumed", "Assumed starting point",
            (ProofPremise("p", "P", EpistemicStatus.ASSUMED),),
            (ProofStep("s", "double_negation", ("p",), "q", "P"),),
            "q", "P",
        )
        report = validate_proof(proof)
        self.assertTrue(report.valid)
        self.assertFalse(report.established)
        self.assertTrue(report.warnings)

    def test_rule_arity_is_checked(self) -> None:
        proof = Proof(
            "proof.arity", "Wrong arity",
            (ProofPremise("p", "P", EpistemicStatus.AXIOM),),
            (ProofStep("s", "modus_ponens", ("p",), "q", "Q"),),
            "q", "Q",
        )
        self.assertFalse(validate_proof(proof).valid)

    def test_duplicate_conclusion_is_rejected(self) -> None:
        proof = Proof(
            "proof.duplicate", "Duplicate id",
            (ProofPremise("p", "P", EpistemicStatus.AXIOM),),
            (ProofStep("s", "double_negation", ("p",), "p", "P"),),
            "p", "P",
        )
        self.assertFalse(validate_proof(proof).valid)

    def test_json_round_trip(self) -> None:
        proof = self.valid_proof()
        encoded = proof_to_json(proof, validate_proof(proof))
        decoded = load_proof_json(encoded)
        self.assertEqual(decoded, proof)
        self.assertEqual(validate_proof(decoded).to_dict(),
                         validate_proof(proof).to_dict())

    def test_unknown_json_schema_is_rejected(self) -> None:
        with self.assertRaises(ScholasticError):
            load_proof_json('{"schema":"v0","proof":{}}')

    def test_malformed_json_is_rejected(self) -> None:
        with self.assertRaises(ScholasticError):
            load_proof_json("{not-json")


class SyllogismTests(unittest.TestCase):
    def setUp(self) -> None:
        self.human = term("human", "human")
        self.mortal = term("mortal", "mortal")
        self.socrates = term("socrates", "Socrates")

    def proposition(self, identifier: str, subject: Term, predicate: Term,
                    form: str) -> Proposition:
        values = {
            "A": (Quantity.UNIVERSAL, Quality.AFFIRMATIVE),
            "E": (Quantity.UNIVERSAL, Quality.NEGATIVE),
            "I": (Quantity.PARTICULAR, Quality.AFFIRMATIVE),
            "O": (Quantity.PARTICULAR, Quality.NEGATIVE),
        }
        quantity, quality = values[form]
        return Proposition(identifier, subject, predicate, quantity, quality,
                            EpistemicStatus.DEFINITION)

    def test_barbara_mood_is_valid(self) -> None:
        syllogism = Syllogism(
            "barbara", "AAA", 1,
            self.proposition("major", self.human, self.mortal, "A"),
            self.proposition("minor", self.socrates, self.human, "A"),
            self.proposition("conclusion", self.socrates, self.mortal, "A"),
        )
        valid, errors = syllogism.validate()
        self.assertTrue(valid, errors)

    def test_invalid_mood_is_rejected(self) -> None:
        syllogism = Syllogism(
            "invalid", "AEE", 1,
            self.proposition("major", self.human, self.mortal, "A"),
            self.proposition("minor", self.socrates, self.human, "E"),
            self.proposition("conclusion", self.socrates, self.mortal, "E"),
        )
        self.assertFalse(syllogism.validate()[0])

    def test_term_count_must_be_three(self) -> None:
        repeated = self.proposition("minor", self.socrates, self.mortal, "A")
        syllogism = Syllogism(
            "bad-terms", "AAA", 1,
            self.proposition("major", self.human, self.mortal, "A"),
            repeated,
            self.proposition("conclusion", self.socrates, self.mortal, "A"),
        )
        self.assertFalse(syllogism.validate()[0])


class DisputationTests(unittest.TestCase):
    def test_answered_objection_requires_response(self) -> None:
        with self.assertRaises(ScholasticError):
            Objection("obj", "Counterclaim", "thesis",
                      status=DisputationStatus.ANSWERED)

    def test_distinguished_objection_requires_distinction(self) -> None:
        with self.assertRaises(ScholasticError):
            Objection("obj", "Counterclaim", "thesis",
                      status=DisputationStatus.DISTINGUISHED)

    def test_open_objection_keeps_disputation_unresolved(self) -> None:
        disputation = Disputation("d1", "Thesis",
                                  (Objection("obj1", "Objection", "thesis"),))
        self.assertEqual(disputation.unresolved, ("obj1",))
        self.assertFalse(disputation.resolved)

    def test_resolved_objection_and_determination(self) -> None:
        objection = Objection("obj1", "Objection", "thesis",
                              status=DisputationStatus.ANSWERED,
                              response="The objection is answered.")
        disputation = Disputation("d2", "Thesis", (objection,),
                                  determination="The thesis stands within its scope.")
        self.assertTrue(disputation.resolved)


class FallacyTests(unittest.TestCase):
    def test_catalogue_has_remediation_for_every_entry(self) -> None:
        results = diagnose_fallacies(FALLACIES, "The supplied argument.")
        self.assertEqual(len(results), len(FALLACIES))
        self.assertTrue(all(item.remediation for item in results))

    def test_unknown_fallacy_is_rejected(self) -> None:
        with self.assertRaises(ScholasticError):
            diagnose_fallacies(["invented"], "Argument")

    def test_duplicate_fallacy_ids_are_collapsed(self) -> None:
        results = diagnose_fallacies(["equivocation", "equivocation"], "Argument")
        self.assertEqual(len(results), 1)


if __name__ == "__main__":
    unittest.main()
