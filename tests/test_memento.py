from __future__ import annotations

import json
import tempfile
import threading
import unittest
import urllib.error
import urllib.request
from datetime import timedelta
from pathlib import Path

from reaper.memento import (
    BUILD_CODE,
    RELEASE_CODE,
    ConflictError,
    MementoHTTPServer,
    Store,
    advance_recurrence,
    iso_now,
    utc_now,
    validate_bind_policy,
)


class StoreTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temp = tempfile.TemporaryDirectory()
        self.store = Store(Path(self.temp.name) / "memento.sqlite3")

    def tearDown(self) -> None:
        self.temp.cleanup()

    def create(self, **overrides):
        payload = {"title": "Living idea", "body": "Keep the thread.", "kind": "note", "tags": ["one", "two"]}
        payload.update(overrides)
        return self.store.create(payload)

    def test_store_uses_sqlite_wal_and_creates_sticker(self):
        item = self.create(pinned=True)
        self.assertEqual(item["title"], "Living idea")
        self.assertEqual(item["tags"], ["one", "two"])
        self.assertTrue(item["pinned"])
        with self.store.connect() as db:
            self.assertEqual(db.execute("PRAGMA journal_mode").fetchone()[0].lower(), "wal")
            self.assertEqual(db.execute("PRAGMA synchronous").fetchone()[0], 2)

    def test_create_rejects_invalid_fields(self):
        with self.assertRaises(ValueError):
            self.create(title="   ")
        with self.assertRaises(ValueError):
            self.create(priority=9)
        with self.assertRaises(ValueError):
            self.create(due_at="tomorrow")
        with self.assertRaises(ValueError):
            self.create(pinned="false")

    def test_update_requires_revision_and_rejects_stale_write(self):
        item = self.create()
        updated = self.store.update(item["id"], {"revision": item["revision"], "title": "Changed"})
        self.assertEqual(updated["title"], "Changed")
        with self.assertRaises(ConflictError):
            self.store.update(item["id"], {"revision": item["revision"], "title": "Stale"})

    def test_completion_records_history_and_releases_dependent_card(self):
        prerequisite = self.create(title="Prerequisite", due_at=None)
        dependent = self.create(title="Dependent")
        linked = self.store.add_link(dependent["id"], {"target_id": prerequisite["id"], "relation": "depends_on"})
        self.assertEqual(linked["state"], "waiting")
        with self.assertRaises(ConflictError):
            self.store.transition(dependent["id"], "complete")
        completed = self.store.transition(prerequisite["id"], "complete")
        self.assertEqual(completed["state"], "completed")
        released = self.store.get(dependent["id"])
        self.assertEqual(released["state"], "active")
        self.assertTrue(any(event["type"] == "dependency_released" for event in self.store.events(dependent["id"])))

    def test_dependency_cycles_are_rejected(self):
        first = self.create(title="First")
        second = self.create(title="Second")
        self.store.add_link(first["id"], {"target_id": second["id"], "relation": "depends_on"})
        with self.assertRaises(ConflictError):
            self.store.add_link(second["id"], {"target_id": first["id"], "relation": "depends_on"})

    def test_recurring_completion_advances_date_and_preserves_cycle_count(self):
        due = (utc_now() + timedelta(hours=1)).isoformat().replace("+00:00", "Z")
        item = self.create(title="Daily", due_at=due, recurrence="daily", kind="habit")
        completed = self.store.transition(item["id"], "complete")
        self.assertEqual(completed["state"], "active")
        self.assertEqual(completed["completed_count"], 1)
        self.assertNotEqual(completed["due_at"], due)
        self.assertTrue(any(event["type"] == "cycle_completed" for event in self.store.events(item["id"])))

    def test_notifications_are_idempotent_and_snooze_creates_new_signal(self):
        past = (utc_now() - timedelta(minutes=1)).isoformat().replace("+00:00", "Z")
        item = self.create(title="Due now", due_at=past)
        first = self.store.notifications(0)
        self.assertEqual(len(first), 1)
        self.assertEqual(self.store.notifications(0)[0]["id"], first[0]["id"])
        future = (utc_now() + timedelta(hours=1)).isoformat().replace("+00:00", "Z")
        snoozed = self.store.transition(item["id"], "snooze", {"until": future})
        self.assertEqual(snoozed["due_at"], future)
        self.assertEqual(snoozed["snooze_until"], future)
        self.assertEqual(self.store.notifications(first[0]["id"]), [])

    def test_monthly_recurrence_clamps_end_of_month(self):
        self.assertEqual(advance_recurrence("2026-01-31T09:30:00Z", "monthly"), "2026-02-28T09:30:00Z")
        self.assertEqual(advance_recurrence("2026-03-31T09:30:00Z", "monthly"), "2026-04-30T09:30:00Z")

    def test_summary_counts_states(self):
        self.create()
        self.create(title="Waiting", state="waiting")
        self.create(title="Archived")
        self.store.transition(self.store.list("all")[0]["id"], "archive")
        summary = self.store.summary()
        self.assertGreaterEqual(summary["active"], 1)
        self.assertGreaterEqual(summary["waiting"], 1)


