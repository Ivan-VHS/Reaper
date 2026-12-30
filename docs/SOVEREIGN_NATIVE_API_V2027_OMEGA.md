# Sovereign Native API v2027.Ω — Reaper implementation baseline

This document binds the proposal RPR v2027.Ω to the code that exists in this
repository. It is an implementation ledger, not a declaration that the entire
proposed ~850-symbol surface is already live.

## First executable slice

The first conformance slice covers two caller-owned resources:

1. The arena_forge, arena_alloc, and arena_reset operations are represented by
   ReaperArena in include/reaper/memory.h and src/memory.c. The conformance
   test uses reaper_arena_init and caller-owned storage, so this path does
   not allocate from the host heap. Secure teardown is available through
   reaper_arena_destroy_secure; it wipes the used range but does not return
   caller-owned pages to the OS.
2. The reusable ReaperGraphicsBootstrap API in
   include/reaper/graphics_bootstrap.h and src/graphics_bootstrap.c allocates
   the renderer's surface and scratch buffers from the supplied ReaperArena,
   initializes ReaperGraphicsRenderer, and clears the surface. It performs
   no host-heap allocation and rolls back partial allocation on failure.

The integration test allocates the surface and renderer scratch from one
ReaperArena, renders a deterministic rectangle, checks the resulting pixels,
verifies that rendering did not advance the arena, rejects malformed geometry,
and securely releases the bootstrap allocation. Teardown is LIFO and refuses
   to rewind the arena while later allocations are still live.

## API-family mapping and maturity

| Proposed family | Current Reaper boundary | Current status |
|---|---|---|
| arena_* | ReaperArena explicit bounded allocator | Implemented as an arena primitive; purge/OS page release is not a one-to-one mapping |
| mem_forge / raw page permissions | No Reaper-owned OS page mapper | Requires a platform/OS adapter |
| mem_seal, mem_unseal, mem_probe | Read-only memory views are available; page protection is not | Not equivalent; do not claim implemented |
| ui_* | CPU ReaperGraphicsRenderer plus retained ReaperUiScene | Native rendering/layout primitives implemented; not the complete proposed immediate-mode context ABI |
| sched_*, io_*, net_* | Versioned ReaperSystemHost operations and capability checks | Host-dispatched; behavior depends on the selected adapter |
| tool_* | Existing compiler/runtime diagnostics and profiling facilities | Partial; each operation needs its own executable contract |
| tensor_* / infer_* | Separate compute/runtime modules and host/device boundaries | Do not infer model loading or GPU/NPU inference from tensor validation alone |
| consensus_*, dist_*, flow_* | No complete runtime implementation established by this slice | Contract/planned until implementation and conformance evidence exist |
| crypto_*, txn_*, audit_* | Capability-gated host operations and separate integrity utilities | Not a FIPS-certified cryptographic module, ACID ledger, or immutable compliance system by declaration |

The general ReaperSystemHost ABI in include/reaper/system.h has its own
version, operation catalogue, capability grants, and bounded input/output
buffers. The separate system-runtime catalogue (operations 111–130) provides
preflight validation and maturity metadata; its authorization result is not
proof that an operation can be dispatched. Neither registry silently grants
kernel privileges.

## Contract corrections that remain mandatory

- Secure reset in the current arena wipes the used range with zeroes. The
  proposal's 0xDEADBEEF fill pattern is not a secure erase and is not adopted
  as one.
- The software renderer is a CPU renderer. GPU execution, font discovery,
  window-system integration, and compositor presentation belong to explicit
  providers/adapters.
- A host callback's successful return does not establish atomic filesystem
  writes, durable media flush, exactly-once delivery, deterministic model
  inference, or cryptographic certification. Those guarantees need adapter
  contracts and target-specific tests.

## Conformance command

Configure with REAPER_BUILD_TESTS=ON, then build and run the
native-sovereign-api-bootstrap-v1 CTest target. The test is deliberately
small: it establishes a real memory-to-renderer vertical slice without
promoting the other API families.
