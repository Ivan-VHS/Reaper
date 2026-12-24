# Reaper Native Web Runtime v1

**HTTP host:** C17 socket server  
**Database:** existing Reaper SQLite C ABI facade  
**Application ABI:** versioned native module (`reaper_web_native_app_v1`)  
**Python dependency in serving process:** none  
**Default listener:** 127.0.0.1:8080

## What is native in this release

The native host accepts bounded HTTP/1.1 connections, parses request heads with Reaper's allocation-free C17 parser, dispatches route patterns to a versioned application ABI, and writes length-framed HTTP responses. The serving executable is a C17 binary and does not import or start Python.

Application modules are compiled native C shared modules which implement the Reaper Web ABI. The ABI owns route contracts, request/response buffers, authentication flags, application lifecycle callbacks and database/session access. Each app handler gets an explicit request context and bounded response buffer. The server caps workers, request body size, response size, headers and socket idle/send timeouts. One request is served per connection; chunked transfer encoding, `Expect: 100-continue` and compressed request bodies are rejected until their bounded decoders are implemented.

**Important language boundary:** this native ABI is a working native application target, not proof that arbitrary `.rpr` source can yet be compiled directly into an application module. Reaper's general native AOT pipeline still lacks complete module import, C ABI/opaque-handle, ownership/cleanup and runtime parity for this web surface. The existing `.rpr` web runtime remains the reference language frontend; use the C ABI module target for Python-free serving today. Do not label an unqualified `.rpr` program as a native module.

## Native build

Install CMake 3.16+, a C17 compiler, SQLite development headers/library and a platform threading library. From the repository root:

~~~sh
cmake -S . -B build/native-web \
  -DREAPER_ENABLE_SQLITE=ON \
  -DREAPER_BUILD_TESTS=ON \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build/native-web --parallel \
  --target reaper-web-native reaper-web-native-example reaper-web-native-tests reaper-database-tests
ctest --test-dir build/native-web --output-on-failure \
  -R 'native-(database|web-runtime-sessions-and-sockets|http-request-line-and-head)'
build/native-web/reaper-web-native --version
~~~

When SQLite development files are not installed, CMake leaves the wider Reaper build usable and disables the optional `reaper_std_database` and native web targets. A deployment build must set `REAPER_ENABLE_SQLITE=ON` and verify that `reaper-web-native` is produced.

## Application ABI

An application exports one symbol:

~~~c
const ReaperWebNativeApp *reaper_web_native_app_v1(void);
~~~

The descriptor carries `abi_version`, a name, an immutable route array, `initialize`/`shutdown` lifecycle callbacks and application data. A route is a method, path pattern, handler, flags and per-route body limit. Supported route patterns use literal path segments and `{name}` parameters. The host validates the descriptor and rejects duplicate method/path pairs, unknown flags, unsupported methods and malformed parameter declarations.

`examples/native_web_app.c` is a complete sample module. It contains a health route, a parameterized route, a persistent session endpoint, and a transactional SQLite counter. Build output `reaper-web-example` is a loadable C module; the service executable loads it through the ABI entry point.

A native handler can call `reaper_web_native_db_open`, use Reaper's prepared-statement and transaction API, and close its connection before returning. The database facade remains the single owner of SQL semantics; web code must bind values rather than interpolate user input into SQL.

## Database and persistent sessions

CMake exposes the existing facade as `reaper_std_database` when SQLite is present. The native web host uses the same `ReaperDb` API for application data and a reserved `reaper_web_sessions` table. SQLite is initialized in WAL mode at startup; request connections use a busy timeout and `synchronous=NORMAL`. Connection handles are opened per handler operation so the facade's connection bookkeeping is not shared between worker threads.

Session IDs contain 256 bits of operating-system CSPRNG output, encoded as 64 lowercase hexadecimal characters. Session records store an opaque application-owned UTF-8 JSON payload with creation, update and expiry timestamps. Expired rows are removed periodically by the server. Cookie attributes are `HttpOnly`, `SameSite=Strict`, `Path=/`, bounded `Max-Age` and optional `Secure`.

The host does not trust a cookie simply because its ID is syntactically valid. `session_load` marks the request session as validated only after an unexpired database row is read; `session_save` rotates any missing, expired or unvalidated ID. This blocks basic session-fixation reuse. Applications must call `session_load` before updating an existing session and before destroying it at logout. Destruction only deletes a server-side row after the current request has loaded and validated that session. Keep authentication state in the payload, rotate IDs at login and clear/destroy them at logout. The host cookie is not a substitute for CSRF tokens on state-changing browser routes.

### Backup and restore

