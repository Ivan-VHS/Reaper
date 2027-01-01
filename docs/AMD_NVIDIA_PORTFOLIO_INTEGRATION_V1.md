# AMD/NVIDIA portfolio integration map v1

## Purpose

This document records where AMD and NVIDIA technologies belong in the Ivan-VHS repository portfolio. A vendor SDK is integrated only at a layer that owns the corresponding work. Discovering a tool, validating a contract, or building an adapter does not prove that a workload is accelerated.

## Shared technical spine

| Layer | Owner | AMD path | NVIDIA path | Boundary |
|---|---|---|---|---|
| Native device execution | Pytyliki | ROCm/HIP provider, architecture-specific code objects | CUDA Driver API provider, PTX/cubin | User-space provider; optional SDK detection |
| OS device authority | Duck (DAK repo) | HIP compute-only provider identity | CUDA compute-only provider identity | Generation-qualified handles, capability grants, resource quotas and device-loss handling |
| Workload routing | Reaper | HIP compute candidate | CUDA compute candidate | Selects a route only; never loads vendor drivers or grants OS authority |
| Read-only evidence | OPlague | AMD SMI JSON | NVIDIA SMI | No clocks, voltage, firmware, driver or fan control |
| Model preflight | DIND | Explicit AMD free/total VRAM via AMD SMI | NVIDIA free/total VRAM via NVIDIA SMI | Do not infer missing memory values or treat ROCm as CUDA |
| Hardware inventory | Noi | Discover amd-smi, rocminfo, hipcc | Discover nvidia-smi | Read-only PATH inventory |
| Resource scheduling | Builder-UPT | Optional AMD utilization/VRAM input | Optional NVIDIA utilization/VRAM input | Worker budget advice only; no device tuning or implicit build execution |
| Offline audio inference | VentuSample | HIP offline worker descriptor | CUDA offline worker descriptor | CPU fallback remains; audio callback execution is rejected |

## Repository-specific decisions

### Pytyliki

Owns native execution providers and their bounded C11 ABI. The AMD provider uses HIP and architecture-specific .hsaco code objects; it does not accept NVIDIA PTX. The NVIDIA provider uses the CUDA Driver API. SDKs are optional and detected at configure time. Hardware tests skip when no matching runtime/device exists; a skipped test is not hardware qualification.

### Duck / DAK

Owns device identity and enforcement. CUDA and HIP are physical compute-only provider identities. They cannot claim display presentation. Vendor runtime libraries stay outside the freestanding kernel; only a trusted host adapter may call them. Every dispatch still needs a valid process capability, device generation, resource ownership and quota.

### Reaper

Owns portable route policy and ABI contracts. CUDA and HIP share the highest compute rank. Reaper does not interpret a route as authorization and does not own vendor SDK linkage.

### Potreby

The round-based combat simulation remains deterministic and CPU-authoritative: GPU scheduling, floating-point reductions or vendor math libraries must not change round resolution, fighter decisions, frame ordering or replay results. Potreby contains an imported integrated/DAK GPU policy/runtime tree, but the current root game build does not compile that graphics runtime into the combat executable. Treat it as an imported OS/GPU contract snapshot, not a working game GPU backend. NVIDIA Nsight Systems profiling is already an optional self-test target. An AMD profiling target or compute backend should only be added when a real HIP-capable workload is present and CPU-reference parity is measurable.

### SAM

The merge-control plane must remain deterministic, explainable and independent of a GPU being present. Its native neural subsystem currently exposes bounded CPU inference/training functions; it has no qualified CUDA/HIP executor yet. A later model executor may consume the Pytyliki provider contract, but GPU availability must never gate merge decisions, commit authorization or policy results.

### Kaskad

Proof checking and exact mathematical claims must not depend on approximate GPU floating-point output. A future optional accelerator may assist candidate search, visualization or numerical exploration only if every accepted result is checked by the deterministic CPU/reference proof path.

### Kungen

The repository is a learning/curriculum product, not a GPU workload owner. No vendor runtime dependency is justified. Keep rendering and document presentation independent from model-specific CUDA/ROCm installations.

### DIND

AMD ROCm/HIP is an optional path only where the exact model, framework, ComfyUI/custom nodes and GPU architecture are supported together. CUDA and HIP environments are not interchangeable. Preflight reports only VRAM figures with explicit units and does not claim a model will execute.

### Noi

No vendor driver is loaded by the media application merely to inventory a host. The report discovers local tools and FFmpeg hardware-acceleration entries; actual media decode/encode remains delegated to the selected application/toolchain and requires its own smoke test.

### OPlague

GPU telemetry is observational evidence. Unknown sensors remain null and vendor labels remain explicit. No hardware controls are exposed.

### Builder-UPT

GPU pressure can lower a recommended worker budget, but the governor is side-effect-free. A caller provides timestamped/provenanced measurements; Builder-UPT does not infer that an SDK is installed or start work because a GPU appears idle.

### VentuSample

Neural audio work is offline-only. CUDA/HIP selection happens before a worker is scheduled. The audio callback never waits for model inference, and the CPU path remains the correctness reference until vendor-specific parity and quality tests exist.

## High-level library placement

These remain workload adapters, not kernel dependencies:

- AMD: rocBLAS/rocBLASLt, MIOpen, rocFFT, rocRAND, rocSPARSE, RCCL, ROCprofiler-SDK.
- NVIDIA: cuBLAS/cuBLASLt, cuDNN, TensorRT, Triton Inference Server, Nsight Systems/Compute.

Use them only for a matching workload and supported device/driver version. TensorRT and Triton are user-space inference/serving layers; they are not a replacement for a CUDA device provider. ROCm/HIP and CUDA kernel artifacts are architecture- and toolchain-specific.

## Current change set

The implementation proposals are isolated in these draft pull requests:

- Pytyliki native HIP/CUDA provider integration: https://github.com/Ivan-VHS/Pytyliki/pull/900
- Duck HIP compute-only provider identity: https://github.com/Ivan-VHS/DAK/pull/1213
- Duck AMD telemetry bridge/schema admission: https://github.com/Ivan-VHS/DAK/pull/1216
- Reaper CUDA/HIP routing policy: https://github.com/Ivan-VHS/Reaper/pull/1417
- OPlague AMD SMI telemetry: https://github.com/Ivan-VHS/OPlague/pull/736
- DIND AMD ROCm preflight: https://github.com/Ivan-VHS/DIND/pull/121
- Noi ROCm host inventory: https://github.com/Ivan-VHS/Noi/pull/59
- Builder-UPT GPU-aware resource governor: https://github.com/Ivan-VHS/Builder-UPT/pull/54
- VentuSample offline CUDA/HIP admission: https://github.com/Ivan-VHS/VentuSample/pull/731

All listed pull requests are review proposals, not merged mainline code. Hardware SDK builds, physical-device runs, performance comparisons, and cross-vendor numerical parity have not been certified by this change set.