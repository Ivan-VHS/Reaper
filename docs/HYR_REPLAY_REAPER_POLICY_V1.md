# HopeYouRise replay policy — Reaper v1

## Ownership

HYR owns the bounded binary replay envelope, byte validation and in-memory encode/decode. Reaper owns the version compatibility decision and the meaning/admission of game commands. The consuming game owns move/action tables, match state, balance and authoritative transitions. Duck (host) owns explicit file selection, bounded file I/O and access controls.

A syntactically valid replay is not automatically compatible with the current game. Compatibility requires exact game, HYR runtime, Reaper policy and tick-rate matches.

## Revision admission

Reaper's \`hyr_replay_policy_metadata_valid\` checks:
- tick rate is a supported integer and matches the active deterministic profile;
- game revision matches the consumer;
- HYR runtime revision matches the linked runtime;
- Reaper policy revision matches the active command rules;
- seed, world ID, initial tick and initial state digest are within the supported integer bounds.

Unknown or missing revisions fail closed. A migration, when later introduced, must be explicit, versioned and tested; it must not reinterpret an older command under new combat rules.

## Frame admission

The policy's frame descriptor is \`[tick, sequence, player_id, buttons, axis_x, axis_y]\`. It checks:
- player ID is one of the eight currently reserved input slots;
- tick follows the initial tick;
- frame order is increasing by \`(tick, player_id)\`;
- per-player sequence numbers are strictly increasing;
- button masks fit the v1 unsigned 32-bit range;
- each axis fits signed 16-bit range.

The policy does not assign semantic meaning to button bits. Potreby or another consuming game must validate commands through its own rules.

## Checkpoints and integrity

Checkpoint ticks must be strictly after the initial tick and strictly increase. The state digest is a non-cryptographic divergence detector. CRC32 detects accidental byte corruption only. The Reaper policy exposes a negative conformance helper to ensure CRC success is never treated as peer identity, file authorship, authentication or anti-cheat proof.

## Verification

\`tests/hope_you_rise_replay_policy.rpr\` covers compatible and incompatible revisions, tick-rate mismatch, missing policy revision, valid input frame extrema, duplicate player/tick, decreasing tick, invalid player slot, repeated sequence, checkpoint ordering, the CRC/authentication boundary and count limits.

This module is a policy validator. It does not access files, network, OS capabilities or renderer/audio devices, and it does not independently run a replay.