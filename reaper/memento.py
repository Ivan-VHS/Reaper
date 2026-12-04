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

    def _would_cycle(self, db: sqlite3.Connection, source_id: str, target_id: str) -> bool:
        # A depends_on edge source -> target means source waits for target.
        # A cycle makes the release condition impossible, so reject it.
        graph: dict[str, list[str]] = {}
        for row in db.execute("SELECT source_id,target_id FROM links WHERE relation='depends_on'"):
            graph.setdefault(row["source_id"], []).append(row["target_id"])
        stack = [target_id]
        visited: set[str] = set()
        while stack:
            node = stack.pop()
            if node == source_id:
                return True
            if node not in visited:
                visited.add(node)
                stack.extend(graph.get(node, []))
        return False

    def add_link(self, source_id: str, payload: dict[str, Any]) -> dict[str, Any]:
        target_id = payload.get("target_id")
        relation = payload.get("relation", "related")
        if not isinstance(target_id, str) or relation not in RELATIONS or source_id == target_id:
            raise ValueError("valid target_id and relation are required")
        with self.session() as db:
            for sticker_id in (source_id, target_id):
                if not db.execute("SELECT 1 FROM stickers WHERE id=?", (sticker_id,)).fetchone():
                    raise KeyError("sticker not found")
            if relation == "depends_on" and self._would_cycle(db, source_id, target_id):
                raise ConflictError("dependency would create a cycle")
            db.execute("INSERT OR IGNORE INTO links(source_id,target_id,relation,created_at) VALUES(?,?,?,?)", (source_id, target_id, relation, iso_now()))
            if relation == "depends_on" and not self._dependencies_complete(db, source_id):
                db.execute("UPDATE stickers SET state='waiting',updated_at=?,revision=revision+1 WHERE id=? AND state='active'", (iso_now(), source_id))
            self._event(db, source_id, "linked", {"target_id": target_id, "relation": relation})
        return self.get(source_id)

    def events(self, sticker_id: str) -> list[dict[str, Any]]:
        with self.session() as db:
            if not db.execute("SELECT 1 FROM stickers WHERE id=?", (sticker_id,)).fetchone():
                raise KeyError("sticker not found")
            rows = db.execute("SELECT id,event_type,details_json,created_at FROM events WHERE sticker_id=? ORDER BY id DESC LIMIT 100", (sticker_id,)).fetchall()
            return [{"id": r["id"], "type": r["event_type"], "details": json.loads(r["details_json"]), "created_at": r["created_at"]} for r in rows]

    def dispatch_due(self) -> int:
        now = iso_now()
        with self.session() as db:
            rows = db.execute(
                """SELECT s.id,s.title,s.body,s.due_at FROM stickers s
                   WHERE s.state IN ('active','waiting') AND s.due_at IS NOT NULL AND s.due_at<=?
                     AND (s.snooze_until IS NULL OR s.snooze_until<=?)""",
                (now, now),
            ).fetchall()
            inserted = 0
            for row in rows:
                if not self._dependencies_complete(db, row["id"]):
                    continue
                cursor = db.execute(
                    "INSERT OR IGNORE INTO notifications(sticker_id,due_at,title,body,created_at) VALUES(?,?,?,?,?)",
                    (row["id"], row["due_at"], row["title"], row["body"][:220], now),
                )
                inserted += cursor.rowcount
            return inserted

    def notifications(self, after: int = 0) -> list[dict[str, Any]]:
        self.dispatch_due()
        with self.session() as db:
            rows = db.execute("SELECT id,sticker_id,due_at,title,body,created_at FROM notifications WHERE id>? ORDER BY id LIMIT 50", (max(0, after),)).fetchall()
            return [dict(row) for row in rows]

    def summary(self) -> dict[str, int]:
        with self.session() as db:
            row = db.execute(
                "SELECT SUM(state='active') active,SUM(state='waiting') waiting,SUM(state='completed') completed,SUM(state='archived') archived FROM stickers"
            ).fetchone()
            due = db.execute("SELECT COUNT(*) FROM stickers WHERE state='active' AND due_at IS NOT NULL AND due_at<=?", (iso_now(),)).fetchone()[0]
            return {key: int(row[key] or 0) for key in ("active", "waiting", "completed", "archived")} | {"due": int(due)}

    def seed_demo(self) -> None:
        with self.session() as db:
            exists = db.execute("SELECT COUNT(*) FROM stickers").fetchone()[0]
        if exists:
            return
        now = utc_now()
        self.create({
            "title": "Превратить мысль в маршрут",
            "body": "MEMENTO не хранит заметку в плоском списке — она меняет состояние, когда меняется контекст. Следующий шаг: связать карточку с проектом.",
            "kind": "note", "color": "mint", "priority": 3, "tags": ["идея", "система"], "pinned": True,
        })
        self.create({
            "title": "Проверить первую гипотезу",
            "body": "Короткая задача с точкой возврата. Закрой цикл — и история останется внутри стикера.",
            "kind": "task", "color": "sun", "priority": 2, "tags": ["фокус", "сегодня"],
            "due_at": (now + timedelta(hours=2)).isoformat().replace("+00:00", "Z"),
        })
        self.create({
            "title": "Ждём внешний сигнал",
            "body": "Карточка не исчезает и не теряется. Она ждёт, пока зависимость будет завершена.",
            "kind": "event", "color": "lilac", "priority": 1, "tags": ["ожидание", "связи"], "state": "waiting",
            "due_at": (now + timedelta(days=1)).isoformat().replace("+00:00", "Z"),
        })
        self.create({
            "title": "Вернуться к вопросу",
            "body": "Вопрос не обязан становиться задачей прямо сейчас. Задай ему дату следующего осмысленного возвращения.",
            "kind": "question", "color": "coral", "priority": 1, "tags": ["рефлексия"],
            "due_at": (now + timedelta(days=2)).isoformat().replace("+00:00", "Z"),
        })


