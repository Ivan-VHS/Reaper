# Reaper System Runtime ABI v1

**Status:** native C17 host-dispatch boundary implemented; per-platform syscall adapters and source-language bindings remain separate gates.  
**Scope:** process and thread lifecycle, synchronization, filesystem, clocks, networking, cryptographic services and capability-gated desktop/session calls.  
**Compatibility:** additive ABI; the existing Reaper FFI v1 symbols and the 18-module capability suite remain unchanged.

## Purpose

Reaper exposes a capability-gated host dispatch boundary. A trusted adapter may be supplied by DAK, another host OS, a simulator or a reviewed runtime. Reaper does not issue raw syscalls, map physical memory, load drivers or elevate privilege through this API. The C17 implementation lives in include/reaper/system.h and src/system.c.

## Operation catalogue

The native capability suite has 108 registrations. System Runtime ABI v1 also has a broader declared host-operation surface. This C17 host-dispatch catalogue now exposes 67 stable operations after the additive game-host extension. Catalogue cardinality is API surface, not evidence that a kernel service, driver, real-time callback or Reaper source binding exists for every entry.

| Domain | Operations | Capability |
|---|---|---|
| Process | process.spawn, process.wait, process.signal, process.exit, process.current_id, process.parent_id | PROCESS_CONTROL or PROCESS_INSPECT per operation |
| Thread | thread.spawn, thread.join, thread.detach, thread.yield, thread.sleep, thread.set_priority | THREAD_CONTROL |
| Synchronization | sync.mutex_create, sync.mutex_lock, sync.mutex_unlock, sync.semaphore_post, sync.semaphore_wait, sync.event_signal | SYNC |
| Filesystem | fs.open, fs.read, fs.write, fs.seek, fs.stat, fs.close, fs.sync, fs.sync_directory, fs.atomic_replace | FS_HANDLE, FS_READ or FS_WRITE per operation |
| Clock and timers | clock.monotonic_ns, clock.realtime_ns, timer.create, timer.wait, clock.sleep_until, clock.deadline_after | CLOCK |
| Networking | net.socket_open, net.connect, net.send, net.receive, net.shutdown, net.resolve | NETWORK |
| Cryptography | crypto.random_fill, crypto.sha256, crypto.hmac_sha256, crypto.constant_time_equal, crypto.zeroize, crypto.key_import | CRYPTO |
| Desktop | desktop.output.enumerate, desktop.surface.create, desktop.surface.commit, desktop.window.create, desktop.window.configure, desktop.window.destroy, desktop.window.focus, desktop.input.read, desktop.session.switch, desktop.notification.post | Narrow DESKTOP_* capabilities per operation |
| GPU | gpu.device.enumerate, gpu.resource.create, gpu.resource.destroy, gpu.command.submit, gpu.fence.wait | GPU_INFO, GPU_RESOURCE or GPU_SUBMIT per operation |
| Audio | audio.device.enumerate, audio.stream.open, audio.stream.start, audio.stream.pause, audio.stream.submit, audio.stream.drain, audio.stream.close | AUDIO_DEVICE |

Existing operation IDs remain stable. Desktop operations use additive ID ranges. The exported catalogue functions enumerate all 84 operations.

## Host contract and authority

ReaperSystemHost contains ABI version, structure size, an explicit host-granted capability mask, an opaque context and a dispatch callback. Invocation checks the ABI, known operation, required capability, pointer/length consistency and one MiB I/O ceilings before dispatch. The output length is reset on failure, and over-reported output sizes are rejected.

Desktop capabilities are split by trust boundary. Display topology reads do not imply permission to change display mode. Ordinary GPU operations do not imply GPU reset. Session profile access does not authenticate a user or unlock a session. Input grants are scoped to events routed to an authorized focused surface; they do not grant global input capture. All window, surface, display and GPU handles are host-issued and must be validated against the calling process.

A host should grant the smallest possible mask. Zero grants are valid. There is no implicit grant, global fallback, shell execution, environment-based library search or automatic privilege escalation.