class BindPolicyTests(unittest.TestCase):
    def test_remote_bind_requires_bearer_token_and_tls(self):
        with self.assertRaises(ValueError):
            validate_bind_policy("0.0.0.0", None, None, None)
        with self.assertRaises(ValueError):
            validate_bind_policy("0.0.0.0", "x" * 32, None, None)
        with self.assertRaises(ValueError):
            validate_bind_policy("0.0.0.0", "x" * 32, "cert.pem", None)
        validate_bind_policy("0.0.0.0", "x" * 32, "cert.pem", "key.pem")

    def test_loopback_can_run_without_tls(self):
        validate_bind_policy("127.0.0.1", None, None, None)


class HTTPTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temp = tempfile.TemporaryDirectory()
        self.store = Store(Path(self.temp.name) / "api.sqlite3")
        self.server = MementoHTTPServer(("127.0.0.1", 0), self.store, "unit-test-access-token")
        self.thread = threading.Thread(target=self.server.serve_forever, daemon=True)
        self.thread.start()
        self.base = f"http://127.0.0.1:{self.server.server_address[1]}"

    def tearDown(self) -> None:
        self.server.shutdown()
        self.server.server_close()
        self.thread.join(timeout=2)
        self.temp.cleanup()

    def request(self, path: str, *, method="GET", payload=None, token="unit-test-access-token"):
        data = None if payload is None else json.dumps(payload).encode()
        request = urllib.request.Request(self.base + path, data=data, method=method)
        if token:
            request.add_header("Authorization", "Bearer " + token)
        if data is not None:
            request.add_header("Content-Type", "application/json")
        with urllib.request.urlopen(request, timeout=3) as response:
            raw = response.read().decode()
            content_type = response.headers.get("Content-Type", "")
            body = json.loads(raw) if "json" in content_type else raw
            return response.status, body

    def test_shell_health_and_authenticated_api(self):
        status, body = self.request("/")
        self.assertEqual(status, 200)
        self.assertIn("MEMENTO", body)
        status, health = self.request("/api/health")
        self.assertEqual(status, 200)
        self.assertEqual(health["release"], RELEASE_CODE)
        self.assertEqual(health["build"], BUILD_CODE)
        self.assertTrue(health["ok"])

    def test_missing_access_token_is_rejected(self):
        request = urllib.request.Request(self.base + "/api/health")
        with self.assertRaises(urllib.error.HTTPError) as caught:
            urllib.request.urlopen(request, timeout=3)
        self.assertEqual(caught.exception.code, 401)

    def test_create_and_list_api(self):
        _, created = self.request("/api/stickers", method="POST", payload={"title": "API note", "body": "Ready"})
        self.assertEqual(created["title"], "API note")
        _, listing = self.request("/api/stickers?view=all")
        self.assertEqual(len(listing["items"]), 1)
        self.assertEqual(listing["items"][0]["id"], created["id"])


if __name__ == "__main__":
    unittest.main()
