"""Transactional, local-first persistence for Reaper semantic graph snapshots.

The store persists validated graph projections and invalidation evidence. It
never evaluates graph nodes, launches workers, or replaces canonical MIR/CFG.
"""
from __future__ import annotations

from collections.abc import Sequence
from dataclasses import dataclass
import hashlib
import json
from pathlib import Path
import re
import sqlite3
import time
from typing import Any

from .semantic_graph import SemanticGraph
from .semantic_impact import plan_invalidation


_SCHEMA_VERSION = 1
_SNAPSHOT_SCHEMA = "reaper.semantic-snapshot/v1"
_DIGEST_PATTERN = re.compile(r"[0-9a-f]{64}")


class SemanticStoreError(RuntimeError):
    """A persisted semantic snapshot is unavailable or failed integrity checks."""


class SemanticRevisionConflict(SemanticStoreError):
    """The requested source revision is stale and must not be committed."""

    def __init__(self, expected_revision: int, actual_revision: int) -> None:
        self.expected_revision = expected_revision
        self.actual_revision = actual_revision
        super().__init__(
            f"semantic source revision conflict: expected {expected_revision}, "
            f"current revision is {actual_revision}"
        )


@dataclass(frozen=True, slots=True)
class SemanticSnapshot:
    """One immutable semantic graph revision restored from the local store."""

    snapshot_id: str
    source_id: str
    revision: int
    source_sha256: str
    graph_sha256: str
    parent_snapshot_id: str | None
    graph: SemanticGraph
    invalidation: dict[str, Any]
    created_ns: int


def _canonical_json(value: Any) -> str:
    return json.dumps(
        value,
        ensure_ascii=False,
        sort_keys=True,
        separators=(",", ":"),
        allow_nan=False,
    )


def _sha256_text(value: str) -> str:
    return hashlib.sha256(value.encode("utf-8")).hexdigest()


def _require_digest(value: str, label: str) -> str:
    if not isinstance(value, str):
        raise TypeError(f"{label} must be a SHA-256 hexadecimal string")
    normalized = value.lower()
    if _DIGEST_PATTERN.fullmatch(normalized) is None:
        raise ValueError(f"{label} must contain exactly 64 hexadecimal characters")
    return normalized


def _require_source_id(value: str) -> str:
    if (
        not isinstance(value, str)
        or not value
        or value != value.strip()
        or "\x00" in value
        or len(value) > 512
    ):
        raise ValueError("source_id must be non-empty, trimmed text of at most 512 characters")
    return value


def _snapshot_payload(
    *,
    source_id: str,
    revision: int,
    source_sha256: str,
    graph_sha256: str,
    parent_snapshot_id: str | None,
    graph: dict[str, Any],
    invalidation: dict[str, Any],
) -> dict[str, Any]:
    return {
        "schema": _SNAPSHOT_SCHEMA,
        "source_id": source_id,
        "revision": revision,
        "source_sha256": source_sha256,
        "graph_sha256": graph_sha256,
        "parent_snapshot_id": parent_snapshot_id,
        "graph": graph,
        "invalidation": invalidation,
    }


