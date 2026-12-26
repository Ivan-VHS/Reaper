"""Bounded loopback-only asynchronous HTTP API for local ImageForge clients."""
from __future__ import annotations

import hashlib
import json
import queue
import re
import threading
import uuid
from collections import OrderedDict
from dataclasses import asdict
from datetime import datetime, timezone
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from typing import Any
from urllib.parse import urlsplit

from .engine import ImageForge, ImageForgeError, ImageRequest


class ImageForgeConflict(ImageForgeError):
    """An idempotency key was reused for a different generation request."""


def _utc_now() -> str:
    return datetime.now(timezone.utc).isoformat()


class ImageForgeService:
    """Single-worker inference queue with bounded pending jobs and bounded job history."""

    TERMINAL_STATES = frozenset({"completed", "failed"})

    def __init__(
        self,
        engine: ImageForge,
        max_pending_jobs: int = 4,
        max_history: int = 256,
    ):
        if max_pending_jobs < 1:
            raise ValueError("max_pending_jobs must be at least 1")
        if max_history < max_pending_jobs + 1:
            raise ValueError("max_history must allow the pending queue and one running job")

        self.engine = engine
        self.max_history = max_history
        self.jobs: OrderedDict[str, dict[str, Any]] = OrderedDict()
        self._idempotency: dict[str, tuple[str, str]] = {}
        self._job_idempotency: dict[str, str] = {}
        self.lock = threading.Lock()
        self.pending: queue.Queue[tuple[str, ImageRequest] | None] = queue.Queue(
            maxsize=max_pending_jobs
        )
        self._closed = False
        self.worker = threading.Thread(
            target=self._work,
            name="imageforge-worker",
            daemon=True,
        )
        self.worker.start()

    def _prune_history_locked(self) -> None:
        """Drop oldest terminal jobs only; never evict queued or running jobs."""
        while len(self.jobs) >= self.max_history:
            removable = next(
                (
                    job_id
                    for job_id, record in self.jobs.items()
                    if record.get("status") in self.TERMINAL_STATES
                ),
                None,
            )
            if removable is None:
                raise ImageForgeError(
                    "Generation history is full; wait for active jobs or restart the service"
                )
            del self.jobs[removable]
            idempotency_key = self._job_idempotency.pop(removable, None)
            if idempotency_key is not None:
                self._idempotency.pop(idempotency_key, None)

    def _work(self) -> None:
        while True:
            item = self.pending.get()
            if item is None:
                self.pending.task_done()
                return

            job_id, request = item
            with self.lock:
                record = self.jobs.get(job_id)
                if record is not None:
                    record.update(status="running", started_at=_utc_now())

            try:
                result = self.engine.generate(request).to_dict()
                with self.lock:
                    record = self.jobs.get(job_id)
                    if record is not None:
                        record.update(
                            status="completed",
                            result=result,
                            completed_at=_utc_now(),
                        )
            except Exception as exc:
                with self.lock:
                    record = self.jobs.get(job_id)
                    if record is not None:
                        record.update(
                            status="failed",
                            error=str(exc),
                            completed_at=_utc_now(),
                        )
            finally:
                self.pending.task_done()

    def submit(
        self,
        payload: dict[str, Any],
        idempotency_key: str | None = None,
    ) -> dict[str, Any]:
        request = ImageRequest.from_payload(payload)
        fingerprint = hashlib.sha256(
            json.dumps(asdict(request), sort_keys=True, separators=(",", ":")).encode("utf-8")
        ).hexdigest()
        if idempotency_key is not None:
            if (
                not isinstance(idempotency_key, str)
                or not 1 <= len(idempotency_key) <= 128
                or not re.fullmatch(r"[A-Za-z0-9._:-]+", idempotency_key)
            ):
                raise ImageForgeError(
                    "Idempotency-Key must be 1–128 characters from A-Z, a-z, 0-9, '.', '_', ':', '-'"
                )

        job_id = uuid.uuid4().hex
        record = {
            "id": job_id,
            "status": "queued",
            "created_at": _utc_now(),
        }

        with self.lock:
            if self._closed:
                raise ImageForgeError("ImageForge service is shutting down")
            if idempotency_key is not None:
                existing = self._idempotency.get(idempotency_key)
                if existing is not None:
                    existing_job_id, existing_fingerprint = existing
                    if existing_fingerprint != fingerprint:
                        raise ImageForgeConflict(
                            "Idempotency-Key has already been used with a different request body"
                        )
                    existing_record = self.jobs.get(existing_job_id)
                    if existing_record is not None:
                        return dict(existing_record)
                    self._idempotency.pop(idempotency_key, None)
                    self._job_idempotency.pop(existing_job_id, None)

            if self.pending.full():
                raise queue.Full("ImageForge generation queue is full")
            self._prune_history_locked()
            self.jobs[job_id] = record
            try:
                self.pending.put_nowait((job_id, request))
            except queue.Full as exc:
                del self.jobs[job_id]
                raise queue.Full("ImageForge generation queue is full") from exc
            if idempotency_key is not None:
                self._idempotency[idempotency_key] = (job_id, fingerprint)
                self._job_idempotency[job_id] = idempotency_key

        return dict(record)

    def get_job(self, job_id: str) -> dict[str, Any] | None:
        try:
            canonical_id = uuid.UUID(job_id).hex
        except (ValueError, AttributeError, TypeError):
            return None
        with self.lock:
            record = self.jobs.get(canonical_id)
            return dict(record) if record else None

    def close(self, wait: bool = True) -> None:
        with self.lock:
            if self._closed:
                return
            self._closed = True
        # Queue the sentinel after every request accepted before close().
        self.pending.put(None)
        if wait:
            self.worker.join()


