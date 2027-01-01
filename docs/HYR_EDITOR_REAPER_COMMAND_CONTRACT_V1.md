# Reaper ↔ HopeYouRise editor command contract v1

**Task:** 2027-01-01-hyr-zig-native-profile  
**Authority:** Reaper owns semantic validation; HopeYouRise owns scene execution.

## Boundary

The C# editor sends editor-only scene operations through the versioned HYR C ABI. Reaper is the policy authority for deterministic game commands and authoring semantics. The Reaper policy module validates command envelopes; it does not call the native library or acquire OS/device capabilities.

The editor bridge is not a second gameplay runtime. It only exposes scene/document operations over the existing C17 world. Future Reaper-to-editor command dispatch must pass validated, versioned commands and must not bypass the generation-qualified handle checks in HYR.

## Version 1 command envelope

The Reaper source file applications/hope_you_rise/editor_bridge_policy.rpr validates a ten-field list:

1. schema string: hope-you-rise.editor-command/v1;
2. verb: scene.new, entity.create, entity.select, entity.delete or entity.transform;
3. non-zero world_id;
4. entity slot index;
5. entity generation;
6–7. signed Q16.16 X/Y values;
8–10. unsigned command-specific arguments.

The current policy bounds sprite dimensions to 4096 pixels and simulation tick rates to 30–240 Hz. Entity-select/delete/transform commands require a non-zero generation. A document reset must change world_id; a scene load must be transactional and also retire every prior handle.

## Required rejection behavior

- Unknown schema or verb: reject before execution.
- Invalid integer range, negative sprite extent or zero entity generation: reject.
- World identity mismatch or stale generation: let the native boundary reject; never remap a stale handle to a new entity.
- Scene payload too large or malformed: reject atomically; the live document remains unchanged.
- Audio/device/window/file-system request in a game command: reject. Those effects belong to VentuSample or Duck host services.
- Rendering requests must remain presentation-only and must not advance the authoritative simulation tick.

## Acceptance

The Reaper policy must accept valid command shapes and reject bad schema, unknown verb, out-of-range dimensions, stale-generation marker and invalid tick rate. The HYR native bridge test separately verifies ABI version, entity lifecycle, transform history, save/load, render output and world-id rotation. Policy checks and C ABI tests are complementary evidence; neither substitutes for the other.

## Deterministic runtime expansion boundary

The C17 runtime now exposes bounded input, fighting-game, AI, particle, camera and system-scheduling APIs. Reaper policy remains a validation/semantic layer around those native APIs:

- `HyrInputFrame` is a normalized result of host event processing. Reaper may validate command admission and game-specific motion windows, but it does not poll devices.
- `HyrCombatWorld` is a reusable combat primitive. Reaper/game policy owns legal move transitions, game rules, meter/round decisions and final hit adjudication for each consuming game.
- `HyrAIPlanner` returns a command mask only. The consuming game revalidates it through the same command path used for player input.
- Particle and camera output are presentation-only and cannot alter authoritative match state.
- The system graph orders native phases and resource conflicts; it does not grant a Reaper module permission to dispatch threads, open devices or cross host capabilities.

Native C tests validate memory bounds and deterministic behavior. Reaper conformance tests must independently validate policy semantics; neither test family substitutes for the other.
