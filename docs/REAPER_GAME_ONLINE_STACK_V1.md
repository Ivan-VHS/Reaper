# Reaper Unified Game Online Stack v1

**Contract:** `reaper.game-online/v1`  
**Owner:** Reaper game-engine domain  
**Source:** `backend/game_online_stack.rpr`  
**Fixture:** `tests/game_online_stack.rpr`

## Decision

The engine has one canonical online orchestration contract. Existing focused modules remain the implementation owners for their bounded policies; the new facade composes them and gives the runtime one versioned session lifecycle and one admission path.

Online is an engine capability. Individual games consume the engine's optional host-backed service and do not own sockets, cryptography, replay windows, rollback queues or transport code. Offline games continue to run without requesting NETWORK or CRYPTO.

## Unified ownership

| Concern | Canonical implementation | Unified layer's role |
|---|---|---|
| Transport profile, packet envelope, replay window, capped retry | `backend/game_network_stack.rpr` | Session and packet admission |
| HMAC request/result, opaque key handle, nonce format | `backend/game_crypto_auth.rpr` | Bind authentication to session, peer and sequence |
| Fixed ticks, replay records, rollback capacity, snapshot envelope | `backend/game_engine_logic.rpr` | Match online input/snapshot data to simulation bounds |
| Durable snapshot transaction and recovery | `backend/game_durable_store.rpr` | Enforce commit gate before publication |
| OS socket, crypto, clock and filesystem operations | Reaper System Runtime host | Actual capability-gated I/O; never run by pure policy functions |
| World simulation and deterministic state | HYR | Authoritative fixed-step engine state |
| Session/window/process/device authority | Duck/platform host | Platform lifecycle and capability grants |

## Canonical data contracts

### Online profile

`[schema, transport_profile, tick_hz, input_delay, rollback_window, rollback_capacity, max_entities, max_peers, snapshot_interval_ticks, max_snapshot_bytes, opaque_key_handle]`

The nested transport profile retains the existing `reaper.game-network/v1` schema. Profile admission checks transport bounds, tick rate, rollback capacity, entity/peer ceilings, snapshot size and an opaque key handle. It remains valid during setup; packet admission is separately gated on an established transport.

### Session

`[schema, session_id, local_peer, remote_peer, world_generation, state, last_local_send_sequence, seen_remote_sequences, highest_remote_sequence, local_tick, last_remote_tick, last_remote_input_sequence, last_nonce]`

The unified lifecycle is:

`created → resolving → connecting → authenticating → synchronizing → ready`

A ready session may enter `reconnecting`, then resolve or authenticate again. Every terminal/error path goes through `closing` or `failed`; a closed session cannot silently become live again.

### Handshake and packet binding

The handshake carries the negotiated protocol version, tick rate, world generation, nonce and opaque key handle. An authenticated packet is admitted only when:

1. Its session and sender match the active remote peer.
2. Its packet envelope fits the established transport profile.
3. The HMAC request binds the same session, peer, sequence, payload size, digest and key generation.
4. The trusted crypto host result verifies that exact request.
5. Its acknowledgement and tick remain within local sequence/tick bounds.
6. Its sequence is accepted by the bounded replay window, whose seen/highest values are stored in the canonical session record. The session receive operation returns the updated record atomically so a caller cannot reset replay protection by supplying a fresh window.

A digest-shaped string is not proof of authentication. Only a trusted host crypto result can satisfy the authentication gate.

### Input, rollback and snapshots

Remote input batches use ordered `[sequence, tick, input_code]` events and must identify the current session, peer and world generation. Events outside the configured rollback horizon are rejected. Rollback capacity must cover the configured input delay and rollback window.

Snapshots are bounded by the profile's entity and byte limits and must fall within the retained rollback horizon. Durable publication delegates to the existing ordered store protocol: write, data sync, atomic replacement, directory sync, then commit. A checksum does not authenticate a snapshot.

## Host boundary

The unified module is pure Reaper policy. It does not open sockets, resolve DNS, implement UDP/TCP, perform HMAC, create a matchmaking service, run a relay, persist files, or grant capabilities. The System Runtime already declares the network/crypto operations and capability gate; a concrete platform provider still needs target qualification, transport fuzzing, loss/reorder testing, HMAC vectors, key-isolation tests and RTT/jitter measurements.

Required capabilities are split by effect, not bundled into an ambient grant:

- `NETWORK` for endpoint resolution and socket I/O.
- `CRYPTO` for entropy, HMAC, constant-time comparison, key import and zeroization.
- `CLOCK` for monotonic deadlines and timeout enforcement.
- `FS_WRITE` only for explicit durable snapshot commits.

No network capability is requested by default. The game engine remains usable offline and a game opts into online service through the engine host.

## Verification

Run the focused fixture on both reference execution paths:

```sh
python -m reaper tests/game_online_stack.rpr
python -m reaper --engine vm tests/game_online_stack.rpr
```

The fixture covers profile bounds, state transitions, protocol negotiation, packet/authentication binding, replay rejection, cross-session rejection, remote input ordering, rollback horizon and reconnect backoff. This is source-level policy evidence, not proof of a live internet service or platform transport conformance.