class MementoHandler(BaseHTTPRequestHandler):
    server_version = "MEMENTO/1.0"
    store: Store
    access_token: str | None

    def log_message(self, fmt: str, *args: Any) -> None:
        sys.stderr.write("MEMENTO · " + (fmt % args) + "\n")

    def _authorized(self) -> bool:
        token = self.access_token
        if not token:
            return True
        supplied = self.headers.get("Authorization", "")
        return hmac.compare_digest(supplied, "Bearer " + token)

    def _send(self, status: int, body: bytes, content_type: str, *, extra: dict[str, str] | None = None) -> None:
        self.send_response(status)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store" if content_type == "application/json; charset=utf-8" else "no-cache")
        self.send_header("X-Content-Type-Options", "nosniff")
        self.send_header("Referrer-Policy", "no-referrer")
        self.send_header("X-Frame-Options", "DENY")
        self.send_header("Content-Security-Policy", "default-src 'self'; script-src 'self' 'unsafe-inline'; style-src 'self' 'unsafe-inline'; img-src 'self' data:; connect-src 'self'; base-uri 'none'; frame-ancestors 'none'")
        if extra:
            for name, value in extra.items():
                self.send_header(name, value)
        self.end_headers()
        self.wfile.write(body)

    def _json(self, status: int, value: Any) -> None:
        body = json.dumps(value, ensure_ascii=False, separators=(',', ':')).encode('utf-8')
        self._send(status, body, 'application/json; charset=utf-8')

    def _read_json(self) -> dict[str, Any]:
        try:
            length = int(self.headers.get('Content-Length', '0'))
        except ValueError as exc:
            raise ValueError('invalid content length') from exc
        if length < 0 or length > MAX_BODY_BYTES:
            raise ValueError('request body is too large')
        raw = self.rfile.read(length)
        try:
            value = json.loads(raw.decode('utf-8'))
        except (UnicodeDecodeError, json.JSONDecodeError) as exc:
            raise ValueError('request body must be valid UTF-8 JSON') from exc
        if not isinstance(value, dict):
            raise ValueError('JSON request must be an object')
        return value

    def _api_guard(self) -> bool:
        if self._authorized():
            return True
        self._json(401, {'error': 'access_code_required', 'message': 'Введите код доступа устройства.'})
        return False

    def do_GET(self) -> None:  # noqa: N802 - stdlib handler API
        parsed = urlsplit(self.path)
        path = parsed.path
        if path == "/":
            self._send(200, APP_HTML.encode("utf-8"), "text/html; charset=utf-8")
            return
        if path == "/app.webmanifest":
            self._send(200, json.dumps(MANIFEST, ensure_ascii=False).encode(), "application/manifest+json; charset=utf-8")
            return
        if path == "/sw.js":
            self._send(200, SERVICE_WORKER.encode(), "application/javascript; charset=utf-8", extra={"Service-Worker-Allowed": "/"})
            return
        if path == "/icon.svg":
            self._send(200, ICON_SVG.encode(), "image/svg+xml; charset=utf-8")
            return
        if path.startswith("/api/") and not self._api_guard():
            return
        try:
            if path == "/api/health":
                self._json(200, {"ok": True, "name": APP_NAME, "version": VERSION, "release": RELEASE_CODE, "build": BUILD_CODE, "summary": self.store.summary()})
            elif path == "/api/stickers":
                query = parse_qs(parsed.query)
                self._json(200, {"items": self.store.list(query.get("view", ["all"])[0], query.get("q", [""])[0]), "summary": self.store.summary()})
            elif path == "/api/notifications":
                query = parse_qs(parsed.query)
                self._json(200, {"items": self.store.notifications(int(query.get("after", ["0"])[0]))})
            elif path.startswith("/api/stickers/") and path.endswith("/events"):
                sticker_id = unquote(path[len("/api/stickers/"):-len("/events")].strip("/"))
                self._json(200, {"items": self.store.events(sticker_id)})
            elif path.startswith("/api/stickers/"):
                sticker_id = unquote(path[len("/api/stickers/"):])
                self._json(200, self.store.get(sticker_id))
            else:
                self._json(404, {"error": "not_found"})
        except KeyError as exc:
            self._json(404, {"error": "not_found", "message": str(exc)})
        except (ValueError, TypeError) as exc:
            self._json(400, {"error": "invalid_request", "message": str(exc)})

    def do_POST(self) -> None:  # noqa: N802
        path = urlsplit(self.path).path
        if path.startswith("/api/") and not self._api_guard():
            return
        try:
            payload = self._read_json()
            if path == "/api/stickers":
                self._json(201, self.store.create(payload))
            elif path.startswith("/api/stickers/") and path.endswith("/transition"):
                sticker_id = unquote(path[len("/api/stickers/"):-len("/transition")].strip("/"))
                action = payload.get("action")
                self._json(200, self.store.transition(sticker_id, action, payload))
            elif path.startswith("/api/stickers/") and path.endswith("/links"):
                sticker_id = unquote(path[len("/api/stickers/"):-len("/links")].strip("/") )
                self._json(201, self.store.add_link(sticker_id, payload))
            else:
                self._json(404, {"error": "not_found"})
        except KeyError as exc:
            self._json(404, {"error": "not_found", "message": str(exc)})
        except ConflictError as exc:
            self._json(409, {"error": "conflict", "message": str(exc)})
        except (ValueError, TypeError) as exc:
            self._json(400, {"error": "invalid_request", "message": str(exc)})

    def do_PATCH(self) -> None:  # noqa: N802
        path = urlsplit(self.path).path
        if not path.startswith("/api/") or not self._api_guard():
            return
        try:
            payload = self._read_json()
            if path.startswith("/api/stickers/"):
                sticker_id = unquote(path[len("/api/stickers/"):])
                self._json(200, self.store.update(sticker_id, payload))
            else:
                self._json(404, {"error": "not_found"})
        except KeyError as exc:
            self._json(404, {"error": "not_found", "message": str(exc)})
        except ConflictError as exc:
            self._json(409, {"error": "conflict", "message": str(exc)})
        except (ValueError, TypeError) as exc:
            self._json(400, {"error": "invalid_request", "message": str(exc)})


class MementoHTTPServer(ThreadingHTTPServer):
    daemon_threads = True
    allow_reuse_address = True

    def __init__(self, address: tuple[str, int], store: Store, access_token: str | None):
        handler = type("BoundMementoHandler", (MementoHandler,), {"store": store, "access_token": access_token})
        super().__init__(address, handler)


def is_loopback(host: str) -> bool:
    if host.lower() == "localhost":
        return True
    try:
        return ipaddress.ip_address(host).is_loopback
    except ValueError:
        return False


