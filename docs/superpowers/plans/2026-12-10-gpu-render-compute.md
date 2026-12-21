# GPU Render & Compute Implementation Plan

> **For agentic workers:** Use the repository's normal implementation workflow. Each task is independently testable.

**Goal:** Add portable tensor math and a capability-checked Reaper contract for GPU rendering and AI inference.

**Architecture:** A bounded C17 reference-kernel implements tensor math and numeric format conversion. A Reaper standard-library module defines backend capabilities, tensor descriptors, frame inputs, shader artifacts, ray-tracing pipelines, swap-chain and inference deadline validation.

**Tech Stack:** C17, Reaper (.rpr), CMake, CTest.

**Spec:** docs/superpowers/specs/2026-12-10-gpu-render-compute-design.md

## Global Constraints
- Preserve C17.
- Caller owns all tensor buffers.
- Maximum tensor view: 16,777,216 elements.
- Numeric reference inputs are finite and have absolute value at most 1,000,000.
- Quantization scale is in [1e-6, 1e6].
- No implicit device access or hardware-support claims.

## Review Focus
- Strided views with padding and incompatible dimensions.
- Aliased input/output memory.
- Non-finite and out-of-range numeric values.
- Unsupported quantization formats and undersized buffers.
- Missing shader/ray-tracing/VRR/HDR capability declarations.

### Task 1: Native tensor reference kernel
**Files:** include/reaper/tensor_compute.h, src/tensor_compute.c, tests/test_tensor_compute.c, CMakeLists.txt.
- [ ] Add failing tests for matrix dimensions, padding, quantization and malformed input.
- [ ] Implement the bounded C17 API.
- [ ] Run the focused test and full Reaper CTest suite.

### Task 2: Reaper GPU contract
**Files:** stdlib/gpu_render_compute.rpr, examples/gpu_render_compute.rpr.
- [ ] Validate feature sets, tensor descriptors, render targets, temporal inputs, shader modules, ray pipelines, swap chains and inference windows.
- [ ] Run the contract fixture on both supported Reaper engines.

### Task 3: Documentation and task evidence
**Files:** docs/GPU_RENDER_COMPUTE_V1.md, docs/engineering/next10/gpu-render-compute.md, .vhs/tasks/gpu-render-compute-v1.json.
- [ ] Record ownership, limitations, numeric formats, verification and remaining hardware backend gates.
