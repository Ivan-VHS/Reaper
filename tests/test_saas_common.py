from __future__ import annotations

import json
import re
import tempfile
import unittest
from pathlib import Path

from reaper import Interpreter


ROOT = Path(__file__).resolve().parents[1]
LIBRARY = ROOT / "stdlib" / "saas_common.rpr"
MANIFEST = ROOT / "stdlib" / "saas_common.v1.json"


class SaaSCommonLibraryTests(unittest.TestCase):
    def run_case(self, body: str, engine: str, data: dict | None = None) -> list[str]:
        with tempfile.TemporaryDirectory() as directory:
            fixture = Path(directory) / "fixtures.json"
            fixture.write_text(json.dumps(data or {}, ensure_ascii=False), encoding="utf-8")
            entry = Path(directory) / "case.rpr"
            source = (
                f'import "{LIBRARY.as_posix()}" as common\n'
                f'make data := read_json("{fixture.as_posix()}")\n'
                + body.strip() + "\n"
            )
            output: list[str] = []
            Interpreter(output=output.append).run(source, str(entry), engine=engine)
            return output

    def assert_both(self, body: str, expected: list[str], data: dict | None = None) -> None:
        for engine in ("treewalk", "vm"):
            with self.subTest(engine=engine):
                self.assertEqual(self.run_case(body, engine, data), expected)

    def test_manifest_and_public_api(self) -> None:
        manifest = json.loads(MANIFEST.read_text(encoding="utf-8"))
        source = LIBRARY.read_text(encoding="utf-8")
        names = re.findall(r"^export craft ([A-Za-z_][A-Za-z0-9_]*)\(", source, re.MULTILINE)
        declared = [name for group in manifest["groups"] for name in group["exports"]]
        self.assertEqual(manifest["schema"], "reaper.saas-common-library/v1")
        self.assertEqual(len(names), 50)
        self.assertEqual(len(set(names)), 50)
        self.assertEqual(names, declared)
        self.assertEqual(len(manifest["groups"]), 7)
        self.assertEqual(manifest["host_capabilities"], [])
        self.assertNotRegex(source, r"\?\?|\?\.")
        self.assertNotRegex(source, r"yield\s*\{|make\s+\w+\s*:=\s*\{")

    def test_validation_and_sanitization(self) -> None:
        self.assert_both(
            '''
            emit result_is_ok(common["normalize_email"](" Alice@Example.COM "))
            emit result_value(common["normalize_email"](" Alice@Example.COM "))
            emit result_error(common["normalize_email"]("not-an-email"))
            emit common["is_valid_slug"]("workspace-01")
            emit common["is_valid_slug"]("unsafe_slug")
            emit common["is_valid_slug"]("-bad")
            emit common["sanitize_text"]("<b>&hi</b>")
            emit common["is_strong_password"]("MixedCasePass123")
            emit result_is_err(common["validate_required_fields"](data["required_payload"], ["name", "email"]))
            emit common["clamp_number"](12, 0, 10)
            emit common["normalize_phone"]("+1 (234)-567.8900")
            emit common["is_valid_uuid_shape"]("550e8400-e29b-41d4-a716-446655440000")
            emit common["is_valid_uuid_shape"]("zzzzzzzz-zzzz-zzzz-zzzz-zzzzzzzzzzzz")
            ''',
            ["true", "alice@example.com", "invalid_email_at_count", "true", "false", "false",
             "&lt;b&gt;&amp;hi&lt;/b&gt;", "true", "true", "10", "+12345678900", "true", "true"],
            {"required_payload": {"name": "x", "email": ""}},
        )

    def test_authorization_sessions_and_tenant_isolation(self) -> None:
        self.assert_both(
            '''
            emit common["has_permission"](["member"], data["role_permissions"], "read")
            emit common["has_permission"](["member"], data["role_permissions"], "admin")
            emit result_is_ok(common["require_tenant_access"]("tenant-a", "tenant-a", false))
            emit result_error(common["require_tenant_access"]("tenant-a", "tenant-b", false))
            emit common["is_session_active"](data["session"], 100)
            emit common["build_session_record"]("s1", "u1", "t1", 100, 60)["expires_at"]
            emit common["mask_api_key"]("abcdef123456")
            emit common["is_ip_allowed"]("127.0.0.1", [])
            emit common["is_ip_allowed"]("10.0.0.1", ["127.0.0.1"])
            emit contains(common["merge_user_permissions"](["a", "b"], data["permissions"]), "admin")
            emit common["can_impersonate"](data["actor"], data["target"])
            ''',
            ["true", "false", "true", "tenant_access_denied", "true", "160",
             "abcd****3456", "true", "false", "true", "true"],
            {
                "role_permissions": {"member": ["read"]},
                "session": {"expires_at": 200, "revoked": False},
                "permissions": {"a": ["read", "write"], "b": ["write", "admin"]},
                "actor": {"id": "support", "is_support_admin": True},
                "target": {"id": "user", "impersonation_locked": False},
            },
        )

    def test_billing_proration_and_integer_money(self) -> None:
        self.assert_both(
            '''
            emit common["calculate_prorated_amount"](3100, 15, 30)
            emit common["apply_discount_cents"](10000, 10)
            emit common["calculate_tax_cents"](9000, 2000)
            emit common["calculate_invoice_totals"](data["line_items"], 10, 2000)["total_cents"]
            emit common["is_subscription_billable"](data["subscription"])
            emit common["check_quota_usage"](12, 10)["overage"]
            emit common["calculate_seat_upgrade_cost"](3, 5, 1000, 15, 30)
            emit common["split_revenue_share"](100, [1, 2, 3])[0]
            emit common["split_revenue_share"](100, [1, 2, 3])[2]
            emit common["format_currency_cents"](-105, "usd")
            emit common["format_currency_cents"](5, "eur")
            ''',
            ["1550", "9000", "1800", "5400", "true", "2", "1000", "17", "50", "-1.05 USD", "0.05 EUR"],
            {
                "line_items": [{"qty": 2, "unit_cents": 2500}],
                "subscription": {"status": "active", "cancel_at_period_end": False},
            },
        )

    def test_rate_limits_retries_queues_and_idempotency(self) -> None:
        self.assert_both(
            '''
            make rate := common["check_rate_limit"](nothing, 100, 3, 60)
            emit rate["allowed"]
            emit rate["remaining"]
            emit rate["next_bucket"]["count"]
            emit common["compute_backoff_ms"](3, 100, 700)
            emit common["should_retry_status"](503, 1, 3)
            emit common["should_retry_status"](503, 3, 3)
            emit size(common["enqueue_job"]([], "j1", "email", nothing, 5, 100))
            make dequeued := common["dequeue_next_job"](data["queue"])
            emit dequeued["job"]["id"]
            emit size(dequeued["remaining_queue"])
            make failed := common["mark_job_failed"](data["failed_job"], "timeout", 125, 3)
            emit failed["attempts"]
            emit failed["status"]
            emit failed["last_error"]
            make deduped := common["deduplicate_events"](data["events"], ["known"])
            emit size(deduped["events"])
            emit size(deduped["seen_ids"])
            ''',
            ["true", "2", "1", "700", "true", "false", "1", "high", "2", "1",
             "retrying", "timeout", "2", "3"],
            {
                "queue": [
                    {"id": "low", "priority": 1, "status": "pending"},
                    {"id": "high", "priority": 9, "status": "pending"},
                    {"id": "done", "priority": 99, "status": "completed"},
                ],
                "failed_job": {"id": "j1", "attempts": 0},
                "events": [{"id": "a"}, {"id": "a"}, {"id": "b"}, {"id": ""}],
            },
        )

    def test_pagination_filtering_search_and_projection(self) -> None:
        self.assert_both(
            '''
            emit common["paginate_items"]([1, 2, 3, 4], 2, 2)["items"][0]
            emit common["build_cursor_page"]([1, 2, 3, 4, 5], 2, 2)["next_cursor"]
            emit size(common["filter_active_records"](data["records"]))
            emit common["search_records_by_query"](data["named_records"], "name", "b")[0]["name"]
            make counts := common["count_records_by_status"](data["status_records"])
            emit counts["active"]
            emit counts["paused"]
            make public := common["pick_public_fields"](data["private_record"], ["id"])
            emit public["id"]
            emit has_key(public, "secret")
            emit common["sort_records_by_field"](data["sort_records"], "n", false)[0]["n"]
            emit common["sort_records_by_field"](data["sort_records"], "n", true)[0]["n"]
            ''',
            ["3", "4", "1", "Beta", "2", "1", "7", "false", "1", "3"],
            {
                "records": [{"id": "a"}, {"id": "b", "deleted_at": 12}, {"id": "c", "archived": True}],
                "named_records": [{"name": "Alpha"}, {"name": "Beta"}],
                "status_records": [{"status": "active"}, {"status": "active"}, {"status": "paused"}],
                "private_record": {"id": 7, "secret": "hidden"},
                "sort_records": [{"n": 3}, {"n": 1}, {"n": 2}],
            },
        )

    def test_feature_flags_config_and_experiments(self) -> None:
        self.assert_both(
            '''
            emit common["is_feature_enabled"](data["both_allowlists"], "t1", "pro")
            emit common["is_feature_enabled"](data["both_allowlists"], "t2", "pro")
            emit common["is_feature_enabled"](data["plan_allowlist"], "t1", "free")
            emit common["assign_experiment_bucket"](5, ["A", "B"])
            make merged := common["merge_tenant_config"](data["default_config"], data["overrides"], ["limit"])
            emit merged["limit"]
            emit merged["region"]
            emit common["get_config_int"](data["config"], "retries", 3)
            emit common["get_config_int"](data["config"], "broken", 3)
            emit common["is_maintenance_active"](data["maintenance"], 150)
            ''',
            ["true", "false", "false", "B", "10", "us", "4", "3", "true"],
            {
                "both_allowlists": {"enabled": True, "allowed_tenants": ["t1"], "allowed_plans": ["pro"]},
                "plan_allowlist": {"enabled": True, "allowed_plans": ["pro"]},
                "default_config": {"region": "us", "limit": 5},
                "overrides": {"limit": 10, "ignored": True},
                "config": {"retries": "4", "broken": "bad"},
                "maintenance": {"enabled": True, "start_at": 100, "end_at": 200},
            },
        )

    def test_audit_webhooks_sla_and_telemetry(self) -> None:
        self.assert_both(
            '''
            make audit := common["build_audit_entry"]("u1", "t1", "update", "invoice", "i9", 123)
            emit audit["action"]
            emit common["format_audit_summary"](audit)
            make envelope := common["build_webhook_envelope"]("evt1", "invoice.created", "t1", data["webhook_payload"], 123)
            emit envelope["api_version"]
            emit size(common["filter_webhook_subscriptions"](data["subscriptions"], "invoice.created"))
            emit common["compute_sla_bps"](1000, 2)
            make health := common["summarize_tenant_health"](data["health_snapshots"])
            emit health["services_count"]
            emit health["total_requests"]
            emit health["total_errors"]
            emit health["error_rate_bps"]
            emit health["healthy"]
            ''',
            ["update", "[123] u1 -> update (invoice:i9)", "2026-01", "2", "9980",
             "2", "2000", "15", "75", "true"],
            {
                "webhook_payload": {"id": "i9"},
                "subscriptions": [
                    {"active": True, "events": ["invoice.created"]},
                    {"active": False, "events": ["invoice.created"]},
                    {"active": True, "events": ["*"]},
                ],
                "health_snapshots": [{"requests": 1000, "errors": 5}, {"requests": 1000, "errors": 10}],
            },
        )

    def test_security_and_boundary_regressions(self) -> None:
        self.assert_both(
            '''
            emit common["is_feature_enabled"](data["tenant_blocked"], "tenant-x", "pro")
            emit common["dequeue_next_job"](data["completed_queue"])["job"] == nothing
            emit common["format_currency_cents"](-1, "usd")
            emit common["sanitize_text"]("&lt;script&gt;")
            emit common["get_config_int"](data["config"], "huge", 3)
            ''',
            ["false", "true", "-0.01 USD", "&amp;lt;script&amp;gt;", "3"],
            {
                "tenant_blocked": {"enabled": True, "blocked_tenants": ["tenant-x"]},
                "completed_queue": [{"id": "done", "priority": 100, "status": "completed"}],
                "config": {"huge": "bad"},
            },
        )


if __name__ == "__main__":
    unittest.main()