The Compose deployment includes a backup sidecar. It waits for the database to exist, creates a consistent SQLite online backup once per day, runs `PRAGMA integrity_check` on the copy, keeps the last 14 days and retries failures after 15 minutes. On a systemd host, install `sqlite3`, copy `deploy/native-web/backup.sh` to `/usr/local/libexec/reaper-web-native-backup`, then enable `reaper-web-native-backup.timer`. Verify a backup by running `sqlite3 BACKUP.sqlite3 'PRAGMA integrity_check;'` and expecting `ok`.

Local backups reside on the same host/volume as the primary database. Configure encrypted off-host replication (object storage, a separate backup host or another controlled destination) to protect against disk, host or account loss. Restore by stopping the service, copying a verified backup into the database path with the service owner, and starting the service again.


## Run locally

~~~sh
mkdir -p var
export REAPER_WEB_BEARER_TOKEN="$(openssl rand -hex 32)"
build/native-web/reaper-web-native \
  --app build/native-web/reaper-web-example.so \
  --database var/reaper-web.sqlite3 \
  --bind 127.0.0.1 --port 8080 --workers 8 --cookie-secure
~~~

On platforms where CMake adds a module suffix, use the generated filename in place of the Linux `.so` name. Browse `/healthz`, `/hello/Reaper` and `/session`. `POST /api/counter` requires `Authorization: Bearer $REAPER_WEB_BEARER_TOKEN`.

## Deployment profiles

### Docker Compose + Caddy

`deploy/native-web/compose.yml` builds the C17 host without installing Python in the runtime image. Caddy is the only service publishing ports 80/443. The app is attached to an internal-only Docker network with a fixed Caddy peer address; the native host binds that private interface only when the peer CIDR allowlist is explicitly supplied. TLS terminates at Caddy and the host sets `Secure` on session cookies. SQLite lives on a named volume.

Copy `deploy/native-web/.env.example` to `deploy/native-web/.env`, set a real DNS name and a high-entropy bearer token, then run the explicit environment-file command below:

~~~sh
docker compose --env-file deploy/native-web/.env -f deploy/native-web/compose.yml up --build -d
~~~

Point the domain's DNS A/AAAA records at the deployment host. Caddy obtains and renews certificates for the configured hostname. Do not publish the native app port or attach untrusted containers to the private network.

### systemd + local TLS reverse proxy

Install the binary, shared library and app module beneath `/opt/reaper-web`, create `/var/lib/reaper-web` owned by the service user, and place secrets in `/etc/reaper-web-native.env` with mode `0600`. Install `deploy/native-web/systemd/reaper-web-native.service`; it binds to loopback only. A separately managed Caddy/Nginx service terminates TLS and reverse-proxies to `127.0.0.1:8080`. The sample unit enables filesystem, privilege and syscall hardening.

## Security model and operational limits

- Only trusted, locally installed native application modules are loaded. A native module is executable code and is not a sandbox.
- The default listener is loopback. A non-loopback bind requires an explicit private trusted-proxy CIDR; only loopback peers and peers within that allowlist are accepted. Use an isolated network with a single reverse-proxy peer.
- TLS, certificate lifecycle, DNS, external rate limiting, WAF policy and public ingress are deployment-proxy responsibilities.
- The server does not trust `X-Forwarded-For` for access decisions; peer admission is based on the socket peer address.
- Bearer tokens are host-owned, length-bounded secrets. Store them in the process environment or a secret manager; do not embed them in app modules or images.
- SQLite is a single-node durable store. It is not a distributed database or a substitute for tested backup/restore. Back up the database consistently, including its WAL state (use SQLite's online backup mechanism or stop the service cleanly).
- Request bodies use `Content-Length`; duplicate framing/security headers, transfer encoding, compressed bodies and unsupported expectations fail closed.
- The C ABI uses explicit ownership and callbacks but is not an OS sandbox. Do not load untrusted app modules.

## Feature maturity

| Capability | v1 |
|---|---|
| C17 TCP HTTP/1.1 host, loopback defaults, bounded workers | Implemented |
| Reaper HTTP request-head parser | Integrated |
| Versioned native application module ABI and lifecycle | Implemented |
| Route dispatch, method matching and path parameters | Implemented |
| Host bearer authentication | Implemented |
| Reaper SQLite facade and prepared statements | Existing facade, now wired into CMake/native host |
| Persistent sessions, cookie lifecycle and expiry cleanup | Implemented |
| SQLite transactions for application operations | Available through the existing facade; shown in example |
| CMake install targets and Linux systemd/Docker profiles | Added |
| CI native build/test and container publish workflow | Added; execution must be confirmed on GitHub |
| `.rpr` to native web module AOT parity | Not yet qualified |
| TLS in the C server itself, HTTP/2, chunked requests, multipart, WebSocket, distributed SQL | Not included |

The host is suitable for controlled, single-node deployments behind a maintained TLS reverse proxy after the branch's native CI checks pass. Do not infer production certification from the ABI or a local smoke test alone.