class _LoopbackHTTPServer(ThreadingHTTPServer):
    daemon_threads = True
    allow_reuse_address = True


def serve(
    engine: ImageForge,
    host: str = "127.0.0.1",
    port: int = 8765,
    max_pending_jobs: int = 4,
) -> None:
    if host not in {"127.0.0.1", "localhost"}:
        raise ImageForgeError("ImageForge is loopback-only. Bind to 127.0.0.1.")
    if not (0 <= port <= 65535):
        raise ImageForgeError("port must be between 0 and 65535")

    service = ImageForgeService(engine, max_pending_jobs=max_pending_jobs)

    class Handler(BaseHTTPRequestHandler):
        server_version = "ReaperImageForge/1.1"
        sys_version = ""

        def _send(self, status: int, value: dict[str, Any]) -> None:
            body = json.dumps(value, ensure_ascii=False).encode("utf-8")
            self.send_response(status)
            self.send_header("Content-Type", "application/json; charset=utf-8")
            self.send_header("Content-Length", str(len(body)))
            self.send_header("Cache-Control", "no-store")
            self.send_header("X-Content-Type-Options", "nosniff")
            self.end_headers()
            try:
                self.wfile.write(body)
            except (BrokenPipeError, ConnectionResetError):
                return

        def do_GET(self) -> None:  # noqa: N802
            path = urlsplit(self.path).path
            if path == "/v1/health":
                self._send(200, {"status": "ok", "service": "Reaper ImageForge"})
            elif path == "/v1/models":
                try:
                    self._send(200, {"models": engine.list_models()})
                except Exception as exc:
                    self._send(503, {"error": f"model registry unavailable: {exc}"})
            elif path.startswith("/v1/generations/"):
                job_id = path.rsplit("/", 1)[-1]
                job = service.get_job(job_id)
                self._send(200 if job else 404, job or {"error": "generation not found"})
            else:
                self._send(404, {"error": "not found"})

        def do_POST(self) -> None:  # noqa: N802
            if urlsplit(self.path).path != "/v1/generations":
                self._send(404, {"error": "not found"})
                return

            content_type = self.headers.get_content_type()
            if content_type != "application/json":
                self._send(415, {"error": "Content-Type must be application/json"})
                return

            transfer_encoding = self.headers.get("Transfer-Encoding", "").strip().lower()
            if transfer_encoding not in {"", "identity"}:
                self._send(400, {"error": "Transfer-Encoding is not supported"})
                return

            try:
                raw_length = self.headers.get("Content-Length", "")
                if not raw_length.isdecimal():
                    raise ImageForgeError("A valid Content-Length header is required")
                length = int(raw_length)
                if length <= 0:
                    raise ImageForgeError("Request body must not be empty")
                if length > 1_048_576:
                    self._send(413, {"error": "Request body must not exceed 1 MiB"})
                    return

                raw_body = self.rfile.read(length)
                if len(raw_body) != length:
                    raise ImageForgeError("Request body ended before Content-Length bytes were received")
                payload = json.loads(raw_body.decode("utf-8"))
                idempotency_key = self.headers.get("Idempotency-Key")
                self._send(202, service.submit(payload, idempotency_key))
            except ImageForgeConflict as exc:
                self._send(409, {"error": str(exc)})
            except queue.Full:
                self._send(429, {"error": "generation queue is full; retry after a job completes"})
            except (ValueError, UnicodeDecodeError, json.JSONDecodeError, ImageForgeError) as exc:
                self._send(400, {"error": str(exc)})

        def log_message(self, _format: str, *args: Any) -> None:
            return

    server: _LoopbackHTTPServer | None = None
    try:
        server = _LoopbackHTTPServer((host, port), Handler)
        print(f"Reaper ImageForge listening at http://{host}:{server.server_port}")
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        if server is not None:
            server.server_close()
        service.close(wait=True)
