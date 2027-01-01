from __future__ import annotations
import argparse
import asyncio
import ipaddress
import json
import hmac
import os
import re
import shutil
import signal
import sys
import tempfile
import time
from dataclasses import dataclass, field
from datetime import datetime, timezone
from pathlib import Path
from typing import Any
SCHEMA = 'vhs.polyglot-mesh.v1'
PEER_SCHEMA = 'vhs.polyglot-mesh.peer.v1'
_ID_RE = re.compile('^[a-z0-9][a-z0-9._/-]{0,95}$')
_MAX_MANIFEST_BYTES = 1048576
_MAX_REQUEST_BYTES = 65536

class MeshError(ValueError):
    pass

def _now() -> str:
    return datetime.now(timezone.utc).isoformat(timespec='seconds')

def _read_json(path: Path) -> dict[str, Any]:
    try:
        raw = path.read_bytes()
    except OSError as exc:
        raise MeshError(f'cannot read manifest {path}: {exc}') from exc
    if len(raw) > _MAX_MANIFEST_BYTES:
        raise MeshError(f'manifest exceeds {_MAX_MANIFEST_BYTES} bytes: {path}')
    try:
        value = json.loads(raw.decode('utf-8'))
    except (UnicodeDecodeError, json.JSONDecodeError) as exc:
        raise MeshError(f'invalid UTF-8 JSON manifest {path}: {exc}') from exc
    if not isinstance(value, dict):
        raise MeshError(f'manifest root must be an object: {path}')
    return value

def _identifier(value: Any, label: str) -> str:
    if not isinstance(value, str) or not _ID_RE.fullmatch(value):
        raise MeshError(f'{label} must be a lowercase mesh identifier')
    return value

def _argv(value: Any, label: str) -> tuple[str, ...]:
    if not isinstance(value, list) or not value or len(value) > 64 or any((not isinstance(part, str) or not part or '\x00' in part for part in value)):
        raise MeshError(f'{label} must be a non-empty argv array of at most 64 strings')
    if sum((len(part.encode('utf-8')) for part in value)) > 16384:
        raise MeshError(f'{label} is too large')
    return tuple(value)

def _safe_relative_path(root: Path, value: Any, label: str) -> Path:
    if not isinstance(value, str) or not value or '\x00' in value:
        raise MeshError(f'{label} must be a non-empty relative path')
    candidate = Path(value)
    if candidate.is_absolute():
        raise MeshError(f'{label} must be relative to its peer repository')
    resolved_root = root.resolve()
    resolved = (resolved_root / candidate).resolve()
    try:
        resolved.relative_to(resolved_root)
    except ValueError as exc:
        raise MeshError(f'{label} escapes its peer repository') from exc
    return resolved

def _replace_placeholders(value: str, replacements: dict[str, str]) -> str:
    for placeholder, replacement in replacements.items():
        value = value.replace(placeholder, replacement)
    return value

@dataclass(frozen=True, slots=True)
class TaskSpec:
    id: str
    steps: tuple[tuple[str, ...], ...]
    files: dict[str, str]
    source_file: str
    cwd: Path
    timeout_ms: int

@dataclass(frozen=True, slots=True)
class RuntimeSpec:
    id: str
    language: str
    repository: str
    root: Path
    probes: tuple[tuple[str, ...], ...]
    tasks: dict[str, TaskSpec]
    max_parallel: int

@dataclass(slots=True)
class RuntimeState:
    runtime: RuntimeSpec
    status: str = 'unknown'
    version: str = ''
    toolchain: str = ''
    diagnostic: str = 'not checked'
    checked_at: str = ''
    _semaphore: asyncio.Semaphore | None = field(default=None, repr=False)

    def as_dict(self) -> dict[str, Any]:
        return {'id': self.runtime.id, 'language': self.runtime.language, 'repository': self.runtime.repository, 'status': self.status, 'version': self.version, 'toolchain': self.toolchain, 'diagnostic': self.diagnostic, 'checked_at': self.checked_at, 'tasks': sorted(self.runtime.tasks)}

