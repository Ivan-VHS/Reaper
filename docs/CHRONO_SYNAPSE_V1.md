# CHRONO-SYNAPSE v1.0.0-FINAL

**Product contract:** vhs.chrono-synapse.v1  
**Application owner:** Reaper  
**Native transform owner:** Pytyliki  
**Platform host owner:** DAK  
**Audio and DSP boundary:** VentuSample  
**Status:** cross-repository foundation; not a released or feature-complete executable.

## Purpose

CHRONO-SYNAPSE is a local, consent-gated sensor and interaction-metadata resonator for desktop and mobile. It maps bounded timing and motion features into a transient dependency graph and a prepared pulse representation. The intended product does not upload raw input, behavioral traces, audio or sensor data. Cloud processing and telemetry are outside the contract.

The term *cognitive entropy* in this product means a derived signal statistic over explicitly admitted interaction metadata. It is not a psychological, medical or diagnostic assessment.

## Ownership and dependency direction

| Layer | Owner | Responsibility |
|---|---|---|
| Admission policy, session rules, graph semantics | Reaper | Consent, app scope, retention, pairing and output policy |
| Fixed-point transforms | Pytyliki | Bounded period quantization, Q15 EMA/smoothstep, phase and node fusion |
| Platform adapters and lifecycle | DAK | Desktop/mobile capture, capability grants, user controls, local session lifecycle |
| Audio transport and DSP | VentuSample | Prepared graph handoff, fixed-capacity transport and offline sonification boundary |

Reaper's active source grammar remains authoritative. The current Stream/Flow language profile is proposal-only: this feature does not add flow, stream, entry or @release syntax to the compiler. The policy demonstration uses the supported .rpr surface. A future Flow grammar requires its own versioned parser, typed lowering and conformance acceptance.

## Event contract

The native metadata packet is defined by pytyliki.chrono-synapse-native.v1. It carries a monotonic timestamp, cadence, bounded Q15 entropy and a device mask. Pytyliki now contains a standalone allocation-free C17 implementation in `src/chrono_synapse.c` and the matching Reaper `.rpr` reference functions; a shared canonical vector checks node ID, weight, swing and cluster hash. Admitted platform signals may include interaction intervals, scroll intervals, acceleration magnitude and angular-velocity magnitude.

The packet must never contain key codes, typed text, clipboard contents, raw pointer coordinates, screen content, location, contacts or microphone data. Sensor values are reduced to bounded features before entering the graph. The node and cluster values use a 32-bit FNV-1a grouping hash only; it is non-cryptographic and must not be treated as a user or device identity, authentication proof or security secret.

## Capture policy

1. Collection is disabled until the user explicitly starts a named session.
2. Desktop capture is scoped to the DAK Qt application event loop. The initial adapter records only monotonic intervals for key-press, wheel and mouse-button event types. System-wide keyboard/cursor hooks are not part of v1; no text, key codes, modifiers, wheel deltas or raw coordinates are read or recorded.
3. Mobile accelerometer and gyroscope access is opt-in and foreground-scoped. App touch/scroll timing must be supplied by the first-party surface; no global gesture or accessibility-service capture is implied.
4. The host holds a bounded in-memory working set. Durable retention requires a separate versioned contract, explicit retention choice and a tested deletion path.
5. Stopping the session unregisters platform listeners, invalidates session handles and clears ephemeral buffers.
6. Unknown sensor state, stale timestamps, malformed values and unsupported providers fail closed; unknown is never interpreted as zero.

## Desktop/mobile synchronization

The intended transport is a locally paired, mutually authenticated and encrypted QUIC channel over UDP with per-session capabilities, replay protection, sequence bounds and peer revocation. UDP multicast alone is not authentication or encryption and is not an acceptable peer trust boundary. The peer bridge must be disabled until pairing, key lifecycle, anti-replay behavior, packet limits and offline reconnection semantics have passing tests.

## Graph and signal processing

Pytyliki's C17 API and Reaper reference define matching bounded Q15 operations for:
- strict packet validation and monotonic period rejection;
- Q15 EMA and inverted smoothstep weighting;
- cadence-derived swing offsets in a fixed range;
- deterministic node and cluster mixing;
- 65/35 desktop/mobile node fusion with a bounded phase-lock gain.

The pure transform layer has no sensor, clock, storage, network, UI, haptic or audio-device effects. The C17 API and Reaper reference are source-complete for the initial fixed-point contract; the new C17 CMake/CTest and Reaper reference steps are pending CI execution. Do not describe source presence or a parity vector as proof of target allocator behavior, end-to-end latency or platform integration.

## Audio and haptics

VentuSample remains an offline-first DSP workstation. The existing fixed-capacity SPSC transport is a useful primitive, but it is not a live audio engine or a hard real-time scheduler. Audio callback work must be preallocated, bounded and lock-free; graph preparation, logging, reconfiguration and memory reclamation stay on control/worker threads. DAK owns haptics and platform feedback. Neither live acoustic pulses nor haptic output are claimed implemented by this foundation.

## Delivery gates

| Capability | Current status | Required evidence |
|---|---|---|
| Reaper consent and capability policy | Foundation source added | Run parser/compiler smoke fixtures and policy conformance |
| Pytyliki fixed-point transforms | C17 native library, Reaper reference and shared exact vector added | C17 build/CTest, Reaper runtime checks and per-target allocator/latency profiling |
| Android accelerometer/gyroscope collector | Initial foreground-only collector and UI added in DAK; device verification pending | Android unit/device tests, lifecycle and allocation profiling |
| Desktop input timing adapter | Initial DAK Qt adapter and explicit consent control added; CI/device verification pending | Qt event-loop scope, metadata-only interval tests and Windows/Linux/macOS conformance |
| Authenticated QUIC peer bridge | Not implemented | Pairing, authentication, replay, revocation and offline tests |
| Native octagonal graph renderer | Not implemented | DAK UI integration and performance evidence |
| Live audio/haptic pulse | Not implemented | VentuSample RT boundary proof and DAK haptic conformance |
| Signed desktop/mobile builds | Not implemented | Target CI, signing, SBOM, checksums and reproducible build evidence |

## Build and release truth

The proposed @release, reaper-cli check --strict-flows, Windows executable and Android APK commands are not accepted as working build commands in the current repositories. DAK Android currently documents Gradle/NDK-based debug builds; the product-specific release pipeline and signing gates must be verified separately. No v1.0.0 installer, APK, EXE or signed artifact is created by these source and contract changes.

## Acceptance policy

The release label 1.0.0-FINAL identifies the requested product contract version, not implementation maturity. The product remains foundation/partial until every required platform, privacy, networking, runtime, audio and release gate above is evidenced. This document is the source of truth for that distinction.
