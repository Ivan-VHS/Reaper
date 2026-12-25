"""Loopback-only asynchronous HTTP API for local ImageForge clients."""
from __future__ import annotations
import json
import queue
import threading
import uuid
from datetime import datetime, timezone
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from typing import Any
from .engine import ImageForge, ImageForgeError, ImageRequest

class ImageForgeService:
    def __init__(self, engine: ImageForge):
        self.engine = engine
        self.jobs: dict[str, dict[str, Any]] = {}
        self.lock = threading.Lock()
        self.pending: queue.Queue[tuple[str, ImageRequest] | None] = queue.Queue()
        self.worker = threading.Thread(target=self._work, name="imageforge-worker", daemon=True)
        self.worker.start()

    def _work(self) -> None:
        while True:
            item = self.pending.get()
            if item is None:
                self.pending.task_done()
                return
            job_id, request = item
            with self.lock:
                self.jobs[job_id].update(status="running", started_at=datetime.now(timezone.utc).isoformat())
            try:
                result = self.engine.generate(request).to_dict()
                with self.lock:
                    self.jobs[job_id].update(status="completed", result=result, completed_at=datetime.now(timezone.utc).isoformat())
            except Exception as exc:
                with self.lock:
                    self.jobs[job_id].update(status="failed", error=str(exc), completed_at=datetime.now(timezone.utc).isoformat())
            finally:
                self.pending.task_done()

    def submit(self, payload: dict[str, Any]) -> dict[str, Any]:
        request = ImageRequest.from_payload(payload)
        job_id = uuid.uuid4().hex
        record = {"id": job_id, "status": "queued", "created_at": datetime.now(timezone.utc).isoformat()}
        with self.lock:
            self.jobs[job_id] = record
        self.pending.put((job_id, request))
        return dict(record)

    def get_job(self, job_id: str) -> dict[str, Any] | None:
        with self.lock:
            record = self.jobs.get(job_id)
            return dict(record) if record else None

    def close(self) -> None:
        self.pending.put(None)

def serve(engine: ImageForge, host: str = "127.0.0.1", port: int = 8765) -> None:
    if host not in {"127.0.0.1", "localhost", "::1"}:
        raise ImageForgeError("ImageForge is loopback-only. Bind to 127.0.0.1.")
    service = ImageForgeService(engine)

    class Handler(BaseHTTPRequestHandler):
        server_version = "ReaperImageForge/1.0"

        def _send(self, status: int, value: dict[str, Any]) -> None:
            body = json.dumps(value, ensure_ascii=False).encode("utf-8")
            self.send_response(status)
            self.send_header("Content-Type", "application/json; charset=utf-8")
            self.send_header("Content-Length", str(len(body)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(body)

        def do_GET(self) -> None:
            if self.path == "/v1/health":
                self._send(200, {"status": "ok", "service": "Reaper ImageForge"})
            elif self.path == "/v1/models":
                self._send(200, {"models": engine.list_models()})
            elif self.path.startswith("/v1/generations/"):
                job = service.get_job(self.path.rsplit("/", 1)[-1])
                self._send(200 if job else 404, job or {"error": "generation not found"})
            else:
                self._send(404, {"error": "not found"})

        def do_POST(self) -> None:
            if self.path != "/v1/generations":
                self._send(404, {"error": "not found"})
                return
            try:
                length = int(self.headers.get("Content-Length", "0"))
                if length <= 0 or length > 1_048_576:
                    raise ImageForgeError("Request body must be between 1 byte and 1 MiB")
                payload = json.loads(self.rfile.read(length).decode("utf-8"))
                self._send(202, service.submit(payload))
            except (ValueError, UnicodeDecodeError, json.JSONDecodeError, ImageForgeError) as exc:
                self._send(400, {"error": str(exc)})

        def log_message(self, _format: str, *args: Any) -> None:
            return

    server = ThreadingHTTPServer((host, port), Handler)
    try:
        print(f"Reaper ImageForge listening at http://{host}:{port}")
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        server.server_close()
        service.close()
