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
