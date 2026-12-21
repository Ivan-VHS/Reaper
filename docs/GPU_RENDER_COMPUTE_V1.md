# Reaper GPU Render & Compute Contract v1

## Scope

This change adds a portable Reaper-side contract and an allocation-free C17 tensor reference kernel. The contract describes tensor precision, real-time inference budgets, frame resources, presentation, shader artifacts and ray-tracing pipeline requirements. It does not access a GPU, invoke a driver, compile DXIL/SPIR-V or claim hardware acceleration.

## Ownership

Reaper owns the portable type/validation surface and tensor operations. An OS repository owns its HAL, queues, resource lifetime, device-loss handling and driver adapters. The adapter must advertise verified capabilities; an API name, PCI vendor ID or shader format is not proof that a feature exists.

## Native tensor reference API

The C API lives in include/reaper/tensor_compute.h and src/tensor_compute.c. It provides:
- Strided FP32 matrix multiplication with dimension, range and alias checks.
- FP32 elementwise addition and ReLU.
- Deterministic FP16, symmetric INT8 and FP8 E4M3FN quantize/dequantize.
- Caller-owned memory, no global mutable state and bounded element counts.

This path is a correctness/reference implementation, not a claim of real-time throughput. Production inference can dispatch the same tensor descriptors to a backend that advertises the required feature and precision.

## GPU feature contract

stdlib/gpu_render_compute.rpr carries a capability vocabulary for compute, tensor precision, temporal accumulation, motion vectors, depth, super resolution, frame generation, denoising, DXR/Vulkan-style ray tracing, BVH, shader stages and binding tables, shader formats, resource states, queues/fences, descriptor heaps, swap chains, HDR, VRS, DirectStorage, streaming, culling, async compute, multi-GPU, video encoding, profiling, PSO cache and recovery.

Every advanced operation is capability-gated. Ray tracing requires the ray-tracing feature, both BVH levels, intersection/closest-hit/miss stages, an SBT and a declared pipeline. VRR, HDR, DirectStorage, mesh shaders and hardware encoding are never inferred from a generic graphics device.

## Numeric formats

- FP16: IEEE-754 binary16, finite saturation and round-to-nearest-even.
- INT8: symmetric quantization, zero point 0, scale in [1e-6, 1e6].
- FP8: E4M3FN encoding, deterministic nearest representable finite value.
- Tensor dimensions are positive and bounded; the reference kernel caps a tensor view at 16,777,216 elements.

## Verification

The C regression fixture is tests/test_tensor_compute.c. The Reaper contract fixture is examples/gpu_render_compute.rpr. The CMake target is reaper_tensor_compute; the reference implementation is independently linkable by host adapters.