def validate_bind_policy(host: str, access_token: str | None, certfile: str | None, keyfile: str | None) -> None:
    if bool(certfile) != bool(keyfile):
        raise ValueError("TLS requires both --tls-certfile and --tls-keyfile")
    if not is_loopback(host):
        if not access_token or len(access_token) < 24:
            raise ValueError("non-loopback binding requires --access-token with at least 24 characters")
        if not certfile or not keyfile:
            raise ValueError("non-loopback binding requires HTTPS via --tls-certfile and --tls-keyfile")

def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="reaper-memento", description="Run the MEMENTO living-sticker workspace.")
    parser.add_argument("--host", default="127.0.0.1", help="bind address (loopback by default)")
    parser.add_argument("--port", type=int, default=8765, help="HTTP port; use 0 for an available port")
    parser.add_argument("--db", type=Path, default=Path.home() / ".reaper" / "memento.sqlite3", help="SQLite database path")
    parser.add_argument("--access-token", help="required bearer token when binding to a non-loopback address")
    parser.add_argument("--tls-certfile", help="PEM certificate chain for HTTPS (required on non-loopback binds)")
    parser.add_argument("--tls-keyfile", help="PEM private key for HTTPS (required on non-loopback binds)")
    parser.add_argument("--no-open", action="store_true", help="do not open the browser automatically")
    parser.add_argument("--demo-seed", action="store_true", help="add example stickers when the database is empty")
    parser.add_argument("--version", action="version", version=f"MEMENTO {VERSION} · {RELEASE_CODE} · {BUILD_CODE}")
    return parser


def main(argv: list[str] | None = None) -> int:
    args = build_parser().parse_args(argv)
    if not 0 <= args.port <= 65535:
        raise SystemExit("--port must be between 0 and 65535")
    token = args.access_token
    try:
        validate_bind_policy(args.host, token, args.tls_certfile, args.tls_keyfile)
    except ValueError as exc:
        raise SystemExit(str(exc)) from exc
    store = Store(args.db)
    if args.demo_seed:
        store.seed_demo()
    server = MementoHTTPServer((args.host, args.port), store, token)
    scheme = "http"
    if args.tls_certfile and args.tls_keyfile:
        try:
            tls_context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
            tls_context.minimum_version = ssl.TLSVersion.TLSv1_2
            tls_context.load_cert_chain(args.tls_certfile, args.tls_keyfile)
            server.socket = tls_context.wrap_socket(server.socket, server_side=True)
            scheme = "https"
        except (OSError, ssl.SSLError) as exc:
            server.server_close()
            raise SystemExit(f"could not enable HTTPS: {exc}") from exc
    host, port = server.server_address[:2]
    display_host = "127.0.0.1" if host in {"0.0.0.0", "::"} else host
    url = f"{scheme}://{display_host}:{port}/"
    print(f"{APP_NAME} {VERSION} · {RELEASE_CODE} · {BUILD_CODE}", flush=True)
    print(f"Workspace: {store.path}", flush=True)
    print(f"Open: {url}", flush=True)
    if token:
        print("Remote access is protected by the configured bearer code.", flush=True)
        if host in {"0.0.0.0", "::"}:
            print("On another device, open the host machine's LAN address and enter the access code in the app.", flush=True)
    print("SQLite journal: WAL · synchronous=FULL · local-first storage", flush=True)
    if not args.no_open and is_loopback(args.host):
        webbrowser.open(url)
    try:
        server.serve_forever(poll_interval=0.25)
    except KeyboardInterrupt:
        print("\nMEMENTO stopped.", flush=True)
    finally:
        server.server_close()
    return 0


MANIFEST = {
    "id": "/", "name": "MEMENTO — Living Stickers", "short_name": "MEMENTO",
    "description": "Local-first evolving notes with timelines, relationships and reminders.",
    "start_url": "/", "scope": "/", "display": "standalone", "orientation": "any",
    "background_color": "#f4f3ef", "theme_color": "#f4f3ef", "lang": "ru",
    "icons": [{"src": "/icon.svg", "sizes": "any", "type": "image/svg+xml", "purpose": "any maskable"}],
}

ICON_SVG = """<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 128 128'><rect width='128' height='128' rx='34' fill='#17211f'/><path d='M35 31h58v14H49v13h39v14H49v25H35z' fill='#d9f27a'/><circle cx='91' cy='91' r='9' fill='#a8c8b8'/></svg>"""

SERVICE_WORKER = r"""const CACHE = 'memento-shell-v1.0.0';
const SHELL = ['/', '/app.webmanifest', '/icon.svg'];
self.addEventListener('install', event => event.waitUntil(caches.open(CACHE).then(cache => cache.addAll(SHELL))));
self.addEventListener('activate', event => event.waitUntil(caches.keys().then(keys => Promise.all(keys.filter(key => key !== CACHE).map(key => caches.delete(key))))));
self.addEventListener('fetch', event => {
  const url = new URL(event.request.url);
  if (url.origin !== self.location.origin || url.pathname.startsWith('/api/')) return;
  event.respondWith(caches.match(event.request).then(cached => cached || fetch(event.request).then(response => {
    if (event.request.method === 'GET' && response.ok) { const copy = response.clone(); caches.open(CACHE).then(cache => cache.put(event.request, copy)); }
    return response;
  })));
});
"""

