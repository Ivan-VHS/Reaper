# Reaper Local Provider Transport v1

**Protocol:** \`reaper.local-provider-transport.v1\`  
**Native ABI:** \`include/reaper/provider_transport.h\`  
**Implementation:** \`src/provider_transport.c\`  
**Conformance:** \`tests/test_provider_transport.c\`

## Purpose

This ABI is the common request/result boundary between Reaper and a trusted local provider host. Reaper names the provider, operation and contract; the owning repository remains authoritative for the operation itself. The host adapter supplies local IPC (for example, a named pipe or Unix-domain socket), principal authentication, permission decisions, monotonic time, cancellation and provider lifecycle.

The core accepts a host-owned exchange callback only after a separate authorization callback approves the exact request. On POSIX, `src/provider_transport_posix.c` supplies a concrete AF_UNIX stream implementation: it writes the complete request frame, reads the fixed response header and bounded payload, and polls against the same absolute monotonic deadline. The host creates/connects the socket and must authenticate the peer (for example, by checking `SO_PEERCRED`) before exposing the descriptor. The POSIX helper does not choose a path, spawn a process, grant capabilities or load libraries. Callers supply scratch buffers; the core performs no allocation.

## Request envelope

The v1 request frame is a 452-byte fixed header followed by opaque payload bytes. All integer fields use network byte order; all string fields are fixed-width, printable ASCII and zero-padded.

| Byte range | Field |
|---|---|
| 0–3 | Magic \`RPRQ\` |
| 4–5 | Protocol version (1) |
| 6–7 | Flags (must be zero) |
| 8–15 | Request ID |
| 16–19 | Timeout in milliseconds |
| 20–23 | Payload length |
| 24–27 | Maximum response bytes |
| 28–35 | Maximum work units |
| 36–43 | Maximum memory bytes |
| 44–47 | Maximum open handles |
| 48–51 | Required permission bits |
| 52–115 | Provider ID |
| 116–211 | Operation ID |
| 212–307 | Contract ID |
| 308–323 | Contract version |
| 324–387 | Principal ID |
| 388–451 | Capability ID |
| 452 onward | Payload |

The response frame has a 168-byte header followed by result bytes. It includes \`RPRS\`, protocol version, remote status, the matching request ID, payload length, observed work/memory/handle usage, immutable provider revision and a stable error code. Success responses require a lowercase 40- or 64-character source revision. A response with a mismatched request ID, malformed strings, invalid length, missing revision or excessive resource usage is rejected.

## Admission and failure rules

- Unknown permission bits, empty identity fields, unsupported versions and zero request IDs are rejected before host dispatch.
- The trusted host must authorize the principal, capability and requested permission set for every call. A policy denial fails closed.
- Request, response, work, memory, handle and timeout budgets are mandatory and bounded. Maximum payload is 1 MiB; maximum timeout is 60 seconds.
- The host receives an absolute monotonic deadline and is responsible for cancellation and cleanup. If the host returns after that deadline, Reaper reports \`timeout\`; it does not infer that a side effect did not occur.
- Remote failures preserve their stable provider error code. Transport failures, protocol failures, resource violations and timeouts remain distinct statuses.
- Successful transport is not an attestation and does not mark an adapter \`qualified\`. Qualification still requires a trusted, immutable test receipt from the provider's native environment, verified provenance, contract match and passing CI. Reaper's older provider-receipt shape validator alone is insufficient.

## Verification

Run:

\`\`\`sh
cmake -S . -B build/provider-transport -DCMAKE_BUILD_TYPE=Release -DREAPER_BUILD_TESTS=ON
cmake --build build/provider-transport --parallel 2 --target reaper-provider-transport-tests
ctest --test-dir build/provider-transport --output-on-failure -R '^native-reaper-local-provider-(transport|posix-stream)-v1
\`\`\`

The core conformance fixture covers an authorized round trip, denied permissions, malformed identity, missing permissions, invalid timeout, request-size limits, late results, remote errors, mismatched request IDs and provider resource overruns. The POSIX socketpair fixture additionally executes a real full-duplex local stream exchange through the production socket helper. It proves framed local IPC and deadline-aware I/O, but does not authenticate a separately installed provider binary or qualify any DAK/Pytyliki/peer endpoint.

\`\`\`

The core conformance fixture covers an authorized round trip, denied permissions, malformed identity, missing permissions, invalid timeout, request-size limits, late results, remote errors, mismatched request IDs and provider resource overruns. The POSIX socketpair fixture additionally executes a real full-duplex local stream exchange through the production socket helper. It proves framed local IPC and deadline-aware I/O, but does not authenticate a separately installed provider binary or qualify any DAK/Pytyliki/peer endpoint.