@dataclass(frozen=True, slots=True)
class MeshSettings:
    host: str = '127.0.0.1'
    port: int = 8765
    max_parallel: int = 8
    max_pending: int = 128
    default_timeout_ms: int = 30000
    max_timeout_ms: int = 300000
    max_output_bytes: int = 65536
    probe_interval_seconds: int = 30
    probe_timeout_ms: int = 5000

@dataclass(slots=True)
class TaskResult:
    runtime: str
    task: str
    status: str
    exit_code: int | None
    duration_ms: int
    stdout: str
    stderr: str
    truncated: bool = False
    diagnostic: str = ''

    def as_dict(self) -> dict[str, Any]:
        return {'runtime': self.runtime, 'task': self.task, 'status': self.status, 'exit_code': self.exit_code, 'duration_ms': self.duration_ms, 'stdout': self.stdout, 'stderr': self.stderr, 'truncated': self.truncated, 'diagnostic': self.diagnostic}

class RuntimeMesh:

    def __init__(self, settings: MeshSettings, runtimes: list[RuntimeSpec]) -> None:
        try:
            bind_address = ipaddress.ip_address(settings.host)
        except (TypeError, ValueError) as exc:
            raise MeshError('service.host must be a valid loopback IP address') from exc
        if not bind_address.is_loopback:
            raise MeshError('v1 control server must bind to a loopback address')
        if isinstance(settings.port, bool) or not isinstance(settings.port, int) or (not 1 <= settings.port <= 65535):
            raise MeshError('service.port must be between 1 and 65535')
        integer_settings = ((settings.max_parallel, 1, 128, 'service.max_parallel'), (settings.max_pending, 1, 4096, 'service.max_pending'), (settings.default_timeout_ms, 1, 3600000, 'service.default_timeout_ms'), (settings.max_timeout_ms, 1, 3600000, 'service.max_timeout_ms'), (settings.max_output_bytes, 1024, 1048576, 'service.max_output_bytes'), (settings.probe_interval_seconds, 1, 86400, 'service.probe_interval_seconds'), (settings.probe_timeout_ms, 1, 60000, 'service.probe_timeout_ms'))
        for value, minimum, maximum, label in integer_settings:
            if isinstance(value, bool) or not isinstance(value, int) or (not minimum <= value <= maximum):
                raise MeshError(f'{label} must be within {minimum}..{maximum}')
        if settings.max_pending < settings.max_parallel:
            raise MeshError('service.max_pending must be at least max_parallel')
        if settings.default_timeout_ms > settings.max_timeout_ms:
            raise MeshError('service.default_timeout_ms must not exceed max_timeout_ms')
        identifiers = [runtime.id for runtime in runtimes]
        if len(identifiers) != len(set(identifiers)):
            raise MeshError('runtime ids must be unique across all peer manifests')
        self.settings = settings
        self.states = {runtime.id: RuntimeState(runtime=runtime, _semaphore=asyncio.Semaphore(runtime.max_parallel)) for runtime in runtimes}
        self._global_semaphore = asyncio.Semaphore(settings.max_parallel)
        self._pending = 0
        self._pending_lock = asyncio.Lock()
        self._server: asyncio.AbstractServer | None = None
        self._stopping = asyncio.Event()

    @classmethod
    def from_manifest(cls, manifest_path: str | Path, extra_peers: list[str] | None=None) -> 'RuntimeMesh':
        manifest_file = Path(manifest_path).expanduser().resolve()
        raw = _read_json(manifest_file)
        if raw.get('schema') != SCHEMA or raw.get('version') != 1:
            raise MeshError(f'unsupported mesh manifest schema in {manifest_file}')
        service = raw.get('service')
        if not isinstance(service, dict):
            raise MeshError('service must be an object')
        try:
            settings = MeshSettings(host=service.get('host', '127.0.0.1'), port=service.get('port', 8765), max_parallel=service.get('max_parallel', 8), max_pending=service.get('max_pending', 128), default_timeout_ms=service.get('default_timeout_ms', 30000), max_timeout_ms=service.get('max_timeout_ms', 300000), max_output_bytes=service.get('max_output_bytes', 65536), probe_interval_seconds=service.get('probe_interval_seconds', 30), probe_timeout_ms=service.get('probe_timeout_ms', 5000))
        except TypeError as exc:
            raise MeshError(f'invalid service settings: {exc}') from exc
        peer_values = raw.get('peer_manifests', [])
        if not isinstance(peer_values, list) or any((not isinstance(p, str) for p in peer_values)):
            raise MeshError('peer_manifests must be an array of relative paths')
        peer_paths = [(manifest_file.parent.parent / p).resolve() for p in peer_values]
        for extra in extra_peers or []:
            peer_paths.append(Path(extra).expanduser().resolve())
        runtimes: list[RuntimeSpec] = []
        seen_paths: set[Path] = set()
        for peer_path in peer_paths:
            if peer_path in seen_paths:
                continue
            seen_paths.add(peer_path)
            peer = _read_json(peer_path)
            if peer.get('schema') != PEER_SCHEMA or peer.get('version') != 1:
                raise MeshError(f'unsupported peer manifest schema in {peer_path}')
            repo = peer.get('repository')
            if not isinstance(repo, str) or not re.fullmatch('[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+', repo):
                raise MeshError(f'invalid repository identity in {peer_path}')
            peer_root = peer_path.parent.parent.resolve()
            peer_runtimes = peer.get('runtimes')
            if not isinstance(peer_runtimes, list):
                raise MeshError(f'runtimes must be an array in {peer_path}')
            for item in peer_runtimes:
                if not isinstance(item, dict):
                    raise MeshError(f'runtime entries must be objects in {peer_path}')
                local_id = _identifier(item.get('id'), 'runtime.id')
                runtime_id = f"{repo.split('/', 1)[1].lower()}/{local_id}"
                language = item.get('language')
                if not isinstance(language, str) or not language.strip() or len(language) > 80:
                    raise MeshError(f'runtime.language is invalid in {peer_path}')
                probe_values = item.get('probe_any')
                if not isinstance(probe_values, list) or not probe_values:
                    raise MeshError(f'runtime.probe_any must contain at least one argv array in {peer_path}')
                probes = tuple((_argv(command, f'{runtime_id}.probe_any') for command in probe_values))
                max_parallel = item.get('max_parallel', 1)
                if isinstance(max_parallel, bool) or not isinstance(max_parallel, int) or (not 1 <= max_parallel <= 32):
                    raise MeshError(f'{runtime_id}.max_parallel must be within 1..32')
                task_values = item.get('tasks', {})
                if not isinstance(task_values, dict):
                    raise MeshError(f'{runtime_id}.tasks must be an object')
                tasks: dict[str, TaskSpec] = {}
                for task_name, task_value in task_values.items():
                    task_id = _identifier(task_name, 'task id')
                    if not isinstance(task_value, dict):
                        raise MeshError(f'{runtime_id}.{task_id} must be an object')
                    cwd = _safe_relative_path(peer_root, task_value.get('cwd', '.'), f'{runtime_id}.{task_id}.cwd')
                    raw_steps = task_value.get('steps')
                    if raw_steps is None and 'argv' in task_value:
                        raw_steps = [task_value['argv']]
                    if not isinstance(raw_steps, list) or not raw_steps or len(raw_steps) > 16:
                        raise MeshError(f'{runtime_id}.{task_id}.steps must contain 1..16 argv arrays')
                    steps = tuple((_argv(command, f'{runtime_id}.{task_id}.steps') for command in raw_steps))
                    raw_files = task_value.get('files', {})
                    if not isinstance(raw_files, dict) or len(raw_files) > 16:
                        raise MeshError(f'{runtime_id}.{task_id}.files must be an object with at most 16 files')
                    files: dict[str, str] = {}
                    for file_name, content in raw_files.items():
                        if not isinstance(file_name, str) or not file_name or '\\' in file_name or ('\x00' in file_name) or Path(file_name).is_absolute() or any((part in {'', '.', '..'} for part in file_name.split('/'))):
                            raise MeshError(f'{runtime_id}.{task_id} contains an unsafe temporary file name')
                        if not isinstance(content, str) or len(content.encode('utf-8')) > 65536:
                            raise MeshError(f'{runtime_id}.{task_id}.{file_name} must be UTF-8 text up to 65536 bytes')
                        files[file_name] = content
                    source_file = task_value.get('source_file', next(iter(files), ''))
                    if not isinstance(source_file, str) or (source_file and source_file not in files):
                        raise MeshError(f'{runtime_id}.{task_id}.source_file must name one of its temporary files')
                    timeout_ms = task_value.get('timeout_ms', settings.default_timeout_ms)
                    if isinstance(timeout_ms, bool) or not isinstance(timeout_ms, int) or (not 1 <= timeout_ms <= settings.max_timeout_ms):
                        raise MeshError(f'{runtime_id}.{task_id}.timeout_ms is outside service bounds')
                    tasks[task_id] = TaskSpec(task_id, steps, files, source_file, cwd, timeout_ms)
                runtimes.append(RuntimeSpec(id=runtime_id, language=language.strip(), repository=repo, root=peer_root, probes=probes, tasks=tasks, max_parallel=max_parallel))
        if not runtimes:
            raise MeshError('no peer runtimes are registered')
        return cls(settings, runtimes)

    @staticmethod
    def _child_environment() -> dict[str, str]:
        allowed = ('PATH', 'PATHEXT', 'SYSTEMROOT', 'WINDIR', 'HOME', 'USERPROFILE', 'TEMP', 'TMP', 'TMPDIR', 'LANG', 'LC_ALL')
        return {key: value for key, value in os.environ.items() if key in allowed}

    async def _read_capped(self, stream: asyncio.StreamReader, limit: int) -> tuple[bytes, bool]:
        chunks: list[bytes] = []
        kept = 0
        truncated = False
        while True:
            chunk = await stream.read(8192)
            if not chunk:
                break
            remaining = limit - kept
            if remaining > 0:
                part = chunk[:remaining]
                chunks.append(part)
                kept += len(part)
            if len(chunk) > max(remaining, 0):
                truncated = True
        return (b''.join(chunks), truncated)

    async def _run_argv(self, argv: tuple[str, ...], cwd: Path, timeout_ms: int) -> TaskResult:
        started = time.monotonic()
        executable = argv[0]
        if not (Path(executable).is_absolute() and Path(executable).exists()) and shutil.which(executable) is None:
            return TaskResult('', '', 'offline', None, 0, '', '', diagnostic=f'executable not found: {executable}')
        kwargs: dict[str, Any] = {}
        if os.name != 'nt':
            kwargs['start_new_session'] = True
        try:
            process = await asyncio.create_subprocess_exec(*argv, cwd=str(cwd), env=self._child_environment(), stdin=asyncio.subprocess.DEVNULL, stdout=asyncio.subprocess.PIPE, stderr=asyncio.subprocess.PIPE, **kwargs)
        except (OSError, ValueError) as exc:
            return TaskResult('', '', 'error', None, int((time.monotonic() - started) * 1000), '', '', diagnostic=str(exc))
        assert process.stdout is not None and process.stderr is not None
        stdout_task = asyncio.create_task(self._read_capped(process.stdout, self.settings.max_output_bytes))
        stderr_task = asyncio.create_task(self._read_capped(process.stderr, self.settings.max_output_bytes))
        timed_out = False
        try:
            await asyncio.wait_for(process.wait(), timeout=timeout_ms / 1000)
        except asyncio.TimeoutError:
            timed_out = True
            try:
                if os.name != 'nt':
                    os.killpg(process.pid, signal.SIGKILL)
                else:
                    process.kill()
            except (ProcessLookupError, PermissionError):
                pass
            await process.wait()
        except asyncio.CancelledError:
            try:
                if os.name != 'nt':
                    os.killpg(process.pid, signal.SIGKILL)
                else:
                    process.kill()
            except (ProcessLookupError, PermissionError):
                pass
            await process.wait()
            stdout_task.cancel()
            stderr_task.cancel()
            await asyncio.gather(stdout_task, stderr_task, return_exceptions=True)
            raise
        stdout, out_truncated = await stdout_task
        stderr, err_truncated = await stderr_task
        duration = int((time.monotonic() - started) * 1000)
        status = 'timeout' if timed_out else 'ok' if process.returncode == 0 else 'failed'
        return TaskResult(runtime='', task='', status=status, exit_code=process.returncode, duration_ms=duration, stdout=stdout.decode('utf-8', errors='replace'), stderr=stderr.decode('utf-8', errors='replace'), truncated=out_truncated or err_truncated, diagnostic=f'process exceeded {timeout_ms} ms' if timed_out else '')

    async def probe_runtime(self, runtime_id: str) -> dict[str, Any]:
        state = self.states.get(runtime_id)
        if state is None:
            raise MeshError(f'unknown runtime: {runtime_id}')
        async with self._global_semaphore:
            async with state._semaphore:
                result: TaskResult | None = None
                for argv in state.runtime.probes:
                    if shutil.which(argv[0]) is None and (not (Path(argv[0]).is_absolute() and Path(argv[0]).exists())):
                        continue
                    result = await self._run_argv(argv, state.runtime.root, self.settings.probe_timeout_ms)
                    if result.status == 'ok':
                        state.status = 'online'
                        state.toolchain = argv[0]
                        state.version = (result.stdout + result.stderr).strip()[:500]
                        state.diagnostic = ''
                        state.checked_at = _now()
                        return state.as_dict()
                state.status = 'offline'
                state.version = ''
                state.toolchain = ''
                state.diagnostic = '; '.join([f'{argv[0]} unavailable' for argv in state.runtime.probes] if result is None else [result.diagnostic or f'probe failed: {result.status} (exit {result.exit_code})'])
                state.checked_at = _now()
                return state.as_dict()

    async def probe_all(self) -> list[dict[str, Any]]:
        results = await asyncio.gather(*(self.probe_runtime(runtime_id) for runtime_id in self.states))
        return sorted(results, key=lambda item: item['id'])

    async def run_task(self, runtime_id: str, task_id: str) -> dict[str, Any]:
        state = self.states.get(runtime_id)
        if state is None:
            raise MeshError(f'unknown runtime: {runtime_id}')
        task = state.runtime.tasks.get(task_id)
        if task is None:
            raise MeshError(f"unknown task '{task_id}' for runtime '{runtime_id}'")
        if state.status != 'online':
            raise MeshError(f"runtime '{runtime_id}' is not online; probe it first")
        async with self._pending_lock:
            if self._pending >= self.settings.max_pending:
                raise MeshError('mesh backpressure: pending task limit reached')
            self._pending += 1
        try:
            async with self._global_semaphore:
                async with state._semaphore:
                    started = time.monotonic()
                    with tempfile.TemporaryDirectory(prefix='vhs-polyglot-mesh-') as temporary:
                        temporary_root = Path(temporary)
                        file_paths: dict[str, Path] = {}
                        for name, content in task.files.items():
                            target = temporary_root.joinpath(*name.split('/'))
                            target.parent.mkdir(parents=True, exist_ok=True)
                            target.write_text(content, encoding='utf-8', newline='')
                            file_paths[name] = target
                        output_path = temporary_root / ('mesh-output.exe' if os.name == 'nt' else 'mesh-output')
                        replacements = {'{tempdir}': str(temporary_root), '{output}': str(output_path), '{toolchain}': state.toolchain}
                        if task.source_file:
                            replacements['{source}'] = str(file_paths[task.source_file])
                        for name, path in file_paths.items():
                            replacements[f'{{file:{name}}}'] = str(path)
                        output_parts: list[str] = []
                        error_parts: list[str] = []
                        output_size = 0
                        error_size = 0
                        truncated = False
                        final_result: TaskResult | None = None
                        for step in task.steps:
                            remaining_ms = task.timeout_ms - int((time.monotonic() - started) * 1000)
                            if remaining_ms <= 0:
                                final_result = TaskResult(runtime_id, task_id, 'timeout', None, int((time.monotonic() - started) * 1000), '', '', diagnostic=f'task exceeded {task.timeout_ms} ms')
                                break
                            argv = tuple((_replace_placeholders(token, replacements) for token in step))
                            result = await self._run_argv(argv, task.cwd, remaining_ms)
                            result.runtime = runtime_id
                            result.task = task_id
                            if result.stdout:
                                encoded = result.stdout.encode('utf-8', errors='replace')
                                keep = max(self.settings.max_output_bytes - output_size, 0)
                                output_parts.append(encoded[:keep].decode('utf-8', errors='replace'))
                                output_size += min(len(encoded), keep)
                                truncated = truncated or len(encoded) > keep or result.truncated
                            if result.stderr:
                                encoded = result.stderr.encode('utf-8', errors='replace')
                                keep = max(self.settings.max_output_bytes - error_size, 0)
                                error_parts.append(encoded[:keep].decode('utf-8', errors='replace'))
                                error_size += min(len(encoded), keep)
                                truncated = truncated or len(encoded) > keep or result.truncated
                            final_result = result
                            if result.status != 'ok':
                                break
                        if final_result is None:
                            final_result = TaskResult(runtime_id, task_id, 'error', None, 0, '', '', diagnostic='task had no executable steps')
                        final_result.runtime = runtime_id
                        final_result.task = task_id
                        final_result.duration_ms = int((time.monotonic() - started) * 1000)
                        final_result.stdout = ''.join(output_parts)
                        final_result.stderr = ''.join(error_parts)
                        final_result.truncated = truncated
                        return final_result.as_dict()
        finally:
            async with self._pending_lock:
                self._pending -= 1

    async def handle_request(self, request: Any) -> dict[str, Any]:
        if not isinstance(request, dict):
            raise MeshError('request must be a JSON object')
        operation = request.get('op')
        if operation == 'health':
            return {'ok': True, 'service': 'vhs-polyglot-mesh', 'version': 1, 'pending': self._pending, 'runtimes': len(self.states), 'auth_enabled': bool(os.environ.get('VHS_POLYGLOT_MESH_TOKEN'))}
        if operation == 'runtimes':
            return {'ok': True, 'runtimes': [state.as_dict() for state in sorted(self.states.values(), key=lambda value: value.runtime.id)]}
        if operation == 'probe_all':
            return {'ok': True, 'runtimes': await self.probe_all()}
        if operation == 'probe':
            runtime = request.get('runtime')
            if not isinstance(runtime, str):
                raise MeshError('probe requires runtime')
            return {'ok': True, 'runtime': await self.probe_runtime(runtime)}
        if operation == 'run':
            runtime = request.get('runtime')
            task = request.get('task')
            if not isinstance(runtime, str) or not isinstance(task, str):
                raise MeshError('run requires runtime and task strings')
            return {'ok': True, 'result': await self.run_task(runtime, task)}
        if operation == 'run_all':
            task = request.get('task', 'smoke')
            if not isinstance(task, str):
                raise MeshError('run_all.task must be a string')
            selected = [state for state in self.states.values() if task in state.runtime.tasks]
            runnable = [state.runtime.id for state in selected if state.status == 'online']
            results = await asyncio.gather(*(self.run_task(runtime_id, task) for runtime_id in runnable), return_exceptions=True)
            completed = {runtime_id: item if isinstance(item, dict) else {'runtime': runtime_id, 'task': task, 'status': 'error', 'diagnostic': str(item)} for runtime_id, item in zip(runnable, results)}
            items = [completed.get(state.runtime.id, {'runtime': state.runtime.id, 'task': task, 'status': 'offline', 'diagnostic': state.diagnostic or 'toolchain is offline'}) for state in selected]
            counts: dict[str, int] = {}
            for item in items:
                counts[item.get('status', 'unknown')] = counts.get(item.get('status', 'unknown'), 0) + 1
            return {'ok': True, 'task': task, 'summary': counts, 'results': items}
        raise MeshError('unsupported operation; use health, runtimes, probe, probe_all, run or run_all')

    async def _handle_connection(self, reader: asyncio.StreamReader, writer: asyncio.StreamWriter) -> None:
        try:
            while not reader.at_eof():
                try:
                    line = await asyncio.wait_for(reader.readline(), timeout=30)
                except asyncio.TimeoutError:
                    break
                if not line:
                    break
                if len(line) > _MAX_REQUEST_BYTES:
                    response = {'ok': False, 'error': 'request exceeds size limit'}
                else:
                    try:
                        request = json.loads(line.decode('utf-8'))
                        expected_token = os.environ.get('VHS_POLYGLOT_MESH_TOKEN', '')
                        if expected_token:
                            supplied_token = request.get('token') if isinstance(request, dict) else None
                            if not isinstance(supplied_token, str) or not hmac.compare_digest(supplied_token, expected_token):
                                response = {'ok': False, 'error': 'unauthorized'}
                            else:
                                response = await self.handle_request(request)
                        else:
                            response = await self.handle_request(request)
                    except (UnicodeDecodeError, json.JSONDecodeError, MeshError) as exc:
                        response = {'ok': False, 'error': str(exc)}
                    except Exception as exc:
                        response = {'ok': False, 'error': f'internal error: {type(exc).__name__}'}
                writer.write((json.dumps(response, ensure_ascii=False, separators=(',', ':')) + '\n').encode('utf-8'))
                await writer.drain()
        finally:
            writer.close()
            try:
                await writer.wait_closed()
            except OSError:
                pass

    async def _monitor(self) -> None:
        while not self._stopping.is_set():
            try:
                await asyncio.wait_for(self._stopping.wait(), timeout=self.settings.probe_interval_seconds)
            except asyncio.TimeoutError:
                await self.probe_all()

    async def serve(self) -> None:
        self._server = await asyncio.start_server(self._handle_connection, self.settings.host, self.settings.port, limit=_MAX_REQUEST_BYTES + 1)
        monitor = asyncio.create_task(self._monitor(), name='polyglot-mesh-health-monitor')
        await self.probe_all()
        addresses = ', '.join((str(sock.getsockname()) for sock in self._server.sockets or []))
        print(json.dumps({'event': 'mesh_ready', 'addresses': addresses, 'runtimes': len(self.states)}, ensure_ascii=False), flush=True)
        try:
            async with self._server:
                await self._server.serve_forever()
        finally:
            self._stopping.set()
            monitor.cancel()
            try:
                await monitor
            except asyncio.CancelledError:
                pass

