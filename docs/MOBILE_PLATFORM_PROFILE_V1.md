# Mobile Platform Profile v1

## Product boundary

Reaper's mobile direction is a local language-service client plus a small, safe language tooling surface. The existing mobile backend is a loopback-only service and bounded tokenizer; it is not a native Android/iOS client, compiler service or source-execution sandbox.

## Verified implementation baseline

- `mobile/backend/server.py` exposes health, capabilities and `language.tokenize`.
- The backend binds only to loopback and rejects public-network binding.
- `runtime_v1.py` validates JSON payloads, request size, paths and atomic writes.
- `test_runtime_v1.py` covers request validation, path confinement and loopback policy.
- No native mobile client or store package is present.

## Strengthening priorities

1. Run the mobile backend security/contract tests in regular CI.
2. Keep tokenization bounded and separate from compilation/execution.
3. Use a native Android/iOS client that owns process lifecycle; never expose an unauthenticated LAN listener.
4. Define explicit request/response schemas, cancellation, maximum source size and version negotiation.
5. Use document-provider scoped access; never scan user storage.
6. Keep language diagnostics and source maps deterministic and accessible on narrow displays.
7. Add lifecycle, timeout, memory and permission tests before introducing a native host.

## Build and release gates

- Backend: Python standard-library tests and malformed-request/security fixtures.
- Client: Android/iOS lifecycle and localhost transport tests; a platform-specific secure bridge if direct process hosting is unavailable.
- Candidate: real device install, tokenize round-trip, cancellation and process restart tests.
- Release: signed app packages, secure transport review, SBOM, provenance and supported-operation matrix.

## Not claimed

The existing backend does not compile or execute arbitrary Reaper source. A loopback server is not a mobile app.
