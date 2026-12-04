"""MEMENTO: local-first living stickers for Reaper.

The application is a single-origin, dependency-free PWA backed by SQLite/WAL.
The HTTP service binds to loopback by default. Non-loopback binds require an
explicit bearer token; no user content leaves the selected local database.
"""
from __future__ import annotations

import argparse
import calendar
from contextlib import contextmanager
import hmac
import ipaddress
import json
import sqlite3
import ssl
import sys
import threading
import uuid
import webbrowser
from datetime import datetime, timedelta, timezone
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from typing import Any
from urllib.parse import parse_qs, unquote, urlsplit

APP_NAME = "MEMENTO"
VERSION = "1.0.0"
RELEASE_CODE = "MNT-REL-1.0.0"
BUILD_CODE = "MNT-BLD-20261205.01"
SCHEMA_VERSION = 1
KINDS = {"note", "task", "event", "habit", "question"}
STATES = {"active", "waiting", "completed", "archived"}
RECURRENCES = {"none", "daily", "weekly", "monthly"}
RELATIONS = {"related", "depends_on", "blocks"}
COLORS = {"mint", "sun", "lilac", "coral", "sky", "graphite"}
MAX_BODY_BYTES = 64 * 1024


def utc_now() -> datetime:
    return datetime.now(timezone.utc).replace(microsecond=0)


def iso_now() -> str:
    return utc_now().isoformat().replace("+00:00", "Z")


def parse_datetime(value: str | None, *, field: str = "date") -> str | None:
    if value in (None, ""):
        return None
    if not isinstance(value, str):
        raise ValueError(f"{field} must be an ISO-8601 string")
    try:
        parsed = datetime.fromisoformat(value.replace("Z", "+00:00"))
    except ValueError as exc:
        raise ValueError(f"{field} must be an ISO-8601 timestamp") from exc
    if parsed.tzinfo is None:
        raise ValueError(f"{field} must include a timezone")
    return parsed.astimezone(timezone.utc).replace(microsecond=0).isoformat().replace("+00:00", "Z")


def advance_recurrence(value: str | None, recurrence: str) -> str | None:
    if not value or recurrence == "none":
        return value
    current = datetime.fromisoformat(value.replace("Z", "+00:00"))
    if recurrence == "daily":
        following = current + timedelta(days=1)
    elif recurrence == "weekly":
        following = current + timedelta(days=7)
    elif recurrence == "monthly":
        # Clamp to the final day in the following month (e.g. Jan 31 -> Feb 28).
        year = current.year + (1 if current.month == 12 else 0)
        month = 1 if current.month == 12 else current.month + 1
        last_day = calendar.monthrange(year, month)[1]
        following = current.replace(year=year, month=month, day=min(current.day, last_day))
    else:
        raise ValueError("unsupported recurrence")
    return following.astimezone(timezone.utc).replace(microsecond=0).isoformat().replace("+00:00", "Z")


class ConflictError(RuntimeError):
    """An optimistic-concurrency or workflow precondition failed."""