## DABI64 Desktop wire framing

## Effects and least authority

| Capability | Meaning |
|---|---|
| PROCESS_INSPECT | Inspect process identity and wait for an authorized child |
| PROCESS_CONTROL | Spawn, signal or terminate only processes in the adapter's permitted scope |
| THREAD_CONTROL | Create, join, detach or schedule threads within host policy |
| SYNC | Create and operate synchronization objects owned by the calling runtime |
| FS_HANDLE | Open, seek, inspect or close adapter-approved file handles |
| FS_READ | Read bytes from an already authorized file handle |
| FS_WRITE | Write bytes to an already authorized file handle |
| CLOCK | Read clocks and wait on adapter-managed timers/deadlines |
| NETWORK | Resolve names and open/use network endpoints allowed by host policy |
| CRYPTO | Use host entropy and cryptographic services |
| DESKTOP_DISPLAY_READ | Enumerate output IDs and read bounded display metadata |
| DESKTOP_WINDOW_CREATE | Request creation of a window owned by the calling app identity |
| DESKTOP_WINDOW_CONTROL | Configure, focus or destroy only windows owned by the caller or explicitly delegated to it |
| DESKTOP_SURFACE_PRESENT | Create an app-owned surface and submit a bounded present/commit request |
| DESKTOP_INPUT_READ | Read input events already routed to the caller's focused seat/window; never read global raw input |
| DESKTOP_SESSION_CONTROL | Request workspace/session transitions allowed by the session policy |
| DESKTOP_NOTIFICATION_POST | Post user notifications; does not confer trusted/system notification priority |
| GPU_INFO | Enumerate approved GPU devices and read bounded capability metadata |
| GPU_RESOURCE | Create/destroy caller-owned GPU resources through the trusted adapter |
| GPU_SUBMIT | Submit bounded command batches and wait on caller-owned fences; never reset a device |
| AUDIO_DEVICE | Enumerate and operate the caller's granted audio-device streams |

A host should grant the smallest possible mask. A zero mask is valid. There is no implicit grant, global fallback, shell execution, environment-based library search or automatic privilege escalation.

## Safety rules

1. Process creation receives structured argument data from the platform adapter; it must not turn a string into an implicit shell command. process.exit must be scoped to the Reaper task/process, never the host desktop or supervisor.
2. Filesystem adapters should expose directory-rooted or handle-relative operations. They must reject path traversal, symlink escapes and access outside the granted root.
3. File handles, process IDs, thread IDs, sockets, mutexes and timers are opaque host-owned values. Adapters must reject stale, forged, cross-process or wrong-kind handles.
4. Network access is denied unless NETWORK is granted. The adapter applies endpoint policy, bounded DNS, connection and I/O timeouts, and maximum message sizes.
5. crypto.random_fill must use a cryptographically secure host source. It must fail closed; it must never silently substitute a time-seeded PRNG.
6. Key material must not be copied into logs or diagnostics. Adapters define key lifetime and zeroization guarantees. A successful crypto.zeroize is a host contract, not a guarantee made by ordinary C memset.
7. GPU enumeration, resource operations and command submission are separate capabilities. Handles are opaque, generation-qualified and process-owned; the host validates resource sizes, command buffers, queue ownership and fence lifetime. No GPU reset or driver control is exposed.
8. Audio stream operations are host-dispatched descriptors. The host owns the real-time callback, device clock, period scheduling, underrun/overrun recovery and device close. Reaper must not block a real-time callback or pass unbounded PCM buffers.
9. fs.sync must not report success until the adapter's documented durability boundary is reached. fs.sync_directory is required when the storage platform needs directory metadata durability after replacement. fs.atomic_replace must be handle/root scoped and atomic on the selected volume.
10. The system ABI does not grant MMIO, DMA, IRQ, port I/O, firmware flashing or driver installation. Those remain separate hardware/driver capabilities and trusted platform operations.

## Game GPU, audio and durable-storage host operations

