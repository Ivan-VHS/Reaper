# GPU Render & Compute — Design

## Intent
Give Reaper programs a portable tensor API and versioned contracts for GPU compute, modern frame reconstruction and ray-tracing pipelines. DAK remains the owner of OS-specific HAL and device lifecycle.

## Goals
- Provide bounded FP32 matrix and elementwise reference operations.
- Support deterministic FP16, symmetric INT8 and FP8 E4M3FN conversion.
- Model backend capability discovery, resource formats, presentation, real-time inference deadlines and ray-tracing stages.
- Fail closed when a backend does not advertise a required feature.

## Non-goals
- No vendor driver, DX12/Vulkan runtime, DXIL/SPIR-V compiler, GPU firmware, overclocking, privileged memory mapping or hardware access in Reaper.
- The CPU reference kernel is not a performance claim.

## Approaches
1. Vendor-specific implementation in Reaper: rejected because Reaper is portable and does not own OS device drivers.
2. Contracts only: insufficient for the requested tensor operations.
3. Portable C17 reference tensor kernel plus Reaper contract module: selected; it produces executable math and stable interfaces while allowing DAK to implement the native boundary.

## Constraints and calls
- Preserve C17 and existing Reaper language semantics.
- Caller owns memory; no implicit allocation, device access or global state.
- Bound tensor views to 16,777,216 elements and numeric inputs to 1,000,000 absolute value.
- Quantization scale is finite and bounded to [1e-6, 1e6].
- Hardware behavior is available only through a verified backend capability contract.
