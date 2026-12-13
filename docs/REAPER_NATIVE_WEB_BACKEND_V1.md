# Reaper Native Web Backend v1

**Owner:** Reaper language and backend contracts  
**Implementation slice:** C17 HTTP/1.1 request-line parser + Reaper route/feature registry  
**Current server:** existing explicitly started loopback compatibility host

## Scope and language ownership

This increment translates the supplied PHP-backend workload vocabulary into native Reaper concepts without adding PHP or another general-purpose implementation language. Reaper owns route meaning, API contracts, capability declarations, application policy and orchestration. C17 provides the bounded low-level request-line primitive; target-specific OS/native mechanisms remain subject to the repository's Pytyliki and platform-host ownership contracts.

The versioned Reaper source registry is `backend/web.v1.rpr`. It records the current six local API routes, required authentication/capability, request-body budgets and feature maturity. `include/reaper/http_request.h` and `src/http_request.c` implement one narrow native leaf: allocation-free parsing of an HTTP/1.1 request line with bounded method/target storage and structured errors.

## Feature maturity

| Area | Current state | Meaning |
|---|---|---|
| HTTP request-line parsing | `native_c17` | Implemented and unit-tested; not a full HTTP server. |
| Route registry and capability names | `reaper_contract` | Executable Reaper-language contract and validation. |
| Loopback transport, bearer auth, SQLite idempotency, bounded worker pool, metrics | `compatibility` | Existing optional Python compatibility backend; not native AOT. |
| Middleware composition, streaming body decoder, JWT/OAuth, SQL prepared adapters, content cache, scheduler, WebSockets, webhooks, safe uploads | `specified` | Not yet implemented or promoted. |
| OpenAPI and local deployment profile | `reaper_contract` | Existing API description and loopback-only startup policy. |

The broad PHP ecosystem also includes framework ecosystems, CMS/e-commerce stacks, payment gateways, GraphQL, cloud/serverless hosting and distributed clusters. Those are not silently treated as implemented Reaper capabilities. Each future area needs a concrete Reaper-language API, typed/effect contract, native or trusted-host adapter, conformance tests, resource budgets and migration evidence. No new Python backend implementation is introduced in this increment. The Python runtime remains the existing compatibility reference and test harness; removing it requires a separately verified native CLI/runtime parity gate.

## Security and runtime invariants

- The existing backend binds only to a numeric loopback address and is started explicitly.
- No public listener, LAN exposure or cluster semantics are added by this contract.
- Health routes reveal liveness/readiness; all other current routes require bearer auth and a named capability.
- Runtime execution remains disabled unless explicitly enabled by the compatibility host. Resource limits do not make the interpreter an OS sandbox.
- A Reaper declaration never issues a capability. The host/OS remains the authority issuer.
- Body, header, queue, connection, worker, output and execution limits remain explicit and bounded.
- The native parser is a request-line leaf only; it is not yet wired into the current Python transport.

## NEXT-10 rolling horizon

1. **Baseline and ownership** — Verified: route/API, backend compatibility host, OPlague manifest boundary and Reaper workstream contracts were inspected.
2. **Native parser slice** — Verified locally: C17 request-line parser, stable diagnostics, no allocation, boundary and malformed-input tests.
3. **Reaper contract registry** — Added: `backend/web.v1.rpr`; Reaper interpreter/CI verification remains required before promotion.
4. **Build integration** — Added to the CMake graph and native test target; CI is the acceptance gate for configured project builds.
5. **OPlague audit bundle** — Added as static OPLAG + JSON with deny-by-default policy; OPLAG CLI verification remains to be run in the repository environment.
6. **Native transport integration** — Future: connect a verified socket/HTTP framing layer to the Reaper request contract without widening loopback policy.
7. **Native auth and capability enforcement** — Future: host-issued capability handles, token verification and negative cross-entry-point tests.
8. **Native durable storage** — Future: prepared SQL, transactions, idempotency and recovery adapter with concurrency tests.
9. **Jobs, streaming and integrations** — Future: bounded scheduler, cancellation/backpressure, WebSocket and webhook adapters behind independent contracts.
10. **Compatibility retirement and AOT proof** — Future: differential parity, native executable artifact, target ABI tests and evidence-based removal of Python compatibility modules.

### Known / inferred / unknown

- **Known:** Reaper owns the language and backend contracts; current server is loopback-only Python compatibility code; native C17 project targets and unit-test conventions already exist.
- **Inferred:** a phased native migration is safer than a broad rewrite because route, auth, storage and scheduling semantics have separate state and trust boundaries.
- **Unknown:** whether every existing Python backend behavior has a native equivalent and whether the full Reaper compiler can emit, link and execute the complete service without Python. No such parity or AOT claim is made in this increment.
