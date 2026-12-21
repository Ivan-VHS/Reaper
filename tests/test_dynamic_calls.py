from __future__ import annotations

import unittest

from reaper.capabilities import CapabilityAuthority, CapabilityDenied, CapabilityRequest
from reaper.dynamic_calls import (
    DynamicCallError,
    DynamicCallRegistry,
    OwnershipMode,
    ParameterContract,
)
from reaper.resources import Region, RegionReference


class DynamicCallRegistryTests(unittest.TestCase):
    def test_shared_borrow_is_scoped_and_owner_survives(self):
        region = Region()
        owner = region.allocate(41)
        registry = DynamicCallRegistry()
        contract = registry.register(
            "memory.inspect",
            [ParameterContract("value", RegionReference, OwnershipMode.BORROW_SHARED)],
            lambda value: value.read() + 1,
            result_type=int,
            resource_scope="memory/region-a",
        )
        self.assertEqual(
            registry.dispatch("memory.inspect", contract.signature_id, [owner], principal="host"),
            42,
        )
        self.assertEqual(owner.read(), 41)

    def test_exclusive_borrow_can_mutate_then_releases_lease(self):
        region = Region()
        owner = region.allocate(10)
        registry = DynamicCallRegistry()

        def increment(value):
            value.write(value.read() + 1)
            return value.read()

        contract = registry.register(
            "memory.increment",
            [ParameterContract("value", RegionReference, OwnershipMode.BORROW_EXCLUSIVE)],
            increment,
            result_type=int,
            resource_scope="memory/region-b",
        )
        self.assertEqual(
            registry.dispatch("memory.increment", contract.signature_id, [owner], principal="host"),
            11,
        )
        self.assertEqual(owner.read(), 11)

    def test_move_invalidates_old_owner(self):
        region = Region()
        owner = region.allocate("payload")
        registry = DynamicCallRegistry()
        contract = registry.register(
            "memory.take",
            [ParameterContract("value", RegionReference, OwnershipMode.MOVE)],
            lambda value: value,
            result_type=RegionReference,
            resource_scope="memory/region-c",
        )
        moved = registry.dispatch("memory.take", contract.signature_id, [owner], principal="host")
        with self.assertRaises(Exception):
            owner.read()
        self.assertEqual(moved.read(), "payload")

    def test_unregistered_symbol_and_bad_signature_fail_closed(self):
        registry = DynamicCallRegistry()
        contract = registry.register("math.double", [ParameterContract("value", int)], lambda value: value * 2, result_type=int, resource_scope="math")
        with self.assertRaises(DynamicCallError):
            registry.dispatch("math.unknown", contract.signature_id, [2], principal="host")
        with self.assertRaises(DynamicCallError):
            registry.dispatch("math.double", "wrong-signature", [2], principal="host")
        with self.assertRaises(DynamicCallError):
            registry.dispatch("math.double", contract.signature_id, ["2"], principal="host")

    def test_effect_capability_is_required_before_resource_move(self):
        authority = CapabilityAuthority(secret=b"k" * 32)
        request = CapabilityRequest.parse({
            "principal": "reaper-test",
            "resource": "memory/region-d",
            "actions": ["native"],
            "ttl_seconds": 60,
        })
        token = authority.issue(request)
        region = Region()
        owner = region.allocate("still-owned")
        registry = DynamicCallRegistry()
        contract = registry.register(
            "native.consume",
            [ParameterContract("value", RegionReference, OwnershipMode.MOVE)],
            lambda value: value,
            result_type=RegionReference,
            effects=["native"],
            resource_scope="memory/region-d",
        )
        with self.assertRaises(CapabilityDenied):
            registry.dispatch(
                "native.consume", contract.signature_id, [owner],
                principal="reaper-test", authority=authority, grants={},
            )
        self.assertEqual(owner.read(), "still-owned")
        moved = registry.dispatch(
            "native.consume", contract.signature_id, [owner],
            principal="reaper-test", authority=authority, grants={"native": token},
        )
        self.assertEqual(moved.read(), "still-owned")
        authority.close()

    def test_custom_validator_requires_a_stable_identity(self):
        registry = DynamicCallRegistry()
        with self.assertRaises(DynamicCallError):
            registry.register(
                "bounded.value",
                [ParameterContract("value", int, validator=lambda value: value < 10)],
                lambda value: value,
                result_type=int,
                resource_scope="values",
            )


if __name__ == "__main__":
    unittest.main()
