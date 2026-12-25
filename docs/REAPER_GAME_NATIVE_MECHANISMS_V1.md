# Reaper Game Native Mechanisms v1

**Contract:** reaper.game-native-mechanisms/v1  
**Owner of gameplay semantics:** Reaper (.rpr)  
**Host ABI:** Reaper System Runtime ABI v1  
**Main conformance fixture:** tests/game_native_mechanisms.rpr  
**Native dispatch regression:** tests/test_system.c

## 1. Scope and implementation truth

This increment adds a runnable Reaper source-level physics solver and request/response contracts for GPU, audio devices, focused system input, network sessions, HMAC authentication and durable snapshot commits. It also extends the native C17 System Runtime host-dispatch catalogue with separate GPU/audio capabilities and explicit durable-file operations.

The Reaper modules do not acquire ambient device or OS access. C17 dispatch entries validate ABI shape, capability grants, pointer/length bounds and host return lengths before calling the supplied adapter. The current C regression uses a deterministic fake adapter. Therefore these changes establish a native dispatch boundary and executable Reaper-side behavior, not proof that a particular Vulkan/D3D/Metal device, WASAPI/CoreAudio/ALSA endpoint, kernel input driver, socket stack, key store or power-loss-safe filesystem is installed and working.

## 2. Full bounded 2D solver — Reaper implementation

Source: backend/game_physics_solver.rpr.

The solver's supported body model is a fixed-point oriented rectangle rigid body. Each 19-field body record contains a stable slot identity and generation, center position, linear velocity, angular velocity, force/torque accumulators, inverse mass/inertia, half extents, unit local-X axis, restitution, friction and static/dynamic mode.

Implemented algorithm stages:

1. Reject malformed bodies, duplicate IDs, invalid generations, non-normalized axes, out-of-range fixed-point values and oversized worlds.
2. Integrate forces, gravity, linear velocity, position, torque and angular velocity at one authoritative fixed simulation tick. Re-normalize the orientation axis after rotation.
3. Run oriented-box SAT over the two local axes of each body. Reject separated pairs and select the least-penetrating axis with deterministic tie-breaking.
4. Construct a bounded contact point from opposing support points and compute contact-point relative velocity including angular motion.
5. Solve the normal impulse using inverse mass and rotational effective mass; apply the lesser restitution coefficient.
6. Recompute tangent velocity and apply Coulomb friction clamped by the friction coefficient and normal impulse.
7. Apply an 80% positional correction outside a fixed penetration slop, weighted by inverse mass.
8. Repeat the pair solver for four deterministic iterations in stable body-index order and emit first-pass contact evidence.

Numeric model: signed Q16.16 integer values. The integer square-root helper uses a bounded binary search. No floating-point host math is required for the source solver.

Boundaries: v1 solves 2D oriented rectangles with translational and angular response. It does not yet implement arbitrary convex polygons, circles as rigid-body shapes, joints, continuous collision detection, fluid/soft-body dynamics, 3D, broad-phase spatial trees or a cross-platform lockstep certificate. The earlier game_logic AABB/circle helpers remain shape-specific overlap predicates, not extra solver shapes.

## 3. GPU renderer request path

Source: backend/game_gpu.rpr.  
Native operations: gpu.device.enumerate, gpu.resource.create, gpu.resource.destroy, gpu.command.submit, gpu.fence.wait. Surface publication continues through desktop.surface.commit.

Reaper validates device generations and feature flags, resource identity/size/format/usage/state, frame dimensions and presentation mode, command ordering, command/resource references, byte budgets and fence lifecycle. GPU reset, driver installation and clock manipulation are not exposed. The native host must still validate each resource against the caller process, target adapter and live device generation and execute the command stream.

## 4. Audio device path

Source: backend/game_audio_device.rpr.  
Native operations: audio.device.enumerate and audio.stream.open/start/pause/submit/drain/close.

Reaper validates device identity, sample rate, channel count, sample format, period size, buffer capacity, stream generation, monotonic period sequence and in-flight queue budget. The host owns device enumeration, real-time callbacks, clocking, DMA, underrun/overrun recovery, sample conversion and actual output. Reaper source does not run a deadline-sensitive audio callback. Creative DSP and offline rendering remain outside this device adapter boundary.

## 5. System input

Source: backend/game_input_service.rpr.  
Native operation: desktop.input.read under DESKTOP_INPUT_READ.

