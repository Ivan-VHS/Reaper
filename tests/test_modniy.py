from __future__ import annotations

import copy
import json
import tempfile
import unittest
from pathlib import Path

from reaper.modniy import (
    DEFAULT_REGISTRY,
    MESSAGE_SCHEMA,
    ModniyValidationError,
    load_registry,
    validate_message,
    validate_registry,
)


class ModniyRegistryTests(unittest.TestCase):
    def setUp(self) -> None:
        self.registry = load_registry()

    def test_checked_in_registry_is_valid(self) -> None:
        validate_registry(self.registry)
        self.assertEqual(len(self.registry["modules"]), 14)

    def test_duplicate_module_id_is_rejected(self) -> None:
        broken = copy.deepcopy(self.registry)
        broken["modules"].append(copy.deepcopy(broken["modules"][0]))
        with self.assertRaisesRegex(ModniyValidationError, "duplicate module id"):
            validate_registry(broken)

    def test_duplicate_contract_owner_is_rejected(self) -> None:
        broken = copy.deepcopy(self.registry)
        broken["modules"][1]["provides"].append(broken["modules"][0]["provides"][0])
        with self.assertRaisesRegex(ModniyValidationError, "multiple owners"):
            validate_registry(broken)

    def test_unresolved_requirement_is_rejected(self) -> None:
        broken = copy.deepcopy(self.registry)
        broken["modules"][1]["requires"].append("org.ivanvhs.modniy.missing.capability/1.0")
        with self.assertRaisesRegex(ModniyValidationError, "unresolved required contract"):
            validate_registry(broken)

    def test_dependency_cycle_is_rejected(self) -> None:
        broken = copy.deepcopy(self.registry)
        # Reaper policy depends on the core validator. Make the core depend on
        # the policy contract to create a real two-node cycle.
        broken["modules"][0]["requires"].append("org.ivanvhs.modniy.policy.plan/1.0")
        with self.assertRaisesRegex(ModniyValidationError, "dependency cycle"):
            validate_registry(broken)

    def test_effects_need_explicit_approval(self) -> None:
        broken = copy.deepcopy(self.registry)
        host = next(item for item in broken["modules"] if item["id"] == "dak.host")
        host["approval_required"] = False
        with self.assertRaisesRegex(ModniyValidationError, "effects require explicit approval"):
            validate_registry(broken)

    def test_services_cannot_autostart(self) -> None:
        broken = copy.deepcopy(self.registry)
        broken["modules"][0]["enabled_by_default"] = True
        with self.assertRaisesRegex(ModniyValidationError, "disabled by default"):
            validate_registry(broken)

    def test_verified_service_requires_immutable_provenance(self) -> None:
        broken = copy.deepcopy(self.registry)
        module = broken["modules"][0]
        module["maturity"] = "verified"
        module["evidence"]["source_commit"] = None
        module["evidence"]["artifact_sha256"] = None
        with self.assertRaisesRegex(ModniyValidationError, "immutable source commit"):
            validate_registry(broken)

    def test_duplicate_json_keys_are_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / "registry.json"
            path.write_text('{"schema":"a","schema":"b"}', encoding="utf-8")
            with self.assertRaisesRegex(ModniyValidationError, "duplicate JSON key"):
                load_registry(path)


    def test_oversized_registry_is_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / "registry.json"
            path.write_bytes(b"x" * (4 * 1024 * 1024 + 1))
            with self.assertRaisesRegex(ModniyValidationError, "exceeds 4194304 bytes"):
                load_registry(path)


class ModniyMessageTests(unittest.TestCase):
    def valid_message(self) -> dict[str, object]:
        return {
            "schema": MESSAGE_SCHEMA,
            "message_id": "msg-0001",
            "kind": "request",
            "source": "mora.desktop",
            "target": "memento.state",
            "contract": "org.ivanvhs.modniy.workspace.state/1.0",
            "created_ms": 1000,
            "deadline_ms": 5000,
            "payload": {"operation": "snapshot.read", "workspace_id": "workspace-demo"},
        }

    def test_valid_request_envelope_is_accepted(self) -> None:
        validate_message(self.valid_message())

    def test_response_requires_correlation_id(self) -> None:
        message = self.valid_message()
        message["kind"] = "response"
        with self.assertRaisesRegex(ModniyValidationError, "requires correlation_id"):
            validate_message(message)

    def test_unknown_fields_are_rejected(self) -> None:
        message = self.valid_message()
        message["shell_command"] = "should never be an envelope field"
        with self.assertRaisesRegex(ModniyValidationError, "unknown fields"):
            validate_message(message)

    def test_expired_deadline_shape_is_rejected(self) -> None:
        message = self.valid_message()
        message["deadline_ms"] = 999
        with self.assertRaisesRegex(ModniyValidationError, "not earlier than created_ms"):
            validate_message(message)

    def test_non_json_values_are_rejected(self) -> None:
        message = self.valid_message()
        message["payload"] = {"value": float("nan")}
        with self.assertRaisesRegex(ModniyValidationError, "not valid bounded JSON"):
            validate_message(message)

    def test_message_size_is_bounded(self) -> None:
        message = self.valid_message()
        message["payload"] = {"data": "x" * 2048}
        with self.assertRaisesRegex(ModniyValidationError, "exceeds the 256-byte limit"):
            validate_message(message, max_bytes=256)

    def test_malformed_contract_is_rejected(self) -> None:
        message = self.valid_message()
        message["contract"] = "workspace.state.v1"
        with self.assertRaisesRegex(ModniyValidationError, "invalid contract id"):
            validate_message(message)


if __name__ == "__main__":
    unittest.main()
