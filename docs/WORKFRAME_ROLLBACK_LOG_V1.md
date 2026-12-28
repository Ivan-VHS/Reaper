# Reaper Workframe Rollback Log v1

Status: implemented native journal and callback-driven rollback reference engine.

The level-3 rollback log records completed Workframe bridge steps and their
registered compensation hooks. It is intended for a single writer per
`run_id`; the Workframe host owns the exclusive journal lock, bridge isolation,
lock-file loading and the actual undo adapters. The native library validates
the durable journal before invoking any hook.

## Binary format

All integers are little-endian. The file header is exactly 64 bytes:

| Offset | Size | Field |
|---:|---:|---|
| `0x00` | 8 | `WFRL 00 01 00 00` magic/version |
| `0x08` | 8 | epoch |
| `0x10` | 8 | run ID (non-zero) |
| `0x18` | 4 | flags (reserved by v1) |
| `0x1c` | 32 | `tensor_digest` copied from the locked plan |
| `0x3c` | 4 | CRC32C over the preceding 60 bytes |

The v1 producer supplies the 32-byte BLAKE3-256 `tensor_digest` from the
validated `workframe.lock`. The rollback library treats it as an opaque digest
and compares all 32 bytes before reading or changing state. It does not claim
to calculate BLAKE3 itself. The record-chain integrity digest uses the
repository's existing SHA-256 implementation, with the domain
`REAPER/WFRL/1/CHAIN`; CRC32C is used for fast framing and torn-write checks.

Each record has a fixed 32-byte header followed by `payload_len` bytes and zero
padding to the next 64-byte file offset. Since the file header is 64 bytes,
every record starts on a 64-byte boundary. Its header fields are `seq:u32`,
`kind:u16`, `topo_depth:u16`, `step_hash:u64`, `undo_ref_id:u64`,
`payload_len:u32`, and `record_crc32c:u32`. The CRC is calculated over the
32-byte header with its CRC field zeroed, followed by the payload; zero padding
is checked separately. The full aligned record block is added to the SHA-256
chain. A completed append is flushed and synchronized before the writer
returns success.

`COMPENSATE_OK` and `COMPENSATE_FAIL` carry a four-byte little-endian
`target_seq` payload. This explicit reference is required to identify exactly
which committed operation was compensated; `undo_ref_id` identifies the hook,
not the operation instance. `ISOLATION_BOUNDARY` (kind 7) is a zero-payload
marker emitted by the Workframe planner at a declared domain boundary.

The 64-byte terminal trailer contains `WFRLCM1\0`, a `COMMIT`/`ABORT` marker,
the last sequence, the SHA-256 chain digest, trailer CRC32C, and twelve zero
reserved bytes. A terminal trailer is immutable. A complete record with a bad
CRC is corruption, not a discardable tail. Only an incomplete final header,
record body, or trailer is treated as a torn tail; replay validates the full
prefix, drops only that incomplete suffix, then resumes at the last validated
64-byte boundary.

## Replay rules

1. Compare the complete `tensor_digest` before any undo hook is called.
2. Validate header CRC, record sequence, record CRC, zero padding, semantic
   `STEP_ENTER` → `STEP_COMMIT` / `STEP_FAIL` relationships, compensation
   targets, and the chain digest when a trailer exists.
3. A completed step must have a prior `STEP_ENTER` with the same
   `(step_hash, topo_depth, undo_ref_id)`. Malformed or ambiguous lifecycles
   fail closed.
4. On an explicit failure, compensate every committed step before the first
   `STEP_FAIL` and after the preceding `ISOLATION_BOUNDARY`; topology depth
   controls ordering, not eligibility. A process-restart replay without a `STEP_FAIL` uses
   the latest isolation boundary and recovers all later committed steps.
5. Order work by descending `topo_depth`, then descending `seq` for a stable
   tie-break. Never cross the most recent isolation boundary.
6. Skip a target that already has `COMPENSATE_OK`. The undo adapter must make
   `(run_id, target_seq)` an atomic, durable idempotency key. This closes the
   crash window after an external effect commits but before its `COMPENSATE_OK`
   record reaches disk. `undo_ref_id` alone is not a sufficient dedupe key.
7. Resolve each hook budget from `workframe.lock` through the budget resolver.
   The host undo adapter receives that budget and must enforce a deadline for
   its own operation; an arbitrary in-process C callback cannot safely be
   force-killed by the journal library.
8. If an undo reports failure or budget exhaustion, append
   `COMPENSATE_FAIL` when possible, quarantine that bridge, seal the epoch as
   aborted, set `needs_manual_review`, and report escalation to `epoch - 1`.
   A restart reads the durable failure record and returns quarantine again.

The rollback entry point expects an exclusively owned seekable stream opened
as `r+b`. It verifies and indexes the full bounded journal before calling
hooks. V1 bounds replay to 65,536 records, 16 MiB per payload and 128 MiB total
payload. A host must keep the stream exclusive for the duration of replay.

## Native API and CLI

`include/reaper/workframe_rollback.h` exposes the writer, reader, status codes,
undo callback and per-hook budget resolver. The native API is the execution
boundary: bridge/DB/RT adapters register `undo_ref_id` implementations and
perform their transactionally deduplicated compensation.

`wf-cli log dump FILE --only-compensations --canonical` exports the validated
prefix as deterministic JSONL. `wf-cli log verify FILE --tensor-digest HEX64`
checks the journal against the exact lock digest. The CLI does not invent or
execute generic undo hooks; runtime rollback is invoked by the Workframe host
with its registered adapters.

## CI acceptance coverage

The `native-workframe-rollback-v1` and `workframe-rollback-contract` checks
cover reverse topology, replay dedupe after an external side effect, skipping
an already logged compensation, a truncated 11-byte tail, quarantine and
manual-review persistence, digest mismatch with zero side effects, isolation
boundaries, 50 seed-independent canonical replay runs, and rejection of a
record CRC mismatch. `native-crc32c-v1` also checks the standard
`123456789 → e3069283` Castagnoli vector.
