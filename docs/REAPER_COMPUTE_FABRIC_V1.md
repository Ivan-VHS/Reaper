# Reaper Compute Fabric v1

**State: implemented reference foundation; accelerator and production serving backends remain future work.**

## Owned subsystems

| RCF subsystem | Responsibility | Evidence in v0.1 |
|---|---|---|
| RCF Arena | Caller-owned aligned allocation and explicit capacity | C17 allocator and capacity tests |
| RCF Graph | Deterministic acyclic F32 operation graph | Graph validator and executor |
| RCF Tensor | Scalar reference tensor operations | Add, multiply and row-major matrix multiply |
| RCF Diff | Reverse-mode gradient propagation | Add, multiply and matrix-multiply derivatives |
| RCF Quant | Packed low-bit signed quantization | Q4/Q6 pack/unpack with scale |
| RCF Memory | Bounded attention key/value storage | Append/read KV-cache API |
| RCF Decode | Deterministic token selection primitive | Greedy argmax sampler |

## Runtime boundaries

The v0.1 graph is a compact C ABI, not MLIR bytecode or an XLA/HLO implementation. Q4/Q6 are signed integer quantizers, not FP4/FP6 or microscaling floating-point formats. Greedy selection is not a complete sampling pipeline. The KV cache is a caller-provided fixed-capacity buffer, not a paged, multi-tenant serving cache. The scalar tensor backend is a correctness baseline, not an NPU.

## Planned architecture tracks

1. **Compiler and IR:** versioned RCF graph serialization, canonical typed operations, shape inference, constant folding, legality passes, backend lowering and deterministic code generation.
2. **Execution targets:** vector CPU providers, WebAssembly/WASI component target, native accelerator plug-in ABI, then separately qualified GPU/NPU providers for each ISA and driver stack.
3. **Model runtime:** model and tokenizer formats, local model loader, attention kernels, paged KV cache, speculative decoding, batch scheduler, MoE routing, streaming and tenant quotas.
4. **Sandbox and cloud:** component isolation, fuel/memory limits, microVM integration, edge execution and serverless lifecycle adapters.
5. **Security and proof:** verified allocator/graph invariants, capability-safe FFI, reproducible build metadata, SBOM and signatures, remote attestation adapters and confidential-memory providers.
6. **Interoperation:** explicit adapters for SYCL/HIP/ROCm, PTX/SPIR-V/WGSL and selected serialization/FFI formats. An adapter is not equivalent to implementing the upstream compiler or runtime.

Rust, Zig, Mojo, Carbon, Gleam, MoonBit, Roc, Unison and Hare are candidate interop/tooling tracks, not language implementations shipped by this commit. Lean, SMT, Kani, Verus and Prusti integrations require proof obligations and solver evidence before a feature can be marked verified.

## Build proof

The native subproject registers `reaper-compute-fabric` with CTest. The feature status is limited to the tests that pass; it does not imply full model inference, a hardware accelerator or upstream format compatibility.