The GPU operation IDs provide a narrow adapter boundary for device enumeration, caller-owned resource lifecycle, command submission and fence waits. Actual graphics API state, command validation, synchronization and presentation remain in a target-qualified GPU adapter; desktop surface presentation continues through desktop.surface.commit. No GPU operation grants reset, clock tuning or driver installation.

Audio operations describe device enumeration and stream lifecycle. The platform owns the real-time callback, sample conversion and actual device I/O. Reaper submits bounded period descriptors with a stream generation and monotonically increasing sequence; the host rejects stale handles, unsupported formats, oversized periods and deadline-invalid work.

Durable storage adds fs.sync, fs.sync_directory and fs.atomic_replace. A successful write is not a durable commit. Reaper's snapshot protocol must wait for file sync, atomic replacement and any required directory sync before publishing a committed generation. The host defines the actual power-loss durability guarantee.

## Desktop and window-system calls

The desktop operations are an additive, capability-gated request surface for a native DAK desktop host or a reviewed host adapter. They do not make a hosted Reaper process a window manager and do not grant direct access to a framebuffer, GPU device, keyboard controller or raw input stream.

- Output enumeration returns stable output identities, logical/physical bounds, scale, transform and supported presentation modes. The caller receives metadata only.
- Surface creation binds an opaque surface handle to the authenticated caller identity, output generation, dimensions, pixel format and a declared memory quota. The platform validates multiplication, stride, buffer ownership and generation.
- Surface commit submits a bounded buffer/generation/region request. The host validates ownership, damage rectangles and presentation state before committing.
- Window creation assigns a host-owned window identity. Configuration, focus and destruction operate only on a window owned by the caller or covered by an explicit delegation grant; title and geometry are data, never commands.
- Input read returns only events routed by the input service to the caller's currently eligible focus target. It must not expose global keyboard/mouse capture.
- Session switch is a request evaluated by the Reaper session policy and the native session manager. It does not directly change user identity or terminate arbitrary processes.
- Notification post permits ordinary notifications. The broker reserves system origin, system priority and protected surfaces for native trusted services.

All operation payloads are bounded, versioned records. The host must reject unknown required schema versions, stale generations, replayed sequence numbers, cross-client handles and incomplete state transitions. DABI64 wire layouts and the DAK IPC envelope are defined by the DAK repository and are not inferred from this operation catalogue. A capability name in Reaper is a preflight boundary; actual access control remains the responsibility of the native host and kernel.
8. Callbacks are synchronous and must not retain caller-owned buffers. Long-running operations need adapter-defined cancellation/deadline payloads and bounded completion semantics.

## Language and compiler boundary

This release provides the host operation catalogue and DABI64 desktop message validators. It does not claim the current parser, reference runtime or scalar AOT compiler can type-check or lower all operations directly. Source-level effect, ownership, handle-lifetime and typed payload bindings remain a separate compiler gate.

## Build and verification

    cmake -S . -B build -DREAPER_BUILD_TESTS=ON
    cmake --build build --parallel
    ctest --test-dir build --output-on-failure

The native-system-abi test covers catalogue cardinality and lookup, ABI/version/size checks, unknown capability rejection, desktop operation lookup, per-operation desktop capability denial before host dispatch, pointer/length validation, one MiB bounds, successful bounded dispatch, host failure and over-reported output lengths. It also checks the additive GPU, audio and durable-filesystem operation IDs and verifies that missing capability grants are rejected before host dispatch. Tests use a fake adapter; they do not invoke real processes, open files, access networks or manipulate devices.

## Adoption gates

- DAK: implement IPC and policy-enforcing adapters over real kernel services; derive sender identity from kernel task state; keep display administration, global input, session administration and GPU reset off by default.
- Pytyliki and OPlague: request only window/shell capabilities needed by their native utility panels; keep hardware inventory, driver and package evidence read-only.
- VentuSample: use window, compositor-surface and focused-input services only; audio-device access is separate.

Each adopter needs adapter tests and cross-repository checks before describing a service as available on its platform.