def _load_cli() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description='VHS Polyglot Mesh coordinator')
    parser.add_argument('--manifest', default='.vhs/polyglot-mesh.v1.json', help='central mesh manifest')
    parser.add_argument('--peer', action='append', default=[], help='additional peer manifest; may be repeated')
    subparsers = parser.add_subparsers(dest='command', required=True)
    subparsers.add_parser('serve', help='run the always-on loopback coordinator')
    subparsers.add_parser('probe', help='probe all registered language toolchains once')
    subparsers.add_parser('smoke', help='probe toolchains and run every declared smoke task concurrently')
    return parser

async def _run_cli(args: argparse.Namespace) -> int:
    mesh = RuntimeMesh.from_manifest(args.manifest, args.peer)
    if args.command == 'probe':
        print(json.dumps({'runtimes': await mesh.probe_all()}, ensure_ascii=False, indent=2))
        return 0 if all((state.status == 'online' for state in mesh.states.values())) else 1
    if args.command == 'smoke':
        await mesh.probe_all()
        result = await mesh.handle_request({'op': 'run_all', 'task': 'smoke'})
        print(json.dumps(result, ensure_ascii=False, indent=2))
        return 0 if all((item.get('status') == 'ok' for item in result.get('results', []))) else 1
    await mesh.serve()
    return 0

def main(argv: list[str] | None=None) -> int:
    parser = _load_cli()
    args = parser.parse_args(argv)
    try:
        return asyncio.run(_run_cli(args))
    except (MeshError, OSError) as exc:
        print(f'polyglot-mesh: {exc}', file=sys.stderr)
        return 2
if __name__ == '__main__':
    raise SystemExit(main())
