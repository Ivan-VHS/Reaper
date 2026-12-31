from __future__ import annotations

import json
import unittest
from pathlib import Path

from reaper.error_to_code import (
    amplify_runtime_error,
    execute_with_amplification,
    run_with_bounded_retry,
)
from reaper.errors import ReaperRuntimeError


class ErrorToCodeTests(unittest.TestCase):
    def test_report_is_deterministic_and_does_not_copy_sensitive_payloads(self):
        error = ReaperRuntimeError(
            "password=do-not-copy-this-message",
            kind="glitch",
            details={"token": "secret-payload"},
        )
        first = amplify_runtime_error(
            error,
            operation_id="index.refresh",
            idempotent=True,
            input_fingerprint="a" * 64,
        )
        second = amplify_runtime_error(
            error,
            operation_id="index.refresh",
            idempotent=True,
            input_fingerprint="a" * 64,
        )
        serialized = json.dumps(first, ensure_ascii=False)
        self.assertEqual(first["report_id"], second["report_id"])
        self.assertNotIn("do-not-copy-this-message", serialized)
        self.assertNotIn("secret-payload", serialized)
        self.assertNotIn("password", serialized)
        self.assertEqual(first["diagnostic"]["code"], error.code)
        self.assertEqual(first["repair"]["automatic_execution"], False)
        self.assertEqual(first["repair"]["human_review_required"], True)

    def test_unknown_failure_metadata_is_sanitized_in_the_report(self):
        error = ReaperRuntimeError(
            "message must not be copied",
            kind="token=private-value",
            severity="token=private-value",
            action="token=private-value",
            stage="token=private-value",
        )
        report = amplify_runtime_error(error, operation_id="safe.report")
        serialized = json.dumps(report, ensure_ascii=False)
        self.assertNotIn("private-value", serialized)
        self.assertEqual(report["diagnostic"]["kind"], "unclassified")
        self.assertEqual(report["diagnostic"]["severity"], "error")
        self.assertEqual(report["diagnostic"]["stage"], "runtime")
        self.assertEqual(report["diagnostic"]["recommended_action"], "inspect")

    def test_report_keys_match_the_versioned_schema_contract(self):
        root = Path(__file__).resolve().parents[1]
        schema = json.loads(
            (root / "schemas" / "runtime-error-to-code.v1.schema.json").read_text(encoding="utf-8")
        )
        report = amplify_runtime_error(
            ReaperRuntimeError("fixture", kind="bug"),
            operation_id="compiler.parse",
        )
        self.assertEqual(set(report), set(schema["required"]))
        self.assertFalse(schema["additionalProperties"])
        self.assertEqual(schema["properties"]["schema"]["const"], report["schema"])

    def test_idempotency_flag_must_be_a_boolean(self):
        calls = []
        with self.assertRaises(TypeError):
            execute_with_amplification(
                lambda: calls.append(1),
                operation_id="flag.check",
                idempotent=1,
            )
        with self.assertRaises(TypeError):
            amplify_runtime_error(
                ReaperRuntimeError("fixture", kind="glitch"),
                operation_id="flag.check",
                idempotent=1,
            )
        self.assertEqual(calls, [])

    def test_only_explicitly_idempotent_retryable_glitches_get_a_handler(self):
        eligible = amplify_runtime_error(
            ReaperRuntimeError("transient", kind="glitch"),
            operation_id="cache.refresh",
            idempotent=True,
        )
        self.assertEqual(eligible["handler"]["state"], "generated")
        self.assertIn("execute_with_amplification", eligible["handler"]["code"])
        self.assertTrue(eligible["retry"]["eligible"])
        compile(eligible["handler"]["code"], "<generated-handler>", "exec")
        compile(eligible["regression_test"]["code"], "<generated-test>", "exec")

        not_idempotent = amplify_runtime_error(
            ReaperRuntimeError("transient", kind="glitch"),
            operation_id="payment.capture",
            idempotent=False,
        )
        self.assertEqual(not_idempotent["handler"]["state"], "not-generated")
        self.assertFalse(not_idempotent["retry"]["eligible"])

        fault = amplify_runtime_error(
            ReaperRuntimeError("resource lost", kind="fault"),
            operation_id="device.flash",
            idempotent=True,
        )
        self.assertEqual(fault["handler"]["state"], "not-generated")
        self.assertFalse(fault["retry"]["eligible"])

    def test_explicit_idempotent_glitch_retries_with_bounded_backoff(self):
        calls = []
        delays = []

        def operation():
            calls.append(len(calls) + 1)
            if len(calls) < 3:
                raise ReaperRuntimeError("temporary", kind="glitch")
            return "recovered"

        result = run_with_bounded_retry(
            operation,
            idempotent=True,
            attempts=3,
            base_delay_seconds=0.01,
            max_delay_seconds=0.02,
            sleeper=delays.append,
        )
        self.assertEqual(result, "recovered")
        self.assertEqual(calls, [1, 2, 3])
        self.assertEqual(delays, [0.01, 0.02])

    def test_fault_and_non_retryable_glitch_are_never_retried(self):
        for error in (
            ReaperRuntimeError("restore me", kind="fault"),
            ReaperRuntimeError("not transient", kind="glitch", retryable=False),
        ):
            calls = []

            def operation():
                calls.append(1)
                raise error

            with self.subTest(kind=error.kind), self.assertRaises(ReaperRuntimeError):
                run_with_bounded_retry(
                    operation,
                    idempotent=True,
                    attempts=4,
                    sleeper=lambda _: self.fail("unexpected retry"),
                )
            self.assertEqual(len(calls), 1)

    def test_non_idempotent_execution_runs_once_and_attaches_a_report(self):
        calls = []
        expected = ReaperRuntimeError("must not retry", kind="glitch")

        def operation():
            calls.append(1)
            raise expected

        with self.assertRaises(ReaperRuntimeError) as raised:
            execute_with_amplification(
                operation,
                operation_id="transaction.commit",
                idempotent=False,
                sleeper=lambda _: self.fail("unexpected retry"),
            )
        self.assertIs(raised.exception, expected)
        self.assertEqual(len(calls), 1)
        self.assertEqual(expected.amplification["diagnostic"]["code"], expected.code)

    def test_non_typed_exception_is_not_retried(self):
        calls = []

        def operation():
            calls.append(1)
            raise OSError("transport unavailable")

        with self.assertRaises(OSError):
            execute_with_amplification(
                operation,
                operation_id="network.lookup",
                idempotent=True,
                attempts=3,
                sleeper=lambda _: self.fail("unexpected retry"),
            )
        self.assertEqual(len(calls), 1)

    def test_retry_callback_can_only_restrict_the_default_policy(self):
        calls = []

        def operation():
            calls.append(1)
            raise ReaperRuntimeError("transient", kind="glitch")

        with self.assertRaises(ReaperRuntimeError):
            run_with_bounded_retry(
                operation,
                idempotent=True,
                attempts=3,
                retryable=lambda _: False,
                sleeper=lambda _: self.fail("unexpected retry"),
            )
        self.assertEqual(len(calls), 1)

    def test_operation_and_fingerprint_are_validated_before_execution(self):
        calls = []

        def operation():
            calls.append(1)
            return "unsafe"

        for operation_id, fingerprint in (
            ("../outside", None),
            ("", None),
            ("valid.operation", "not-a-sha256"),
        ):
            with self.subTest(operation_id=operation_id, fingerprint=fingerprint):
                with self.assertRaises(ValueError):
                    execute_with_amplification(
                        operation,
                        operation_id=operation_id,
                        input_fingerprint=fingerprint,
                        idempotent=True,
                    )
        self.assertEqual(calls, [])

    def test_retry_budget_and_delay_limits_are_enforced(self):
        with self.assertRaises(ValueError):
            run_with_bounded_retry(lambda: None, idempotent=False)
        with self.assertRaises(ValueError):
            run_with_bounded_retry(lambda: None, idempotent=True, attempts=6)
        with self.assertRaises(ValueError):
            run_with_bounded_retry(
                lambda: None,
                idempotent=True,
                max_delay_seconds=2.1,
            )


if __name__ == "__main__":
    unittest.main()
