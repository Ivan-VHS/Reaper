from __future__ import annotations

import unittest

from reaper.refinements import (
    RefinementContract,
    RefinementError,
    RefinementWitness,
    prove_slice,
)


class RefinementContractTests(unittest.TestCase):
    def test_slice_contract_issues_a_bound_witness(self):
        witness = prove_slice(8, 16, 64)
        self.assertIsInstance(witness, RefinementWitness)
        self.assertEqual(witness.contract_id, "memory.slice.v1")
        self.assertEqual(len(witness.contract_digest), 64)
        self.assertEqual(len(witness.values_digest), 64)

    def test_slice_contract_rejects_out_of_bounds_and_overflow(self):
        for values in ((8, 64, 64), (sys_max(), 2, sys_max()), (-1, 0, 5)):
            with self.subTest(values=values), self.assertRaises(RefinementError):
                prove_slice(*values)

    def test_bool_is_not_accepted_as_an_integer_slice_bound(self):
        with self.assertRaises(RefinementError):
            prove_slice(True, 1, 2)

    def test_custom_refinement_is_bounded_and_deterministic(self):
        contract = RefinementContract("packet.v1", "length >= 0 and length <= capacity")
        first = contract.prove({"length": 10, "capacity": 32})
        second = contract.prove({"length": 10, "capacity": 32})
        self.assertEqual(first.values_digest, second.values_digest)
        with self.assertRaises(RefinementError):
            contract.prove({"length": 33, "capacity": 32})

    def test_refinement_parser_rejects_arbitrary_calls_and_attributes(self):
        with self.assertRaises(RefinementError):
            RefinementContract("unsafe.v1", "__import__('os').system('true')")
        with self.assertRaises(RefinementError):
            RefinementContract("unsafe.v1", "value.__class__ == int")


def sys_max():
    import sys
    return sys.maxsize


if __name__ == "__main__":
    unittest.main()
