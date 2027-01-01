# Reaper Double-Hyper policy v1

## Purpose

The Reaper module at stdlib/double_hyper.rpr is the deterministic policy layer for Duck's Double-Hyper GPU Fabric. It checks device descriptors, workload limits, feature requirements, two-adapter interop evidence, peer-memory requirements and older-generation compatibility profiles.

## Responsibility boundary

Reaper validates and labels a proposed plan. It does not enumerate adapters, allocate GPU memory, compile vendor shaders, issue driver calls, access MMIO/DMA or grant DABI64 capabilities. Duck owns those privileged operations through its native graphics runtime and trusted provider.

The current Reaper execution and compiler paths are not a complete GPU execution backend. The module therefore stays within the existing Reaper source grammar and pure policy surface.

## Double-Hyper admission

Two-device mode is admitted only for independent chunks, an explicit multi-GPU opt-in, two ready devices with verified compute/graphics and queue capabilities, matching API backend and a non-zero provider-confirmed interop group. Peer-memory workloads require separate peer-memory evidence on both endpoints.

A successful admission says only that the request is structurally eligible. It does not promise parallel speedup, twice the frame rate or a merged VRAM pool. Providers and Duck perform the actual dispatch; measurements are reported per device.

## Compatibility profile

The compatibility descriptor takes vendor/profile generation ranks and requires an exact two-rank difference. Features are a caller-selected ceiling intersected with actual verified source-device capabilities. Memory and texture limits are ceilings, not newly allocated resources.

This is a capability profile, not full GPU emulation: it does not reproduce a device ISA, firmware, driver model, undocumented register behavior, shader compiler, exact timing or unsupported hardware units. Generation ranks must come from a maintained vendor-specific model table; cross-vendor generations are not a single linear scale.

## Verification

The example fixture covers valid and invalid devices, unknown feature rejection, a compatible adapter pair, peer-memory denial, dependent-workload fallback and the two-generation profile invariant. Duck's C tests separately exercise the native orchestration ABI against mock providers. Neither fixture is a benchmark or physical-hardware qualification.