class Store:
    """SQLite repository with WAL durability and an append-only event trail."""

    def __init__(self, path: str | Path):
        self.path = Path(path).expanduser().resolve()
        self.path.parent.mkdir(parents=True, exist_ok=True)
        self._init_lock = threading.Lock()
        self.initialize()

    def connect(self) -> sqlite3.Connection:
        connection = sqlite3.connect(self.path, timeout=10)
        connection.row_factory = sqlite3.Row
        connection.execute("PRAGMA foreign_keys = ON")
        connection.execute("PRAGMA busy_timeout = 10000")
        return connection

    @contextmanager
    def session(self):
        connection = self.connect()
        try:
            yield connection
            connection.commit()
        except Exception:
            connection.rollback()
            raise
        finally:
            connection.close()

    def initialize(self) -> None:
        with self._init_lock, self.session() as db:
            db.execute("PRAGMA journal_mode = WAL")
            db.execute("PRAGMA synchronous = FULL")
            db.executescript(
                """
                CREATE TABLE IF NOT EXISTS metadata (
                    key TEXT PRIMARY KEY,
                    value TEXT NOT NULL
                );
                CREATE TABLE IF NOT EXISTS stickers (
                    id TEXT PRIMARY KEY,
                    title TEXT NOT NULL CHECK(length(title) BETWEEN 1 AND 160),
                    body TEXT NOT NULL DEFAULT '',
                    kind TEXT NOT NULL CHECK(kind IN ('note','task','event','habit','question')),
                    state TEXT NOT NULL CHECK(state IN ('active','waiting','completed','archived')),
                    color TEXT NOT NULL CHECK(color IN ('mint','sun','lilac','coral','sky','graphite')),
                    priority INTEGER NOT NULL CHECK(priority BETWEEN 0 AND 3),
                    tags_json TEXT NOT NULL DEFAULT '[]',
                    due_at TEXT,
                    recurrence TEXT NOT NULL DEFAULT 'none' CHECK(recurrence IN ('none','daily','weekly','monthly')),
                    snooze_until TEXT,
                    pinned INTEGER NOT NULL DEFAULT 0,
                    completed_at TEXT,
                    completed_count INTEGER NOT NULL DEFAULT 0,
                    created_at TEXT NOT NULL,
                    updated_at TEXT NOT NULL,
                    revision INTEGER NOT NULL DEFAULT 1
                );
                CREATE INDEX IF NOT EXISTS idx_stickers_state_due ON stickers(state, due_at);
                CREATE INDEX IF NOT EXISTS idx_stickers_updated ON stickers(updated_at DESC);
                CREATE TABLE IF NOT EXISTS links (
                    source_id TEXT NOT NULL REFERENCES stickers(id) ON DELETE CASCADE,
                    target_id TEXT NOT NULL REFERENCES stickers(id) ON DELETE CASCADE,
                    relation TEXT NOT NULL CHECK(relation IN ('related','depends_on','blocks')),
                    created_at TEXT NOT NULL,
                    PRIMARY KEY(source_id, target_id, relation),
                    CHECK(source_id <> target_id)
                );
                CREATE TABLE IF NOT EXISTS events (
                    id INTEGER PRIMARY KEY AUTOINCREMENT,
                    sticker_id TEXT NOT NULL REFERENCES stickers(id) ON DELETE CASCADE,
                    event_type TEXT NOT NULL,
                    details_json TEXT NOT NULL DEFAULT '{}',
                    created_at TEXT NOT NULL
                );
                CREATE INDEX IF NOT EXISTS idx_events_sticker ON events(sticker_id, id DESC);
                CREATE TABLE IF NOT EXISTS notifications (
                    id INTEGER PRIMARY KEY AUTOINCREMENT,
                    sticker_id TEXT NOT NULL REFERENCES stickers(id) ON DELETE CASCADE,
                    due_at TEXT NOT NULL,
                    title TEXT NOT NULL,
                    body TEXT NOT NULL,
                    created_at TEXT NOT NULL,
                    UNIQUE(sticker_id, due_at)
                );
                INSERT INTO metadata(key, value) VALUES('schema_version', '1')
                    ON CONFLICT(key) DO NOTHING;
                """
            )

    @staticmethod
    def _clean_tags(value: Any) -> list[str]:
        if value is None:
            return []
        if not isinstance(value, list):
            raise ValueError("tags must be an array")
        result: list[str] = []
        for raw in value[:16]:
            if not isinstance(raw, str):
                continue
            tag = " ".join(raw.strip().split())[:32]
            if tag and tag.casefold() not in {item.casefold() for item in result}:
                result.append(tag)
        return result

    @staticmethod
    def _row_to_dict(row: sqlite3.Row) -> dict[str, Any]:
        item = dict(row)
        item["tags"] = json.loads(item.pop("tags_json"))
        item["pinned"] = bool(item["pinned"])
        item["due_status"] = Store.due_status(item)
        return item

    @staticmethod
    def due_status(item: dict[str, Any]) -> str:
        if item.get("state") in {"completed", "archived"}:
            return item["state"]
        due = item.get("snooze_until") or item.get("due_at")
        if not due:
            return "open"
        try:
            due_time = datetime.fromisoformat(due.replace("Z", "+00:00"))
        except (AttributeError, ValueError):
            return "open"
        return "overdue" if due_time <= utc_now() else "scheduled"

    def _event(self, db: sqlite3.Connection, sticker_id: str, event_type: str, details: dict[str, Any] | None = None) -> None:
        db.execute(
            "INSERT INTO events(sticker_id,event_type,details_json,created_at) VALUES(?,?,?,?)",
            (sticker_id, event_type, json.dumps(details or {}, ensure_ascii=False), iso_now()),
        )

    def create(self, payload: dict[str, Any]) -> dict[str, Any]:
        title = payload.get("title")
        if not isinstance(title, str) or not title.strip() or len(title.strip()) > 160:
            raise ValueError("title must contain 1–160 characters")
        body = payload.get("body", "")
        if not isinstance(body, str) or len(body) > 10_000:
            raise ValueError("body must be text with at most 10000 characters")
        kind = payload.get("kind", "note")
        state = payload.get("state", "active")
        color = payload.get("color", "mint")
        recurrence = payload.get("recurrence", "none")
        priority = payload.get("priority", 1)
        pinned = payload.get("pinned", False)
        if kind not in KINDS or state not in STATES or color not in COLORS or recurrence not in RECURRENCES:
            raise ValueError("unknown kind, state, color or recurrence")
        if isinstance(priority, bool) or not isinstance(priority, int) or not 0 <= priority <= 3:
            raise ValueError("priority must be an integer from 0 to 3")
        if not isinstance(pinned, bool):
            raise ValueError("pinned must be a boolean")
        due_at = parse_datetime(payload.get("due_at"), field="due_at")
        tags = self._clean_tags(payload.get("tags", []))
        sticker_id = str(uuid.uuid4())
        now = iso_now()
        with self.session() as db:
            db.execute(
                """INSERT INTO stickers(id,title,body,kind,state,color,priority,tags_json,due_at,recurrence,pinned,created_at,updated_at)
                   VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?)""",
                (sticker_id, title.strip(), body, kind, state, color, priority, json.dumps(tags, ensure_ascii=False), due_at,
                 recurrence, int(pinned), now, now),
            )
            self._event(db, sticker_id, "created", {"kind": kind})
            row = db.execute("SELECT * FROM stickers WHERE id=?", (sticker_id,)).fetchone()
        return self._row_to_dict(row)


    def get(self, sticker_id: str) -> dict[str, Any]:
        with self.session() as db:
            row = db.execute("SELECT * FROM stickers WHERE id=?", (sticker_id,)).fetchone()
            if row is None:
                raise KeyError("sticker not found")
            item = self._row_to_dict(row)
            links = db.execute(
                "SELECT l.relation,l.target_id,s.title,s.state FROM links l JOIN stickers s ON s.id=l.target_id WHERE l.source_id=? ORDER BY s.title",
                (sticker_id,),
            ).fetchall()
            item["links"] = [dict(link) for link in links]
            return item

    def list(self, view: str = "all", query: str = "") -> list[dict[str, Any]]:
        if view not in {"all", "active", "waiting", "archive", "completed"}:
            raise ValueError("unknown view")
        clauses: list[str] = []
        values: list[Any] = []
        if view == "active":
            clauses.append("state='active'")
        elif view == "waiting":
            clauses.append("state='waiting'")
        elif view == "archive":
            clauses.append("state='archived'")
        elif view == "completed":
            clauses.append("state='completed'")
        if query.strip():
            clauses.append("(title LIKE ? ESCAPE '\\' OR body LIKE ? ESCAPE '\\' OR tags_json LIKE ? ESCAPE '\\')")
            escaped = query.strip().replace("\\", "\\\\").replace("%", "\\%").replace("_", "\\_")
            values.extend([f"%{escaped}%"] * 3)
        sql = "SELECT * FROM stickers" + (" WHERE " + " AND ".join(clauses) if clauses else "")
        sql += " ORDER BY pinned DESC, CASE state WHEN 'active' THEN 0 WHEN 'waiting' THEN 1 WHEN 'completed' THEN 2 ELSE 3 END, priority DESC, COALESCE(due_at,'9999'), updated_at DESC"
        with self.session() as db:
            rows = db.execute(sql, values).fetchall()
            return [self._row_to_dict(row) for row in rows]

    def update(self, sticker_id: str, payload: dict[str, Any]) -> dict[str, Any]:
        expected = payload.get("revision")
        if isinstance(expected, bool) or not isinstance(expected, int):
            raise ValueError("revision is required for a safe update")
        allowed = {"title", "body", "kind", "color", "priority", "tags", "due_at", "recurrence", "pinned"}
        changes: dict[str, Any] = {}
        for key in allowed.intersection(payload):
            value = payload[key]
            if key == "title":
                if not isinstance(value, str) or not value.strip() or len(value.strip()) > 160:
                    raise ValueError("title must contain 1–160 characters")
                value = value.strip()
            elif key == "body":
                if not isinstance(value, str) or len(value) > 10_000:
                    raise ValueError("body must be text with at most 10000 characters")
            elif key == "kind" and value not in KINDS:
                raise ValueError("unknown sticker kind")
            elif key == "color" and value not in COLORS:
                raise ValueError("unknown sticker color")
            elif key == "priority":
                if isinstance(value, bool) or not isinstance(value, int) or not 0 <= value <= 3:
                    raise ValueError("priority must be an integer from 0 to 3")
            elif key == "tags":
                key, value = "tags_json", json.dumps(self._clean_tags(value), ensure_ascii=False)
            elif key == "due_at":
                value = parse_datetime(value, field="due_at")
            elif key == "recurrence" and value not in RECURRENCES:
                raise ValueError("unknown recurrence")
            elif key == "pinned":
                if not isinstance(value, bool):
                    raise ValueError("pinned must be a boolean")
                value = int(value)
            changes[key] = value
        if not changes:
            return self.get(sticker_id)
        changes["updated_at"] = iso_now()
        assignments = ",".join(f"{name}=?" for name in changes)
        with self.session() as db:
            cursor = db.execute(
                f"UPDATE stickers SET {assignments}, revision=revision+1 WHERE id=? AND revision=?",
                (*changes.values(), sticker_id, expected),
            )
            if cursor.rowcount == 0:
                exists = db.execute("SELECT 1 FROM stickers WHERE id=?", (sticker_id,)).fetchone()
                if not exists:
                    raise KeyError("sticker not found")
                raise ConflictError("sticker changed elsewhere; reload before saving")
            self._event(db, sticker_id, "edited", {"fields": sorted(changes)})
        return self.get(sticker_id)

    def _dependencies_complete(self, db: sqlite3.Connection, sticker_id: str) -> bool:
        pending = db.execute(
            """SELECT COUNT(*) FROM links l JOIN stickers s ON s.id=l.target_id
               WHERE l.source_id=? AND l.relation='depends_on' AND s.state<>'completed'""",
            (sticker_id,),
        ).fetchone()[0]
        return pending == 0

    def _refresh_waiting(self, db: sqlite3.Connection) -> None:
        rows = db.execute("SELECT id FROM stickers WHERE state='waiting'").fetchall()
        for row in rows:
            if self._dependencies_complete(db, row["id"]):
                db.execute("UPDATE stickers SET state='active',updated_at=?,revision=revision+1 WHERE id=?", (iso_now(), row["id"]))
                self._event(db, row["id"], "dependency_released")

    def transition(self, sticker_id: str, action: str, payload: dict[str, Any] | None = None) -> dict[str, Any]:
        payload = payload or {}
        now = iso_now()
        with self.session() as db:
            row = db.execute("SELECT * FROM stickers WHERE id=?", (sticker_id,)).fetchone()
            if row is None:
                raise KeyError("sticker not found")
            if action == "complete":
                if not self._dependencies_complete(db, sticker_id):
                    raise ConflictError("this sticker is waiting for a linked dependency")
                recurrence = row["recurrence"]
                if recurrence != "none" and row["due_at"]:
                    next_due = advance_recurrence(row["due_at"], recurrence)
                    db.execute(
                        "UPDATE stickers SET state='active',due_at=?,snooze_until=NULL,completed_at=?,completed_count=completed_count+1,updated_at=?,revision=revision+1 WHERE id=?",
                        (next_due, now, now, sticker_id),
                    )
                    event = "cycle_completed"
                    details = {"next_due_at": next_due, "cycle": row["completed_count"] + 1}
                else:
                    db.execute(
                        "UPDATE stickers SET state='completed',completed_at=?,completed_count=completed_count+1,updated_at=?,revision=revision+1 WHERE id=?",
                        (now, now, sticker_id),
                    )
                    event, details = "completed", {"cycle": row["completed_count"] + 1}
                self._event(db, sticker_id, event, details)
                self._refresh_waiting(db)
            elif action == "snooze":
                until = parse_datetime(payload.get("until"), field="until")
                if not until or datetime.fromisoformat(until.replace("Z", "+00:00")) <= utc_now():
                    raise ValueError("snooze time must be in the future")
                db.execute("UPDATE stickers SET due_at=?,snooze_until=?,updated_at=?,revision=revision+1 WHERE id=?", (until, until, now, sticker_id))
                self._event(db, sticker_id, "snoozed", {"until": until})
            elif action == "wait":
                db.execute("UPDATE stickers SET state='waiting',updated_at=?,revision=revision+1 WHERE id=?", (now, sticker_id))
                self._event(db, sticker_id, "waiting")
            elif action == "revive":
                db.execute("UPDATE stickers SET state='active',snooze_until=NULL,completed_at=NULL,updated_at=?,revision=revision+1 WHERE id=?", (now, sticker_id))
                self._event(db, sticker_id, "revived")
            elif action == "archive":
                db.execute("UPDATE stickers SET state='archived',updated_at=?,revision=revision+1 WHERE id=?", (now, sticker_id))
                self._event(db, sticker_id, "archived")
            else:
                raise ValueError("unknown transition")
        return self.get(sticker_id)

