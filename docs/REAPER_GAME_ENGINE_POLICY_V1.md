# Reaper Game Engine Policy v1

**Contract:** reaper.game-engine-policy/v1  
**DAK command contract:** dak.game-engine-command.v1  
**Owner:** Reaper  
**Status:** pure policy helpers and differential tests submitted; CI evidence pending

## Purpose

This library provides reusable Reaper-side validation for commands sent to a bounded DAK user-space game runtime. It does not implement a renderer, physics solver, device driver, process manager or privileged host adapter.

DAK owns the native runtime and public command schema. Reaper owns semantic admission and deterministic policy decisions. Pytyliki owns privileged scheduling, memory, interrupts, DMA/IOMMU and device execution.

## Public operations

- game_engine_integer_between — rejects booleans, fractional values and values outside an explicit integer range.
- game_engine_q16_valid — validates signed Q16.16 storage values.
- game_engine_entity_handle_valid — validates bounded slot index and nonzero generation.
- game_engine_command_valid — checks the normalized command tuple, expected world generation, operation and payload shape.
- game_engine_command_batch_valid — checks bounded batch size, strictly increasing sequence and nondecreasing tick index.
- game_engine_profile_valid — checks tick rate, substep, backlog and frame-delta ceilings.
- game_engine_advance_admissible — rejects oversized elapsed frames and invalid backlog values.
- game_engine_world_generation_advance — requires a strictly increasing world generation.

The normalized tuple is:

    [schema, world_generation, sequence, tick_index, operation, entity, payload]

Commands are data, not permission. DAK revalidates every handle, range and lifecycle transition before mutating its runtime state.

## Supported operation shapes

| Operation | Entity | Payload |
|---|---|---|
| entity.create | nothing | empty list |
| entity.destroy | [index, generation] | empty list |
| transform.set | [index, generation] | five signed int32 Q16.16 values |
| velocity.set | [index, generation] | two signed int32 Q16.16 values |
| sprite.set | [index, generation] | [asset_id, tint_argb, layer] |
| audio.emit | [index, generation] | [asset_id, volume_permille, pan_permille, loop] |

## Verification

tests/test_game_engine_runtime.py executes the same policy source on the tree-walk runtime and bytecode VM. It covers valid command variants, cross-world commands, invalid sequence, unknown operations, fixed-point bounds, audio bounds, tick regression and profile/backpressure admission.

No new parser keyword, Semantic Core form, IR opcode or native device intrinsic is introduced.
