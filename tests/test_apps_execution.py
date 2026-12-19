from __future__ import annotations

import unittest

from reaper.apps import ApplicationInputError, run_app


class ReaperApplicationExecutionTests(unittest.TestCase):
    def test_api_gateway_dispatches_registered_app_handler(self) -> None:
        result = run_app("api_gateway", {
            "execute": True,
            "request": {
                "request_id": "req-dispatch-1",
                "method": "POST",
                "path": "/normalize",
                "body": {"rows": [{"sku": " ab-1 ", "price": "2.50", "qty": 3}]},
            },
            "routes": [{"id": "normalize", "method": "POST", "path": "/normalize",
                        "handler": "table_cleaner"}],
        })["result"]
        self.assertEqual(result["decision"], "dispatched")
        self.assertTrue(result["dispatch_performed"])
        self.assertEqual(result["response"]["status"], 200)
        self.assertEqual(result["response"]["body"]["app_id"], "table_cleaner")
        self.assertEqual(result["response"]["body"]["result"]["rows"][0]["sku"], "AB-1")

    def test_api_gateway_keeps_planning_as_the_default(self) -> None:
        result = run_app("api_gateway", {
            "request": {"request_id": "req-plan", "method": "GET", "path": "/health"},
            "routes": [{"method": "GET", "path": "/health", "handler": "telemetry_guard"}],
        })["result"]
        self.assertEqual(result["decision"], "dispatch_plan")
        self.assertFalse(result["dispatch_performed"])

    def test_dag_runner_executes_registered_handlers_after_approval(self) -> None:
        result = run_app("dag_runner", {
            "execute": True,
            "approval": {"approved": True, "scope": "registered-app-handlers", "acknowledged_risks": True},
            "tasks": [
                {"id": "inspect", "deps": [], "app_id": "telemetry_guard", "payload": {
                    "readings": [{"id": "sensor-1", "temp_c": 25, "voltage_v": 12, "current_a": 2}],
                }},
                {"id": "normalize", "deps": ["inspect"], "app_id": "table_cleaner", "payload": {
                    "rows": [{"sku": " xy-1 ", "price": "1.25", "qty": 2}],
                }},
            ],
        })["result"]
        self.assertEqual(result["status"], "passed")
        self.assertTrue(result["execution_performed"])
        self.assertEqual(result["order"], ["inspect", "normalize"])
        self.assertEqual(result["completed_count"], 2)
        self.assertEqual(result["results"]["normalize"]["app_id"], "table_cleaner")

    def test_dag_runner_requires_explicit_approval(self) -> None:
        with self.assertRaisesRegex(ApplicationInputError, "approval"):
            run_app("dag_runner", {
                "execute": True,
                "tasks": [{"id": "one", "deps": [], "app_id": "telemetry_guard", "payload": {"readings": []}}],
            })

    def test_dag_runner_rejects_recursive_dispatch_handlers(self) -> None:
        with self.assertRaisesRegex(ApplicationInputError, "recursive app dispatch"):
            run_app("dag_runner", {
                "execute": True,
                "approval": {"approved": True, "scope": "registered-app-handlers", "acknowledged_risks": True},
                "tasks": [{"id": "loop", "app_id": "dag_runner", "payload": {"tasks": []}}],
            })

    def test_api_gateway_rejects_recursive_dispatch(self) -> None:
        with self.assertRaisesRegex(ApplicationInputError, "recursive gateway or DAG dispatch"):
            run_app("api_gateway", {
                "execute": True,
                "request": {"request_id": "req-loop", "method": "POST", "path": "/loop", "body": {}},
                "routes": [{"method": "POST", "path": "/loop", "handler": "api_gateway"}],
            })


if __name__ == "__main__":
    unittest.main()
