# Reaper Native Web Backend v1

The original v1 foundation delivered the Reaper route contract and a C17 HTTP request-line parser. The broader application runtime is now documented in [Reaper Web Runtime v1](REAPER_WEB_RUNTIME_V1.md).

## Current implementation boundary

- backend/web.v1.rpr remains the source of truth for the web backend route and feature catalog.
- reaper/web_runtime.py hosts trusted Reaper .rpr applications over bounded HTTP/1.1 on numeric loopback addresses.
- reaper/stdlib/web.rpr provides Reaper response constructors for HTML, text, JSON, redirects and templates.
- include/reaper/http_request.h and src/http_request.c provide allocation-free request-line and request-head parsing in C17.
- The compatibility host is not a native socket server and the C parser is not yet wired into that host. No native AOT or PHP-source compatibility claim is made.

## Feature maturity

| Area | State | Meaning |
|---|---|---|
| HTTP/1.1 request-line and request-head parsing | native_c17 | Bounded, allocation-free parser with malformed-input, ambiguity and body-budget rejection. |
| Reaper route registry | reaper_contract | Executable .rpr contract and unique route/feature validation. |
| Reaper application runtime and route dispatch | compatibility | Trusted .rpr handlers hosted by the Python reference runtime. |
| Templates and static assets | compatibility | Confined filesystem roots, bounded UTF-8 reads and escaped template values. |
| Bearer and host capability gates | compatibility | Host-configured token and explicit host capability admission. |
| Database/session/auth-provider/queue/WebSocket/upload integrations | specified | Separate APIs, adapters and conformance work remain required. |

## Security invariants

- Only numeric IPv4/IPv6 loopback addresses are accepted; there is no public or LAN listener.
- The application code is trusted input. Request bodies are parsed as data and never executed as code.
- Application imports are constrained to the project root and packaged Reaper standard library.
- FFI is disabled in request handlers. Request, response, template, static-asset, interpreter and worker budgets are bounded.
- Transfer-Encoding is rejected until a bounded chunk decoder exists. Duplicate Host/Content-Length/security-sensitive headers are rejected.
- A route may request bearer authentication or a capability, but only the host can supply the token or grant the capability.
- Resource budgets are not an OS sandbox. Do not execute untrusted application source.

See [Reaper Web Runtime v1](REAPER_WEB_RUNTIME_V1.md) for the application contract, commands and explicit feature gaps.
