# NEXT-10: Native Reaper web backend

**Task:** translate the PHP-backend workload inventory into Reaper-owned backend contracts and native implementation slices.  
**Primary owner:** Reaper language engineering.  
**Supporting implementation:** C17 request parser.  
**Consumer:** OPlague static audit bundle only.

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect repository ownership, current API and runtime. | Read workstream maps, AGENTS, backend API and host code. | Avoid crossing into OPlague's static-only role. | High | Verified |
| 2 | Define the first native vertical slice. | A bounded request-line parser can be tested without socket authority. | Do not describe the parser as a complete server. | High | Verified |
| 3 | Implement C17 request-line parser. | Strict-warning build and positive/negative/boundary tests. | Reject non-origin targets and malformed escapes. | High | Verified locally |
| 4 | Publish Reaper-language route and maturity registry. | Interpreter contract test plus route uniqueness/capability assertions. | Syntax/runtime support must be checked in CI. | Medium | Added; CI pending |
| 5 | Add CMake build and test wiring. | C17 target, installed header/library and CTest registration. | CMake configuration/build remains CI gate. | High | Added; CI pending |
| 6 | Add OPlague static audit bundle. | OPLAG manifest references all JSON files; network/native loading remain denied. | Existing OPLAG CLI check not available in this working runtime. | High | Added; repository check pending |
| 7 | Bind native transport to route registry. | Full HTTP framing tests, loopback-only socket integration and shutdown/backpressure tests. | Keep transport isolated from parser and policy. | Medium | Predicted |
| 8 | Replace compatibility authentication and storage. | Host-issued capabilities, token verification, prepared SQL and transaction parity. | Preserve SQLite/idempotency behavior while migrating. | Medium | Predicted |
| 9 | Add native jobs, streaming and integration modules. | Bounded scheduler, cancellation, WebSocket/webhook conformance and load tests. | Do not introduce distributed semantics without a separate contract. | Medium | Predicted |
| 10 | Prove compatibility retirement and AOT delivery. | Differential corpus, compiler/linker output, target ABI tests, reproducible release and no-Python runtime test. | Keep Python oracle until parity is independently established. | Low | Predicted |

## Known / inferred / unknown

- **Known:** Reaper owns backend language semantics and route policy. The current API host is loopback-only and implemented as a compatibility backend. The first native primitive is deliberately smaller than a complete HTTP stack.
- **Inferred:** route registry, transport, identity, storage and worker scheduling can be migrated independently when their contracts and test oracles are explicit.
- **Unknown:** the total parity surface of the current host, native compiler coverage for all required language features, and platform-specific networking/storage behavior.
