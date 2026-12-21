# Reaper Platform Runtime v1

**Contract:** reaper.platform-runtime/v1  
**Status:** native host ABI and mock-tested dispatch core; platform adapters are separate.

## Purpose

A bounded native boundary between Reaper-host applications and trusted operating-system adapters. It defines operations for time, files, processes, sockets, IPC, virtual memory, device discovery and I/O, drivers, DMA, interrupts, scheduling, services, power, GUI, GPU, audio, cryptography, telemetry, video, virtualization, containers, packages, logging, backup, accessibility and sensors.

The registry is not an operating-system implementation. A trusted host adapter must implement and validate each supported operation. This library does not itself issue syscalls, install drivers, program MMIO, perform physical DMA, access a GPU or sound device, or create a hypervisor.

## ABI invariants

- Explicit capabilities; default deny.
- Required capability is fixed per opcode and cannot be weakened by a request.
- Payloads are bounded by the context limit and 64 KiB.
- Resource handles are opaque, context-local and generation-tagged.
- Handle generation and resource kind are checked before dispatch.
- One context is externally serialized; input and output buffers are borrowed only during synchronous dispatch.
- Errors are status values; exceptions must not cross the C ABI.
- Metrics saturate rather than wrap.

## Language boundary

This ABI does not modify the normative Reaper grammar or Semantic Core v1. A source program cannot gain authority by spelling an operation name. Versioned platform-effect syntax, effect checking, interpreter/VM bindings and conformance fixtures must land together as a separate language change. Runtime capability checks remain mandatory.

## Verification

```sh
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --target reaper-platform-runtime-tests
ctest --test-dir build -R native-platform-runtime-v1 --output-on-failure
```

The mock-host test checks opaque-handle translation, permission denial before dispatch, stale handles, output bounds, clock dispatch and metrics. It does not qualify a real OS or hardware adapter.

## Follow-on gates

Linux/POSIX, Windows and DAK host services, GPU, audio and video adapters require separate feature gates and platform tests. PE/Mach-O dynamic linking, secure boot, physical drivers and hypervisor implementation remain independent projects.
