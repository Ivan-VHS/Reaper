# Reaper Compute Fabric (RCF) v0.1

RCF is an original, deterministic C17 compute foundation owned by Reaper. It is a small reference execution core, not a compatibility claim for MLIR, XLA, IREE, SYCL, HIP, ROCm, PTX or SPIR-V.

## Implemented in this increment

- Caller-owned arena allocator: bounded, aligned, resettable, with no hidden heap allocation.
- F32 compute DAG for input/fill/add/multiply/matrix multiply. Nodes refer only to earlier nodes, so the accepted graph is acyclic.
- Scalar reference tensor backend and row-major F32 matrix multiplication.
- Reverse-mode automatic differentiation for add, multiply and matrix multiplication.
- Packed signed 4-bit and 6-bit affine quantization (Q4/Q6), using a per-tensor scale and strict capacity checks. These are not IEEE FP4/FP6 or MXFP encodings.
- Bounded append-only KV cache and deterministic greedy token selection primitives.
- Stable status codes and a host CTest suite.

## Build and test

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Execution model

The host backend is the reference oracle. It makes no runtime allocation: callers provide graph nodes, arena storage, tensor inputs, KV storage and gradient pointer tables. An accelerator provider must declare the operations, data types, alignment, memory domains and synchronization semantics it actually supports before RCF can dispatch to it.

## Explicit non-claims

This increment does not provide a physical NPU, GPU driver, GPU kernel compiler, MLIR/XLA/IREE compatibility, model-weight loader, tokenizer, production LLM serving, MoE router, distributed collective, FP4/FP6 floating-point encoding, hardware quantization instruction, or eBPF/WASM runtime. Those require separately qualified backends.