APP_HTML = r'''<!doctype html>
<html lang="ru" data-theme="light">
<head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#f4f3ef"><meta name="description" content="MEMENTO — живые стикеры, которые возвращаются в нужный момент.">
<link rel="manifest" href="/app.webmanifest"><link rel="icon" href="/icon.svg" type="image/svg+xml">
<title>MEMENTO — живые стикеры</title>
<style>
:root{color-scheme:light;--bg:#f4f3ef;--surface:#fffefa;--ink:#17211f;--muted:#7b8580;--line:#e7e7df;--soft:#eceee8;--accent:#b6d66b;--accent-ink:#26341d;--shadow:0 18px 50px rgba(32,44,38,.07);--mint:#e2eee4;--sun:#f7edcb;--lilac:#eee7f7;--coral:#f8e5dc;--sky:#e1edf2;--graphite:#e6e8e5}
html[data-theme="dark"]{color-scheme:dark;--bg:#141a18;--surface:#1d2622;--ink:#eef2ed;--muted:#a1aca5;--line:#303b35;--soft:#28332d;--accent:#c5e77a;--accent-ink:#1e2a19;--shadow:0 18px 50px rgba(0,0,0,.2);--mint:#293d33;--sun:#413a25;--lilac:#383044;--coral:#422f2a;--sky:#263b43;--graphite:#303834}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--ink);font-family:Inter,ui-sans-serif,system-ui,-apple-system,"Segoe UI",sans-serif;letter-spacing:-.02em}button,input,textarea,select{font:inherit}button{cursor:pointer}button:focus-visible,input:focus-visible,textarea:focus-visible,select:focus-visible{outline:3px solid #9dbd5e;outline-offset:2px}.app{min-height:100vh}.topbar{height:76px;display:flex;align-items:center;justify-content:space-between;padding:0 42px;border-bottom:1px solid var(--line);background:var(--surface)}.brand{display:flex;align-items:center;gap:12px}.brand-mark{width:38px;height:38px;border-radius:12px;background:#17211f;color:#d9f27a;display:grid;place-items:center;font-size:21px;font-weight:850}.brand-name{font-size:15px;font-weight:850;letter-spacing:.16em}.brand-sub{font-size:10px;color:var(--muted);letter-spacing:.14em;margin-top:3px}.top-actions{display:flex;align-items:center;gap:10px}.icon-button,.quiet-button{border:1px solid var(--line);color:var(--ink);background:var(--surface);border-radius:12px;padding:10px 13px;font-size:13px}.primary-button{border:0;border-radius:13px;padding:12px 18px;background:var(--accent);color:var(--accent-ink);font-weight:800;box-shadow:0 6px 18px rgba(157,189,94,.2)}.layout{max-width:1500px;margin:0 auto;padding:32px 42px 60px;display:grid;grid-template-columns:220px minmax(0,1fr);gap:34px}.sidebar{padding-top:6px}.section-label{font-size:10px;font-weight:800;letter-spacing:.17em;color:var(--muted);text-transform:uppercase;margin:20px 0 11px 12px}.nav{display:grid;gap:5px}.nav-button{display:flex;align-items:center;justify-content:space-between;width:100%;border:0;background:transparent;color:var(--muted);text-align:left;border-radius:12px;padding:12px 13px;font-size:13px}.nav-button.active{background:var(--soft);color:var(--ink);font-weight:800}.nav-left{display:flex;gap:11px;align-items:center}.nav-symbol{font-size:15px;width:18px;text-align:center}.nav-count{font-size:11px;color:var(--muted)}.side-note{margin:30px 5px 0;padding:16px;border-radius:16px;background:var(--soft);font-size:12px;line-height:1.6;color:var(--muted)}.side-note strong{display:block;color:var(--ink);font-size:12px;margin-bottom:5px}.main{min-width:0}.eyebrow{font-size:10px;letter-spacing:.2em;font-weight:800;text-transform:uppercase;color:var(--muted)}.page-head{display:flex;align-items:flex-end;justify-content:space-between;gap:20px;margin:6px 0 24px}.page-head h1{font-size:34px;letter-spacing:-.055em;margin:8px 0 5px;font-weight:760}.page-head p{margin:0;color:var(--muted);font-size:13px}.head-meta{display:flex;gap:8px;align-items:center;padding-bottom:4px}.meta-chip{font-size:11px;color:var(--muted);padding:8px 11px;border:1px solid var(--line);border-radius:999px}.content-layout{display:grid;grid-template-columns:minmax(0,1fr) 250px;gap:22px;align-items:start}.content-main{min-width:0}.tools-row{display:flex;gap:10px;align-items:center;margin-bottom:17px}.search{flex:1;position:relative}.search input{width:100%;border:1px solid var(--line);background:var(--surface);border-radius:12px;padding:12px 14px 12px 39px;color:var(--ink);font-size:13px}.search:before{content:'⌕';position:absolute;left:14px;top:7px;font-size:22px;color:var(--muted)}.sort-select{border:1px solid var(--line);background:var(--surface);color:var(--ink);border-radius:12px;padding:12px;font-size:12px}.grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:14px}.sticker{position:relative;min-height:225px;border:1px solid transparent;border-radius:19px;padding:19px 19px 16px;display:flex;flex-direction:column;transition:transform .18s ease,box-shadow .18s ease}.sticker:hover{transform:translateY(-3px);box-shadow:var(--shadow)}.tone-mint{background:var(--mint)}.tone-sun{background:var(--sun)}.tone-lilac{background:var(--lilac)}.tone-coral{background:var(--coral)}.tone-sky{background:var(--sky)}.tone-graphite{background:var(--graphite)}.sticker-top{display:flex;align-items:center;justify-content:space-between;gap:8px}.kind{font-size:9px;text-transform:uppercase;letter-spacing:.14em;font-weight:850;color:var(--muted)}.top-right{display:flex;align-items:center;gap:7px}.pin{font-size:13px;color:var(--muted)}.priority{display:flex;gap:3px}.priority i{height:4px;width:11px;border-radius:2px;background:rgba(60,72,62,.18)}.priority i.on{background:#687e49}.sticker h3{font-size:18px;line-height:1.22;letter-spacing:-.04em;margin:17px 0 8px;font-weight:760}.sticker-body{font-size:12px;line-height:1.65;color:color-mix(in srgb,var(--ink) 72%,transparent);margin:0;display:-webkit-box;-webkit-line-clamp:3;-webkit-box-orient:vertical;overflow:hidden}.tags{display:flex;gap:6px;flex-wrap:wrap;margin-top:13px}.tag{border-radius:999px;padding:5px 8px;background:rgba(255,255,255,.38);font-size:10px;color:color-mix(in srgb,var(--ink) 74%,transparent)}html[data-theme="dark"] .tag{background:rgba(255,255,255,.08)}.sticker-footer{margin-top:auto;padding-top:18px;display:flex;align-items:center;justify-content:space-between;gap:10px}.due{font-size:10px;font-weight:750;color:color-mix(in srgb,var(--ink) 72%,transparent);display:flex;align-items:center;gap:6px}.due.overdue{color:#a34c37}.due-dot{width:6px;height:6px;border-radius:99px;background:#748f54}.due.overdue .due-dot{background:#c76a4c}.card-actions{display:flex;gap:5px}.mini-action{border:1px solid rgba(45,60,48,.12);background:rgba(255,255,255,.32);color:var(--ink);font-size:10px;border-radius:8px;padding:6px 8px}.mini-action:hover{background:rgba(255,255,255,.65)}.sticker.completed{opacity:.65}.sticker.completed h3{text-decoration:line-through;text-decoration-thickness:1px}.empty{grid-column:1/-1;padding:48px 20px;text-align:center;border:1px dashed var(--line);border-radius:18px;background:var(--surface)}.empty-mark{font-size:34px}.empty h3{margin:10px 0 5px;font-size:17px}.empty p{margin:0 0 18px;color:var(--muted);font-size:12px}.rail{display:grid;gap:13px}.rail-card{padding:17px;border:1px solid var(--line);background:var(--surface);border-radius:17px}.rail-head{display:flex;justify-content:space-between;align-items:center;font-size:12px;font-weight:800}.rail-kicker{font-size:9px;letter-spacing:.15em;color:var(--muted);text-transform:uppercase;font-weight:800}.pulse-number{font-size:30px;font-weight:800;letter-spacing:-.06em;margin:16px 0 3px}.pulse-caption{font-size:11px;color:var(--muted)}.pulse-bar{height:7px;background:var(--soft);border-radius:99px;overflow:hidden;margin-top:14px}.pulse-bar span{display:block;height:100%;width:0;background:#a8c96a;border-radius:99px}.timeline{display:grid;gap:14px;margin-top:18px}.timeline-row{display:grid;grid-template-columns:36px 1fr;gap:9px;align-items:start}.timeline-time{font-size:10px;color:var(--muted);padding-top:2px}.timeline-text{font-size:11px;line-height:1.4}.timeline-text strong{display:block;font-size:11px;margin-bottom:2px}.rail-tip{font-size:11px;line-height:1.6;color:var(--muted)}.rail-tip strong{color:var(--ink)}.footer{max-width:1500px;margin:0 auto;padding:0 42px 22px;display:flex;justify-content:space-between;gap:12px;color:var(--muted);font-size:9px;letter-spacing:.08em}.footer a{color:inherit;text-decoration:none}.modal-backdrop{position:fixed;inset:0;background:rgba(13,20,17,.42);backdrop-filter:blur(6px);display:none;align-items:center;justify-content:center;padding:20px;z-index:10}.modal-backdrop.open{display:flex}.modal{width:min(580px,100%);max-height:min(90vh,850px);overflow:auto;background:var(--surface);border-radius:22px;padding:25px;box-shadow:0 30px 100px rgba(0,0,0,.25)}.modal-head{display:flex;justify-content:space-between;align-items:center;margin-bottom:19px}.modal-head h2{margin:0;font-size:21px;letter-spacing:-.04em}.close{border:0;background:var(--soft);color:var(--ink);border-radius:10px;width:34px;height:34px;font-size:18px}.field{display:grid;gap:7px;margin:13px 0}.field label{font-size:10px;text-transform:uppercase;letter-spacing:.13em;font-weight:800;color:var(--muted)}.field input,.field textarea,.field select{width:100%;border:1px solid var(--line);background:var(--bg);color:var(--ink);border-radius:11px;padding:11px 12px;font-size:13px}.field textarea{min-height:105px;resize:vertical;line-height:1.5}.form-grid{display:grid;grid-template-columns:1fr 1fr;gap:0 12px}.modal-actions{display:flex;justify-content:space-between;align-items:center;gap:10px;margin-top:22px}.small-muted{font-size:10px;color:var(--muted)}.toast{position:fixed;bottom:25px;left:50%;transform:translate(-50%,20px);background:var(--ink);color:var(--surface);border-radius:12px;padding:11px 16px;font-size:12px;opacity:0;pointer-events:none;transition:.2s;z-index:20}.toast.show{opacity:1;transform:translate(-50%,0)}.access-gate{display:none;position:fixed;inset:0;z-index:30;background:var(--bg);align-items:center;justify-content:center;padding:24px}.access-gate.open{display:flex}.access-card{width:min(390px,100%);padding:26px;border-radius:20px;background:var(--surface);border:1px solid var(--line)}.access-card h2{margin:0 0 8px}.access-card p{font-size:12px;line-height:1.6;color:var(--muted)}.access-card input{width:100%;padding:12px;border:1px solid var(--line);border-radius:10px;background:var(--bg);color:var(--ink);margin:12px 0}
@media(min-width:1200px){.grid{grid-template-columns:repeat(2,minmax(0,1fr))}.sticker{min-height:236px}}
@media(max-width:1050px){.layout{grid-template-columns:185px minmax(0,1fr);gap:22px;padding-left:26px;padding-right:26px}.content-layout{grid-template-columns:minmax(0,1fr)}.rail{grid-template-columns:1fr 1fr}.rail-card:last-child{grid-column:1/-1}.topbar{padding:0 26px}.footer{padding-left:26px;padding-right:26px}}
@media(max-width:720px){.topbar{height:65px;padding:0 17px}.brand-mark{width:34px;height:34px}.brand-sub{display:none}.top-actions .quiet-button{display:none}.primary-button{padding:10px 13px}.layout{display:block;padding:24px 16px 40px}.sidebar{padding:0;margin-bottom:22px}.section-label,.side-note{display:none}.nav{display:flex;overflow:auto;gap:5px;padding-bottom:2px}.nav-button{width:auto;white-space:nowrap;padding:10px 12px;gap:13px}.nav-symbol{display:none}.page-head{align-items:flex-start;margin:2px 0 19px}.page-head h1{font-size:29px}.head-meta{display:none}.tools-row{gap:7px}.sort-select{max-width:116px;padding:11px 8px}.grid{grid-template-columns:1fr;gap:11px}.sticker{min-height:205px;padding:17px}.sticker h3{margin-top:14px}.rail{grid-template-columns:1fr 1fr}.rail-card:last-child{grid-column:1/-1}.footer{padding:0 16px 18px;flex-direction:column}.modal{padding:20px}.form-grid{grid-template-columns:1fr 1fr}}
@media(max-width:380px){.rail{grid-template-columns:1fr}.rail-card:last-child{grid-column:auto}.form-grid{grid-template-columns:1fr}.page-head h1{font-size:26px}}
</style>
</head>
<body>
<div class="app">
<header class="topbar"><div class="brand"><div class="brand-mark">M</div><div><div class="brand-name">MEMENTO</div><div class="brand-sub">LIVING STICKERS · PERSONAL SIGNAL SYSTEM</div></div></div><div class="top-actions"><button class="quiet-button" id="notifyButton" type="button">◉ Уведомления</button><button class="icon-button" id="themeButton" type="button" aria-label="Переключить тему">◐</button><button class="primary-button" id="newButton" type="button">＋ Новый стикер</button></div></header>
<div class="layout">
<aside class="sidebar"><div class="section-label">Пространство</div><nav class="nav" id="navigation"><button class="nav-button active" data-view="all"><span class="nav-left"><span class="nav-symbol">▦</span>Все стикеры</span><span class="nav-count" id="countAll">0</span></button><button class="nav-button" data-view="active"><span class="nav-left"><span class="nav-symbol">◉</span>В фокусе</span><span class="nav-count" id="countActive">0</span></button><button class="nav-button" data-view="waiting"><span class="nav-left"><span class="nav-symbol">◷</span>Ожидают</span><span class="nav-count" id="countWaiting">0</span></button><button class="nav-button" data-view="completed"><span class="nav-left"><span class="nav-symbol">✓</span>Завершённые</span><span class="nav-count" id="countCompleted">0</span></button><button class="nav-button" data-view="archive"><span class="nav-left"><span class="nav-symbol">⌑</span>Архив</span><span class="nav-count" id="countArchive">0</span></button></nav><div class="side-note"><strong>Не теряй мысль. Меняй её состояние.</strong>Стикер может ждать, напоминать, связываться с другими и возвращаться в нужный момент.</div></aside>
<main class="main"><div class="page-head"><div><div class="eyebrow" id="dateLabel">ТВОЁ ВРЕМЯ · ТВОЙ КОНТЕКСТ</div><h1 id="viewTitle">Твоё пространство</h1><p id="viewSubtitle">Не список дел. Живая карта внимания.</p></div><div class="head-meta"><span class="meta-chip" id="totalMeta">0 объектов</span><span class="meta-chip">LOCAL-FIRST</span></div></div>
<div class="content-layout"><section class="content-main"><div class="tools-row"><div class="search"><input id="searchInput" type="search" placeholder="Найти мысль, тег или контекст…" aria-label="Поиск стикеров"></div><select class="sort-select" id="sortSelect" aria-label="Сортировка"><option value="smart">По импульсу</option><option value="due">По времени</option><option value="new">Сначала новые</option></select></div><div class="grid" id="stickerGrid"><div class="empty"><div class="empty-mark">✳</div><h3>Загрузка пространства</h3><p>Подключаем локальную память…</p></div></div></section>
<aside class="rail"><div class="rail-card"><div class="rail-head"><span>Пульс внимания</span><span class="rail-kicker">LIVE</span></div><div class="pulse-number" id="pulseNumber">0</div><div class="pulse-caption">активных объектов сейчас</div><div class="pulse-bar"><span id="pulseBar"></span></div><div class="pulse-caption" style="margin-top:8px" id="pulseCaption">пространство готово к первой мысли</div></div><div class="rail-card"><div class="rail-head"><span>Ближайший сигнал</span><span class="rail-kicker">NEXT</span></div><div class="timeline" id="nextSignal"><div class="small-muted">Пока тихо — новые сигналы появятся здесь.</div></div></div><div class="rail-card"><div class="rail-head"><span>Принцип MEMENTO</span><span class="rail-kicker">01 / 03</span></div><p class="rail-tip"><strong>Память должна действовать.</strong><br>Каждый стикер хранит не только текст, но и состояние, историю, срок и связи. Архив — это не кладбище идей, а возможность вернуться к ним.</p></div></aside></div>
</main></div>
<footer class="footer"><span>MEMENTO · REAPER PRODUCT MODULE · SQLITE / WAL</span><span id="buildInfo">MNT-REL-1.0.0 · MNT-BLD-20261205.01</span></footer>
</div>
pan><span id="buildInfo">MNT-REL-1.0.0 · MNT-BLD-20261205.01</span></footer>
</div>
<div class="modal-backdrop" id="editorBackdrop" role="dialog" aria-modal="true" aria-labelledby="editorTitle"><div class="modal"><div class="modal-head"><h2 id="editorTitle">Новый стикер</h2><button class="close" id="closeEditor" type="button" aria-label="Закрыть">×</button></div><form id="stickerForm"><input type="hidden" id="stickerId"><input type="hidden" id="stickerRevision"><div class="field"><label for="stickerTitle">Заголовок</label><input id="stickerTitle" required maxlength="160" placeholder="Что важно не потерять?" autocomplete="off"></div><div class="field"><label for="stickerBody">Содержание / контекст</label><textarea id="stickerBody" maxlength="10000" placeholder="Добавь детали, мысль или следующий шаг…"></textarea></div><div class="form-grid"><div class="field"><label for="stickerKind">Тип стикера</label><select id="stickerKind"><option value="note">Мысль</option><option value="task">Действие</option><option value="event">Событие</option><option value="habit">Ритм</option><option value="question">Вопрос</option></select></div><div class="field"><label for="stickerColor">Цветовой сигнал</label><select id="stickerColor"><option value="mint">Мята</option><option value="sun">Тёплый</option><option value="lilac">Лаванда</option><option value="coral">Коралловый</option><option value="sky">Небо</option><option value="graphite">Графит</option></select></div><div class="field"><label for="stickerDue">Вернуть в момент</label><input id="stickerDue" type="datetime-local"></div><div class="field"><label for="stickerRepeat">Повторение</label><select id="stickerRepeat"><option value="none">Не повторять</option><option value="daily">Каждый день</option><option value="weekly">Каждую неделю</option><option value="monthly">Каждый месяц</option></select></div><div class="field"><label for="stickerPriority">Важность</label><select id="stickerPriority"><option value="0">Низкая</option><option value="1" selected>Обычная</option><option value="2">Высокая</option><option value="3">Критичная</option></select></div><div class="field"><label for="stickerTags">Теги через запятую</label><input id="stickerTags" maxlength="300" placeholder="проект, идея, дом"></div><div class="field"><label for="stickerLinkTarget">Связать с другим стикером</label><select id="stickerLinkTarget"><option value="">Без связи</option></select></div><div class="field"><label for="stickerLinkType">Тип связи</label><select id="stickerLinkType"><option value="related">Связано</option><option value="depends_on">Ждёт завершения</option><option value="blocks">Открывает следующий шаг</option></select></div></div><div class="modal-actions"><span class="small-muted">Сохранение — локально, без аккаунта.</span><button class="primary-button" type="submit">Сохранить стикер ↗</button></div></form></div></div>
<div class="access-gate" id="accessGate"><div class="access-card"><div class="brand-mark">M</div><h2>Код этого пространства</h2><p>Сервер открыт в локальной сети. Введи код доступа, показанный в терминале устройства-хоста.</p><input id="accessInput" type="password" autocomplete="off" placeholder="Код доступа"><button class="primary-button" id="accessSubmit" type="button">Подключиться</button></div></div>
<div class="toast" id="toast"></div>
<script>
const $ = id => document.getElementById(id);
const state = {view:'all', items:[], summary:{}, query:'', sort:'smart', access:localStorage.getItem('memento-access')||'', lastNotification:Number(localStorage.getItem('memento-last-notification')||0)};
const viewNames={all:['Твоё пространство','Не список дел. Живая карта внимания.'],active:['В фокусе','То, что сейчас просит твоего внимания.'],waiting:['В режиме ожидания','Связанные мысли вернутся, когда придёт их момент.'],completed:['Завершённые циклы','Сделанное не исчезает — оно становится историей.'],archive:['Архив памяти','Сохранённое пространство для будущего возвращения.']};
function esc(s){return String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));}
function showToast(message){const el=$('toast');el.textContent=message;el.classList.add('show');setTimeout(()=>el.classList.remove('show'),2600);}
async function api(path,options={}){const headers={'Content-Type':'application/json',...(options.headers||{})};if(state.access)headers.Authorization='Bearer '+state.access;const response=await fetch(path,{...options,headers});if(response.status===401){$('accessGate').classList.add('open');throw new Error('Введите код доступа устройства');}const data=await response.json().catch(()=>({}));if(!response.ok)throw new Error(data.message||'Ошибка локального сервиса');return data;}
function dueLabel(item){const due=item.snooze_until||item.due_at;if(!due)return 'Без даты возврата';const date=new Date(due);const today=new Date();const same=date.toDateString()===today.toDateString();const time=date.toLocaleTimeString('ru-RU',{hour:'2-digit',minute:'2-digit'});const label=same?'Сегодня · '+time:date.toLocaleDateString('ru-RU',{day:'numeric',month:'short'})+' · '+time;return label;}
function kindName(kind){return ({note:'МЫСЛЬ',task:'ДЕЙСТВИЕ',event:'СОБЫТИЕ',habit:'РИТМ',question:'ВОПРОС'})[kind]||'СТИКЕР';}
function stateName(item){if(item.state==='waiting')return 'ОЖИДАЕТ';if(item.state==='completed')return 'ЗАВЕРШЕНО';if(item.state==='archived')return 'АРХИВ';return item.due_status==='overdue'?'СРОЧНО':'АКТИВНО';}
function sortItems(items){const copy=[...items];if(state.sort==='new')copy.sort((a,b)=>b.created_at.localeCompare(a.created_at));else if(state.sort==='due')copy.sort((a,b)=>(a.due_at||'9999').localeCompare(b.due_at||'9999'));else copy.sort((a,b)=>(b.pinned-a.pinned)||(b.priority-a.priority)||((a.due_at||'9999').localeCompare(b.due_at||'9999')));return copy;}
function render(){const list=sortItems(state.items);$('stickerGrid').innerHTML=list.length?list.map(item=>`<article class="sticker tone-${esc(item.color)} ${item.state==='completed'?'completed':''}" data-id="${esc(item.id)}"><div class="sticker-top"><span class="kind">${kindName(item.kind)} · ${stateName(item)}</span><span class="top-right">${item.pinned?'<span class="pin">✦</span>':''}<span class="priority">${[0,1,2].map(i=>`<i class="${item.priority>i?'on':''}"></i>`).join('')}</span></span></div><h3>${esc(item.title)}</h3><p class="sticker-body">${esc(item.body||'Новая мысль — добавь контекст, чтобы она могла развиваться.')}</p><div class="tags">${(item.tags||[]).slice(0,4).map(tag=>`<span class="tag">#${esc(tag)}</span>`).join('')}${item.completed_count?`<span class="tag">↻ ${item.completed_count} цик.</span>`:''}</div><div class="sticker-footer"><span class="due ${item.due_status==='overdue'?'overdue':''}"><i class="due-dot"></i>${esc(dueLabel(item))}</span><div class="card-actions">${item.state==='completed'||item.state==='archived'?`<button class="mini-action" data-action="revive" title="Вернуть">↶</button>`:`<button class="mini-action" data-action="complete" title="Завершить цикл">✓</button><button class="mini-action" data-action="snooze" title="Отложить на час">◷</button>`}<button class="mini-action" data-action="edit" title="Изменить">···</button></div></div></article>`).join(''):`<div class="empty"><div class="empty-mark">✳</div><h3>${state.view==='all'?'Начни с одной мысли':'Здесь пока тихо'}</h3><p>${state.view==='all'?'Создай первый живой стикер — он сам подскажет, когда вернуться.':'Измени фильтр или создай новый стикер.'}</p><button class="primary-button" data-action="new">＋ Создать стикер</button></div>`;
$('countAll').textContent=state.summary.active+state.summary.waiting+state.summary.completed+state.summary.archived;$('countActive').textContent=state.summary.active;$('countWaiting').textContent=state.summary.waiting;$('countCompleted').textContent=state.summary.completed;$('countArchive').textContent=state.summary.archived;$('totalMeta').textContent=state.items.length+' объектов';$('pulseNumber').textContent=state.summary.active||0;$('pulseCaption').textContent=state.summary.due?state.summary.due+' сигнала уже ждут внимания':'всё спокойно — пространство держит контекст';$('pulseBar').style.width=Math.min(100,((state.summary.active||0)/(Math.max(1,state.summary.active+state.summary.waiting+state.summary.completed)))*100)+'%';const next=list.filter(x=>x.due_at&&x.state!=='completed'&&x.state!=='archived').sort((a,b)=>a.due_at.localeCompare(b.due_at)).slice(0,3);$('nextSignal').innerHTML=next.length?next.map(x=>`<div class="timeline-row"><div class="timeline-time">${new Date(x.due_at).toLocaleTimeString('ru-RU',{hour:'2-digit',minute:'2-digit'})}</div><div class="timeline-text"><strong>${esc(x.title)}</strong>${esc(new Date(x.due_at).toLocaleDateString('ru-RU',{day:'numeric',month:'short'}))}</div></div>`).join(''):'<div class="small-muted">Пока тихо — новые сигналы появятся здесь.</div>';
const [title,subtitle]=viewNames[state.view];$('viewTitle').textContent=title;$('viewSubtitle').textContent=subtitle;document.querySelectorAll('.nav-button').forEach(btn=>btn.classList.toggle('active',btn.dataset.view===state.view));}
async function refresh(){try{const data=await api('/api/stickers?view='+encodeURIComponent(state.view)+'&q='+encodeURIComponent(state.query));state.items=data.items;state.summary=data.summary;render();}catch(error){if(!$('accessGate').classList.contains('open'))showToast(error.message);}}
function openEditor(item=null){$('stickerForm').reset();$('stickerId').value=item?.id||'';$('stickerRevision').value=item?.revision||'';$('editorTitle').textContent=item?'Изменить стикер':'Новый стикер';$('stickerTitle').value=item?.title||'';$('stickerBody').value=item?.body||'';$('stickerKind').value=item?.kind||'note';$('stickerColor').value=item?.color||'mint';$('stickerRepeat').value=item?.recurrence||'none';$('stickerPriority').value=String(item?.priority??1);$('stickerTags').value=(item?.tags||[]).join(', ');if(item?.due_at){const d=new Date(item.due_at);$('stickerDue').value=new Date(d.getTime()-d.getTimezoneOffset()*60000).toISOString().slice(0,16);}else $('stickerDue').value='';$('stickerLinkTarget').innerHTML='<option value="">Без связи</option>'+state.items.filter(x=>x.id!==item?.id).map(x=>`<option value="${esc(x.id)}">${esc(x.title)}</option>`).join('');$('editorBackdrop').classList.add('open');setTimeout(()=>$('stickerTitle').focus(),80);}
function closeEditor(){$('editorBackdrop').classList.remove('open');}
$('newButton').addEventListener('click',()=>openEditor());$('closeEditor').addEventListener('click',closeEditor);$('editorBackdrop').addEventListener('click',e=>{if(e.target===$('editorBackdrop'))closeEditor();});
$('stickerForm').addEventListener('submit',async e=>{e.preventDefault();const id=$('stickerId').value;const due=$('stickerDue').value;const payload={title:$('stickerTitle').value,body:$('stickerBody').value,kind:$('stickerKind').value,color:$('stickerColor').value,recurrence:$('stickerRepeat').value,priority:Number($('stickerPriority').value),tags:$('stickerTags').value.split(',').map(x=>x.trim()).filter(Boolean),due_at:due?new Date(due).toISOString():null};try{let saved;if(id){payload.revision=Number($('stickerRevision').value);saved=await api('/api/stickers/'+id,{method:'PATCH',body:JSON.stringify(payload)});}else saved=await api('/api/stickers',{method:'POST',body:JSON.stringify(payload)});const target=$('stickerLinkTarget').value;if(target)await api('/api/stickers/'+saved.id+'/links',{method:'POST',body:JSON.stringify({target_id:target,relation:$('stickerLinkType').value})});closeEditor();await refresh();showToast(id?'Стикер обновлён':'Мысль сохранена в MEMENTO');}catch(error){showToast(error.message);}});
$('navigation').addEventListener('click',e=>{const btn=e.target.closest('[data-view]');if(!btn)return;state.view=btn.dataset.view;refresh();});$('searchInput').addEventListener('input',e=>{state.query=e.target.value;clearTimeout(window.searchDelay);window.searchDelay=setTimeout(refresh,180);});$('sortSelect').addEventListener('change',e=>{state.sort=e.target.value;render();});
$('stickerGrid').addEventListener('click',async e=>{const btn=e.target.closest('[data-action]');if(!btn)return;const action=btn.dataset.action;if(action==='new'){openEditor();return;}const card=btn.closest('[data-id]');if(!card)return;const id=card.dataset.id;const item=state.items.find(x=>x.id===id);if(action==='edit'){openEditor(item);return;}try{if(action==='complete')await api('/api/stickers/'+id+'/transition',{method:'POST',body:JSON.stringify({action:'complete'})});if(action==='revive')await api('/api/stickers/'+id+'/transition',{method:'POST',body:JSON.stringify({action:'revive'})});if(action==='snooze')await api('/api/stickers/'+id+'/transition',{method:'POST',body:JSON.stringify({action:'snooze',until:new Date(Date.now()+3600000).toISOString()})});await refresh();showToast(action==='complete'?'Цикл завершён — контекст сохранён':action==='snooze'?'Сигнал перенесён на час':'Стикер возвращён в фокус');}catch(error){showToast(error.message);}});
$('themeButton').addEventListener('click',()=>{const dark=document.documentElement.dataset.theme!=='dark';document.documentElement.dataset.theme=dark?'dark':'light';localStorage.setItem('memento-theme',dark?'dark':'light');});document.documentElement.dataset.theme=localStorage.getItem('memento-theme')||'light';
$('notifyButton').addEventListener('click',async()=>{if(!('Notification'in window)){showToast('Этот браузер не поддерживает системные уведомления');return;}const result=await Notification.requestPermission();showToast(result==='granted'?'Уведомления разрешены':'Разрешение не выдано');});
$('accessSubmit').addEventListener('click',async()=>{state.access=$('accessInput').value.trim();localStorage.setItem('memento-access',state.access);$('accessGate').classList.remove('open');await refresh();});
async function pollNotifications(){try{const data=await api('/api/notifications?after='+state.lastNotification);for(const item of data.items){state.lastNotification=Math.max(state.lastNotification,item.id);if('Notification'in window&&Notification.permission==='granted'){new Notification(item.title,{body:item.body||'Пришло время вернуться к этой мысли.',icon:'/icon.svg',tag:'memento-'+item.id});}else showToast('Пора вернуться: '+item.title);}localStorage.setItem('memento-last-notification',String(state.lastNotification));}catch(_){} }
function setDate(){const now=new Date();$('dateLabel').textContent=now.toLocaleDateString('ru-RU',{weekday:'long',day:'numeric',month:'long'}).toUpperCase()+' · ТВОЙ КОНТЕКСТ';}
if('serviceWorker'in navigator)navigator.serviceWorker.register('/sw.js').catch(()=>{});setDate();refresh();pollNotifications();setInterval(pollNotifications,12000);setInterval(()=>{if(!document.hidden)refresh();},45000);
</script>
</body></html>'''


if __name__ == "__main__":
    raise SystemExit(main())