Input events are routed to an authenticated focused surface handle. The Reaper module validates event type, code, timestamp, sequence and focus generation; applies key/button down/up changes; and clears held state when focus is lost. Global keyboard/mouse capture is deliberately unsupported.

## 6. Network session and replay policy

The engine-level lifecycle, packet/authentication binding, canonical replay state, remote input admission, rollback horizon and durable snapshot gate are composed by [Unified Game Online Stack v1](REAPER_GAME_ONLINE_STACK_V1.md). The focused modules below remain the policy owners; the facade does not replace their host providers.

Source: backend/game_network_stack.rpr.  
Native operations: net.socket_open, net.resolve, net.connect, net.send, net.receive and net.shutdown under NETWORK.

Reaper validates endpoint profiles, finite timeouts, packet size, session and peer identity fields, message type, sequence/tick ranges, authentication-tag shape, and a bounded sliding replay window. Retry delays are finite and capped. The host remains responsible for DNS policy, socket lifetime, transport deadlines, endpoint filtering, packet I/O and authenticated channel establishment.

## 7. Cryptographic authentication

Source: backend/game_crypto_auth.rpr.  
Native operations: crypto.random_fill, crypto.hmac_sha256, crypto.constant_time_equal, crypto.key_import and crypto.zeroize under CRYPTO.

Reaper only handles opaque key slot/generation handles, session/peer/sequence context and a fixed SHA-256 HMAC tag envelope. A verified host result must be bound to the exact request context. Secret key bytes never enter Reaper records or logs. No custom hash, pseudo-random nonce generator or timing-sensitive equality implementation is used as a substitute for the host cryptographic provider.

## 8. Durable snapshot protocol

Source: backend/game_durable_store.rpr.  
Native operations: fs.write, fs.sync, fs.atomic_replace and fs.sync_directory under FS_WRITE.

Allowed commit order is: new -> prepared -> written -> data_synced -> replaced -> directory_synced -> committed. The old durable generation remains authoritative until the new file has been synced, atomically replaced and the containing directory has reached the host's required durability boundary. Retries require a stable idempotency token and monotonically increasing generation. Recovery distinguishes a previous durable generation from an uncommitted staging file and refuses ambiguous states.

A write acknowledgement or checksum alone is not a durable commit. Power-loss durability is only as strong as the actual filesystem adapter, storage device and documented flush semantics.

## 9. Native host-dispatch extension

The C17 operation registry grows from 52 to 67 operations. New capabilities are separate: GPU_INFO, GPU_RESOURCE, GPU_SUBMIT and AUDIO_DEVICE. The filesystem gains fs.sync, fs.sync_directory and fs.atomic_replace. Each operation uses the existing ReaperSystemHost callback and is denied before host dispatch when its capability is absent. The API exposes no GPU reset capability.

Regression: tests/test_system.c checks operation lookup/cardinality and successful/denied dispatch using a fake host callback. It does not qualify a physical platform adapter.

## 10. Verification

Run the Reaper fixture on the tree-walk interpreter and bytecode VM:

```sh
python -m reaper tests/game_native_mechanisms.rpr
python -m reaper --engine vm tests/game_native_mechanisms.rpr
```

Run the native host ABI test through the repository CMake test configuration:

```sh
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build -R native-system-abi --output-on-failure
```

The fixture verifies pure Reaper behavior and request contracts. Native dispatch tests verify catalogue and pre-dispatch capability gates only. Actual hardware and platform adapter qualification remains separate.

## 11. Next real-target gates

- GPU: bind a DAK/Pytyliki adapter to a target API, validate command/resource ownership, execute render conformance scenes, test device loss and report frame-time percentiles.
- Audio: bind a platform stream backend, measure callback deadlines and underruns under load, verify pause/drain/close and device hot-unplug.
- Input: integrate the focused input broker and test focus changes, keyboard layouts, controller hotplug and event timestamp ordering.
- Network: provide an authenticated transport adapter, fuzz framing, inject loss/reordering/replay and measure rollback latency under actual RTT/jitter.
- Crypto: verify key-provider isolation, entropy source, HMAC test vectors, constant-time compare and zeroization on each supported host.
- Storage: crash-inject between WAL write, file sync, atomic replace and directory sync; prove recovery chooses only a durable generation.
- Physics: expand shape coverage only with deterministic reference vectors; add convergence, stress and cross-target fixed-point replay tests.