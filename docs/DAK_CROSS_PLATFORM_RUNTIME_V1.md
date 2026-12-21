# Duck cross-platform desktop and mobile policy runtime v1

**Status:** Reaper reference-runtime and VM policy slice; native OS integration is not claimed.  
**Language:** Reaper source (.rpr).  
**Visual system:** MORA Light / MORA Dark.  
**Target architecture:** Duck owns native kernel and device behavior; Reaper owns portable policy logic.

## Purpose

This increment converts the existing desktop and mobile contract direction into executable Reaper modules with a shared policy layer. It is an OS-facing application/session policy component, not a replacement kernel, display server, input driver, mobile framework or native frontend renderer.

The modules are:

- targets/DAK/ui_contract_v1.rpr — shared MORA theme, surface descriptor, input sequence and user-consent validation.
- targets/DAK/desktop_shell_v1.rpr — desktop profile, session lifecycle, output/window validation, focus ownership and focused input routing.
- targets/DAK/mobile_shell_v1.rpr — mobile profile, orientation normalization, application lifecycle, foreground touch routing and consent delegation.
- examples/dak_cross_platform_shell.rpr — executable integration fixture shared by the tree-walk reference runtime and bytecode VM.
- tests/test_dak_cross_platform_shell.py — runner-level conformance checks.

## Contract boundaries

### Reaper owns

- deterministic validation of versioned descriptors;
- desktop and mobile session/application lifecycle policy;
- window and viewport geometry constraints;
- focus ownership and monotonic event sequencing;
- surface metadata and explicit memory-budget validation;
- user-consent scope, identity and expiry decisions;
- portable policy code and its tree-walk/VM conformance fixtures;
- responsive presentation decisions shared through the MORA Light / MORA Dark visual identity.

### Duck native platform owns

- bootloader handoff, kernel entry and privilege transitions;
- memory mapping, page tables, scheduling and IPC execution;
- syscall dispatch and kernel-side pointer validation;
- process creation, termination and resource enforcement;
- GPU/display compositing, physical input, touch controllers and sensors;
- VFS, networking, audio, camera, microphone, power and radios;
- portal implementation, native permission prompts and consent persistence;
- signed drivers, firmware loading, secure boot and hardware isolation.

A positive Reaper policy result is not an authorization token. The native provider must revalidate caller identity, handles, memory ranges, generation, permissions and current device state. A Reaper module cannot grant itself a capability or perform a privileged operation.

## Shared descriptor rules

- Every public descriptor has a versioned schema identifier and fixed field order.
- Unknown schema identifiers, malformed field counts and unsupported enum values fail closed.
- Surfaces accept RGBA8/BGRA8 metadata only, use checked bounds, constrain dimensions to 16,384 pixels and enforce the caller's byte budget.
- Input events require a strictly increasing sequence number and an explicit target.
- Portal decisions require an exact caller, target and scope match, explicit allow decision, non-revoked grant and unexpired logical deadline.
- No function reads ambient time, device state, files, the network or process-global input.

## MORA presentation policy

The MORA module computes a deterministic responsive layout descriptor from platform kind, logical viewport, density, theme, motion preference and accessibility scale. It selects compact/medium/wide desktop layouts, compact/medium/expanded mobile layouts, column count and navigation presentation. It also validates safe-area insets. The result is a layout decision only; no pixels are drawn and no GPU surface is allocated by Reaper.

## Desktop policy

Desktop profiles constrain layout mode, MORA theme, display scale, workspace count, motion policy, window count and per-surface budget. Session transitions are explicit and reject illegal jumps. A window must belong to a valid connected output, fit its bounds, satisfy minimum geometry and carry an explicit focusability state. Focus changes require the caller PID to match the window owner. Input is routed only to the current focused window, and replayed or out-of-order events are rejected.

## Mobile policy

Mobile profiles constrain viewport size, density, orientation, navigation mode, motion policy and surface memory budget. Viewport normalization is deterministic. App lifecycle transitions are explicit; background or suspended apps cannot receive touch events. Touch events require a foreground app and strictly increasing event sequence. Memory and CPU quotas are policy metadata; Duck's native kernel must enforce them independently.

## Verification

Run:

    python -m unittest tests.test_dak_cross_platform_shell -v
    python -m reaper --check --syntax-only examples/dak_cross_platform_shell.rpr
    python -m reaper examples/dak_cross_platform_shell.rpr
    python -m reaper --engine vm examples/dak_cross_platform_shell.rpr

The fixture verifies reference tree-walk and VM behavior only. It does not prove C17 AOT support, native object generation, syscall execution, hardware rendering, input delivery or an installable Duck image.

## Remaining system-level gaps

1. Reaper OS-target type/effect/ownership checking at every privileged boundary.
2. A versioned service-call IR and Duck platform-provider ABI (legacy DAK namespace), distinct from the DABI64 user-entry/call-frame ABI.
3. Complete typed CFG, freestanding object emission, relocation, linker and debug metadata for the Duck target.
4. Verified boot protocol, ELF loader, process/address-space manager, syscall dispatcher and kernel IPC.
5. Memory manager, scheduler, VFS, network, power and device-management implementations in Duck native code.
6. Display server/compositor, graphics API, accessibility bridge, input stack, desktop shell renderer and application lifecycle bridge.
7. Mobile platform integration for power, sensors, touch, radio, camera and per-app sandboxing.
8. MORA native clients, packaging, updates, recovery and accessibility validation.
9. Emulator integration tests, fuzzing and real-target security/performance evidence.

Do not mark any of these gaps implemented because a policy descriptor, source module or architecture manifest exists.