class SemanticGraphStore:
    """SQLite/WAL store for atomic, revisioned semantic graph snapshots.

    A source has one current head and an append-only snapshot history. Writers
    must provide the revision they read; SQLite's write transaction plus the
    revision comparison prevents stale writers from replacing a newer head.
    The database is local to the host and is not a remote synchronization API.
    """

    def __init__(
        self,
        database_path: str | Path,
        *,
        timeout_seconds: float = 5.0,
        max_snapshot_bytes: int = 8 * 1024 * 1024,
    ) -> None:
        raw_path = str(database_path)
        if raw_path == ":memory:":
            raise ValueError("SemanticGraphStore requires a durable filesystem database")
        if (
            isinstance(timeout_seconds, bool)
            or not isinstance(timeout_seconds, (int, float))
            or timeout_seconds <= 0
        ):
            raise ValueError("timeout_seconds must be a positive number")
        if (
            isinstance(max_snapshot_bytes, bool)
            or not isinstance(max_snapshot_bytes, int)
            or not 1 <= max_snapshot_bytes <= 64 * 1024 * 1024
        ):
            raise ValueError("max_snapshot_bytes must be between 1 byte and 64 MiB")

        self._path = Path(database_path).expanduser()
        self._timeout_seconds = float(timeout_seconds)
        self._max_snapshot_bytes = max_snapshot_bytes
        if self._path.is_symlink():
            raise SemanticStoreError("semantic database path must not be a symbolic link")
        self._path.parent.mkdir(parents=True, exist_ok=True)
        self._path = self._path.resolve()
        self._initialize()

    @property
    def database_path(self) -> Path:
        """Return the resolved local database path for diagnostics and backup."""
        return self._path.resolve()

    def _connect(self) -> sqlite3.Connection:
        connection = sqlite3.connect(
            str(self._path),
            timeout=self._timeout_seconds,
            isolation_level=None,
        )
        connection.row_factory = sqlite3.Row
        connection.execute("PRAGMA foreign_keys = ON")
        connection.execute(f"PRAGMA busy_timeout = {int(self._timeout_seconds * 1000)}")
        connection.execute("PRAGMA synchronous = FULL")
        return connection

    def _initialize(self) -> None:
        connection = self._connect()
        try:
            mode = connection.execute("PRAGMA journal_mode = WAL").fetchone()[0]
            if str(mode).lower() != "wal":
                raise SemanticStoreError("SQLite refused WAL journal mode")
            version = int(connection.execute("PRAGMA user_version").fetchone()[0])
            if version not in (0, _SCHEMA_VERSION):
                raise SemanticStoreError(
                    f"unsupported semantic store schema version: {version}"
                )
            if version == _SCHEMA_VERSION:
                return

            connection.execute("BEGIN IMMEDIATE")
            connection.execute(
                """
                CREATE TABLE semantic_snapshots (
                    snapshot_id TEXT PRIMARY KEY NOT NULL,
                    source_id TEXT NOT NULL,
                    revision INTEGER NOT NULL CHECK (revision > 0),
                    source_sha256 TEXT NOT NULL CHECK (length(source_sha256) = 64),
                    graph_sha256 TEXT NOT NULL CHECK (length(graph_sha256) = 64),
                    parent_snapshot_id TEXT,
                    graph_json TEXT NOT NULL,
                    invalidation_json TEXT NOT NULL,
                    created_ns INTEGER NOT NULL CHECK (created_ns > 0),
                    UNIQUE (source_id, revision),
                    FOREIGN KEY (parent_snapshot_id)
                        REFERENCES semantic_snapshots(snapshot_id)
                        ON DELETE RESTRICT
                )
                """
            )
            connection.execute(
                """
                CREATE TABLE semantic_heads (
                    source_id TEXT PRIMARY KEY NOT NULL,
                    snapshot_id TEXT UNIQUE NOT NULL,
                    revision INTEGER NOT NULL CHECK (revision > 0),
                    FOREIGN KEY (snapshot_id)
                        REFERENCES semantic_snapshots(snapshot_id)
                        ON DELETE RESTRICT
                )
                """
            )
            connection.execute(
                "CREATE INDEX semantic_snapshots_source_history "
                "ON semantic_snapshots(source_id, revision DESC)"
            )
            connection.execute(f"PRAGMA user_version = {_SCHEMA_VERSION}")
            connection.execute("COMMIT")
        except Exception:
            if connection.in_transaction:
                connection.execute("ROLLBACK")
            raise
        finally:
            connection.close()

    def _snapshot_from_row(self, row: sqlite3.Row) -> SemanticSnapshot:
        try:
            source_id = _require_source_id(row["source_id"])
            source_sha256 = _require_digest(row["source_sha256"], "stored source_sha256")
            graph_sha256 = _require_digest(row["graph_sha256"], "stored graph_sha256")
            revision = row["revision"]
            created_ns = row["created_ns"]
            if (
                isinstance(revision, bool)
                or not isinstance(revision, int)
                or revision < 1
                or isinstance(created_ns, bool)
                or not isinstance(created_ns, int)
                or created_ns < 1
            ):
                raise ValueError("stored revision or creation timestamp is invalid")

            graph_json = row["graph_json"]
            invalidation_json = row["invalidation_json"]
            if not isinstance(graph_json, str) or not isinstance(invalidation_json, str):
                raise TypeError("stored snapshot payloads must be text")
            if len(graph_json.encode("utf-8")) > self._max_snapshot_bytes:
                raise ValueError("stored graph projection exceeds the configured snapshot limit")
            graph_projection = json.loads(graph_json)
            graph = SemanticGraph.from_dict(graph_projection)
            if _canonical_json(graph.to_dict()) != graph_json:
                raise ValueError("stored graph JSON is not canonical")
            if _sha256_text(graph_json) != graph_sha256:
                raise ValueError("stored graph SHA-256 does not match its payload")

            invalidation = json.loads(invalidation_json)
            if not isinstance(invalidation, dict):
                raise TypeError("stored invalidation report must be an object")
            if _canonical_json(invalidation) != invalidation_json:
                raise ValueError("stored invalidation JSON is not canonical")

            parent_snapshot_id = row["parent_snapshot_id"]
            if parent_snapshot_id is not None and (
                not isinstance(parent_snapshot_id, str)
                or _DIGEST_PATTERN.fullmatch(parent_snapshot_id) is None
            ):
                raise ValueError("stored parent snapshot identity is invalid")

            payload = _snapshot_payload(
                source_id=source_id,
                revision=revision,
                source_sha256=source_sha256,
                graph_sha256=graph_sha256,
                parent_snapshot_id=parent_snapshot_id,
                graph=graph_projection,
                invalidation=invalidation,
            )
            expected_snapshot_id = _sha256_text(_canonical_json(payload))
            if row["snapshot_id"] != expected_snapshot_id:
                raise ValueError("stored snapshot identity does not match its contents")

            return SemanticSnapshot(
                snapshot_id=expected_snapshot_id,
                source_id=source_id,
                revision=revision,
                source_sha256=source_sha256,
                graph_sha256=graph_sha256,
                parent_snapshot_id=parent_snapshot_id,
                graph=graph,
                invalidation=invalidation,
                created_ns=created_ns,
            )
        except SemanticStoreError:
            raise
        except (KeyError, TypeError, ValueError, json.JSONDecodeError) as error:
            raise SemanticStoreError(
                f"semantic snapshot failed integrity validation: {error}"
            ) from error

    @staticmethod
    def _invalidation_report(
        previous: SemanticSnapshot | None,
        graph: SemanticGraph,
        graph_sha256: str,
        explicit_changed_node_ids: Sequence[str],
    ) -> dict[str, Any]:
        old_graph = previous.graph if previous is not None else SemanticGraph()
        old_ids = {node.content_id for node in old_graph.nodes}
        new_ids = {node.content_id for node in graph.nodes}
        known_ids = old_ids | new_ids

        explicit = list(explicit_changed_node_ids)
        if any(not isinstance(node_id, str) or not node_id for node_id in explicit):
            raise ValueError("changed node IDs must be non-empty strings")
        if len(set(explicit)) != len(explicit):
            raise ValueError("changed node IDs must be unique")
        unknown = sorted(set(explicit) - known_ids)
        if unknown:
            raise ValueError(
                "changed nodes are not present in either graph: " + ", ".join(unknown)
            )

        def edge_set(value: SemanticGraph) -> set[tuple[str, str, int]]:
            return {
                (edge.source_id, edge.target_id, edge.target_port)
                for edge in value.edges
            }

        changed = (old_ids ^ new_ids) | set(explicit)
        changed_edges = edge_set(old_graph) ^ edge_set(graph)
        changed.update(
            target_id for _source_id, target_id, _port in changed_edges
            if target_id in known_ids
        )

        old_seeds = sorted(changed & old_ids)
        new_seeds = sorted(changed & new_ids)
        affected: set[str] = set()
        impact_depth: dict[str, int] = {}
        if previous is not None and old_seeds:
            old_report = plan_invalidation(old_graph, old_seeds)
            affected.update(old_report["invalidated_nodes"])
            impact_depth.update(old_report["impact_depth"])
        if new_seeds:
            new_report = plan_invalidation(graph, new_seeds)
            affected.update(new_report["invalidated_nodes"])
            for node_id, depth in new_report["impact_depth"].items():
                impact_depth[node_id] = min(impact_depth.get(node_id, depth), depth)

        affected.intersection_update(new_ids)
        ordered_invalidations = [
            node_id for node_id in graph.topological_order()
            if node_id in affected
        ]
        return {
            "schema": "reaper.semantic-snapshot-impact/v1",
            "base_revision": previous.revision if previous is not None else 0,
            "base_graph_sha256": previous.graph_sha256 if previous is not None else None,
            "graph_sha256": graph_sha256,
            "changed_nodes": sorted(changed),
            "invalidated_nodes": ordered_invalidations,
            "impact_depth": {
                node_id: impact_depth[node_id]
                for node_id in ordered_invalidations
                if node_id in impact_depth
            },
            "invalidated_count": len(ordered_invalidations),
            "execution": "analysis_only",
        }

    def commit(
        self,
        source_id: str,
        source_sha256: str,
        graph: SemanticGraph,
        *,
        expected_revision: int,
        changed_node_ids: Sequence[str] = (),
    ) -> SemanticSnapshot:
        """Atomically append a graph revision if the caller's base is current.

        Passing expected revision zero creates the first snapshot. Repeating
        the current source and graph digests is an idempotent no-op and does
        not create an extra history record.
        """
        source_id = _require_source_id(source_id)
        source_sha256 = _require_digest(source_sha256, "source_sha256")
        if (
            isinstance(expected_revision, bool)
            or not isinstance(expected_revision, int)
            or expected_revision < 0
        ):
            raise ValueError("expected_revision must be a non-negative integer")
        if isinstance(changed_node_ids, (str, bytes)) or not isinstance(
            changed_node_ids, (list, tuple)
        ):
            raise TypeError("changed_node_ids must be a list or tuple of node IDs")
        if not isinstance(graph, SemanticGraph):
            raise TypeError("graph must be a SemanticGraph")

        graph.validate()
        graph_projection = graph.to_dict()
        graph_json = _canonical_json(graph_projection)
        if len(graph_json.encode("utf-8")) > self._max_snapshot_bytes:
            raise SemanticStoreError(
                f"semantic graph exceeds the {self._max_snapshot_bytes}-byte snapshot limit"
            )
        graph_sha256 = _sha256_text(graph_json)

        connection = self._connect()
        try:
            connection.execute("BEGIN IMMEDIATE")
            row = connection.execute(
                """
                SELECT snapshots.*
                FROM semantic_heads AS heads
                JOIN semantic_snapshots AS snapshots
                  ON snapshots.snapshot_id = heads.snapshot_id
                WHERE heads.source_id = ?
                """,
                (source_id,),
            ).fetchone()
            previous = self._snapshot_from_row(row) if row is not None else None
            actual_revision = previous.revision if previous is not None else 0
            if actual_revision != expected_revision:
                raise SemanticRevisionConflict(expected_revision, actual_revision)

            if (
                previous is not None
                and previous.source_sha256 == source_sha256
                and previous.graph_sha256 == graph_sha256
                and not changed_node_ids
            ):
                connection.execute("COMMIT")
                return previous

            invalidation = self._invalidation_report(
                previous, graph, graph_sha256, changed_node_ids
            )
            revision = actual_revision + 1
            parent_snapshot_id = previous.snapshot_id if previous is not None else None
            payload = _snapshot_payload(
                source_id=source_id,
                revision=revision,
                source_sha256=source_sha256,
                graph_sha256=graph_sha256,
                parent_snapshot_id=parent_snapshot_id,
                graph=graph_projection,
                invalidation=invalidation,
            )
            snapshot_id = _sha256_text(_canonical_json(payload))
            created_ns = time.time_ns()
            invalidation_json = _canonical_json(invalidation)

            connection.execute(
                """
                INSERT INTO semantic_snapshots (
                    snapshot_id, source_id, revision, source_sha256,
                    graph_sha256, parent_snapshot_id, graph_json,
                    invalidation_json, created_ns
                ) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)
                """,
                (
                    snapshot_id,
                    source_id,
                    revision,
                    source_sha256,
                    graph_sha256,
                    parent_snapshot_id,
                    graph_json,
                    invalidation_json,
                    created_ns,
                ),
            )
            connection.execute(
                """
                INSERT INTO semantic_heads (source_id, snapshot_id, revision)
                VALUES (?, ?, ?)
                ON CONFLICT(source_id) DO UPDATE SET
                    snapshot_id = excluded.snapshot_id,
                    revision = excluded.revision
                """,
                (source_id, snapshot_id, revision),
            )
            connection.execute("COMMIT")
            return SemanticSnapshot(
                snapshot_id=snapshot_id,
                source_id=source_id,
                revision=revision,
                source_sha256=source_sha256,
                graph_sha256=graph_sha256,
                parent_snapshot_id=parent_snapshot_id,
                graph=graph,
                invalidation=invalidation,
                created_ns=created_ns,
            )
        except Exception as error:
            if connection.in_transaction:
                connection.execute("ROLLBACK")
            if isinstance(error, (SemanticStoreError, TypeError, ValueError)):
                raise
            if isinstance(error, sqlite3.Error):
                raise SemanticStoreError(
                    f"SQLite semantic snapshot transaction failed: {error}"
                ) from error
            raise
        finally:
            connection.close()

    def load(self, source_id: str) -> SemanticSnapshot | None:
        """Load and integrity-check the current head for one source."""
        source_id = _require_source_id(source_id)
        connection = self._connect()
        try:
            row = connection.execute(
                """
                SELECT snapshots.*
                FROM semantic_heads AS heads
                JOIN semantic_snapshots AS snapshots
                  ON snapshots.snapshot_id = heads.snapshot_id
                WHERE heads.source_id = ?
                """,
                (source_id,),
            ).fetchone()
            return self._snapshot_from_row(row) if row is not None else None
        except sqlite3.Error as error:
            raise SemanticStoreError(f"SQLite semantic snapshot read failed: {error}") from error
        finally:
            connection.close()

    def load_snapshot(self, snapshot_id: str) -> SemanticSnapshot | None:
        """Load an immutable historical snapshot by its content-addressed ID."""
        snapshot_id = _require_digest(snapshot_id, "snapshot_id")
        connection = self._connect()
        try:
            row = connection.execute(
                "SELECT * FROM semantic_snapshots WHERE snapshot_id = ?",
                (snapshot_id,),
            ).fetchone()
            return self._snapshot_from_row(row) if row is not None else None
        except sqlite3.Error as error:
            raise SemanticStoreError(f"SQLite historical snapshot read failed: {error}") from error
        finally:
            connection.close()

    def history(self, source_id: str, *, limit: int = 100) -> list[SemanticSnapshot]:
        """Return the newest immutable revisions first, with a bounded result."""
        source_id = _require_source_id(source_id)
        if isinstance(limit, bool) or not isinstance(limit, int) or not 1 <= limit <= 1_000:
            raise ValueError("history limit must be between 1 and 1000")
        connection = self._connect()
        try:
            rows = connection.execute(
                """
                SELECT * FROM semantic_snapshots
                WHERE source_id = ?
                ORDER BY revision DESC
                LIMIT ?
                """,
                (source_id, limit),
            ).fetchall()
            return [self._snapshot_from_row(row) for row in rows]
        except sqlite3.Error as error:
            raise SemanticStoreError(f"SQLite semantic history read failed: {error}") from error
        finally:
            connection.close()

    def verify(self) -> dict[str, Any]:
        """Check SQLite integrity, every snapshot digest, revision chain and head."""
        connection = self._connect()
        try:
            integrity = connection.execute("PRAGMA integrity_check").fetchone()[0]
            if integrity != "ok":
                raise SemanticStoreError(f"SQLite integrity_check failed: {integrity}")

            rows = connection.execute(
                "SELECT * FROM semantic_snapshots ORDER BY source_id, revision"
            ).fetchall()
            histories: dict[str, list[SemanticSnapshot]] = {}
            for row in rows:
                snapshot = self._snapshot_from_row(row)
                history = histories.setdefault(snapshot.source_id, [])
                expected_revision = len(history) + 1
                expected_parent = history[-1].snapshot_id if history else None
                if snapshot.revision != expected_revision:
                    raise SemanticStoreError(
                        f"revision gap for {snapshot.source_id}: expected "
                        f"{expected_revision}, found {snapshot.revision}"
                    )
                if snapshot.parent_snapshot_id != expected_parent:
                    raise SemanticStoreError(
                        f"snapshot parent chain is broken for {snapshot.source_id} "
                        f"at revision {snapshot.revision}"
                    )
                history.append(snapshot)

            head_rows = connection.execute(
                "SELECT source_id, snapshot_id, revision FROM semantic_heads"
            ).fetchall()
            heads = {row["source_id"]: row for row in head_rows}
            if set(heads) != set(histories):
                raise SemanticStoreError("semantic source heads do not match stored histories")
            for source_id, history in histories.items():
                head = heads[source_id]
                latest = history[-1]
                if (
                    head["snapshot_id"] != latest.snapshot_id
                    or head["revision"] != latest.revision
                ):
                    raise SemanticStoreError(f"semantic head is stale for source {source_id}")

            return {
                "schema": "reaper.semantic-store-verification/v1",
                "integrity_check": "ok",
                "source_count": len(histories),
                "snapshot_count": len(rows),
                "head_count": len(heads),
            }
        except sqlite3.Error as error:
            raise SemanticStoreError(
                f"SQLite semantic store verification failed: {error}"
            ) from error
        finally:
            connection.close()
