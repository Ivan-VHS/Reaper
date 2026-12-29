# Reaper Offline Compute Fabric Policy v1

## Purpose

This module defines a local-only provider selection contract for the Duck compute service. Reaper owns the policy shape and deterministic preference rules; it does not own device enumeration, driver loading, queue submission or privileged hardware access.

## Provider model

A provider descriptor contains:

`[stable_id, kind, memory_budget_bytes, local_only, feature_set]`

Kinds are `gpu_local`, `npu_local`, `cpu_simd` and `cpu_reference`. The selector prefers those classes in that order, checks the declared feature set and admission budget, and uses source order as a stable tie-break. A descriptor with `local_only=false` is rejected. The memory field is a service admission budget; it must not be interpreted as measured VRAM or physical memory.

## Offline policy

A valid policy requires both network access and remote execution to be false. It may permit the local CPU reference backend as a fallback. No cloud provider, remote inference server, download path or API call is part of this contract.

## Execution ownership

- Reaper: declarative feature and resource contracts, local-provider preference and CPU-fallback policy.
- Pytyliki: bounded native CPU kernels and their host ABI.
- DAK: provider registry, process/capability enforcement, device lifecycle, queues and OS integration.
- OPlague: offline static inventory and package/device evidence; it does not install or execute a backend.

The existing Reaper Compute Fabric v0.1 remains a scalar reference foundation. This policy does not turn it into a physical GPU or certify an accelerator provider. Real GPU execution requires a separate vendor/driver-specific provider (for example Vulkan or Direct3D), a local compiler/runtime, memory management and synchronization tests.

## Performance boundary

A software implementation cannot create the silicon-level throughput or VRAM bandwidth of a top-end discrete GPU. The local CPU provider is useful for correctness, offline operation and smaller workloads. Physical top-tier equivalence requires actual accelerator hardware with comparable compute units, memory bandwidth, power delivery, cooling and a qualified driver.
