# Reaper Native GPU backend routing v2

**Policy owner:** Reaper (.rpr)  
**Native execution owner:** Pytyliki optional CUDA Driver API / AMD HIP / Vulkan / Direct3D 12 providers  
**Privilege and process owner:** Duck GPU service

Reaper selects a provider based on device identity, generation, API, device class, advertised feature set, memory ceiling and workload type. It does not load driver libraries, create API resources, map memory or submit native commands.

## Provider identity and routing

The router recognizes:

- CUDA: NVIDIA hardware compute provider; not a presentation API.
- HIP: AMD ROCm hardware compute provider; uses architecture-specific HIP-Clang code objects; not a presentation API.
- Vulkan: native API provider; device type determines whether the adapter is discrete, integrated, virtual or CPU software.
- Direct3D 12: native Windows graphics/compute provider.
- Direct3D 12 WARP: Direct3D-compatible software adapter; never hardware acceleration.
- Vulkan CPU implementation: software API provider; never hardware acceleration.
- Pytyliki CPU SIMD: final portable compute/software-render fallback; no physical GPU memory.

For graphics, the policy prefers hardware D3D12 and Vulkan, then explicitly allowed WARP/lavapipe and CPU fallback. For compute, it prefers CUDA or HIP native compute, then Vulkan and D3D12 compute, then software providers and CPU SIMD. CUDA and HIP share the top compute priority; stable device enumeration order resolves equal-ranked candidates. Presentation requires an explicit present capability; a compute-only provider cannot be selected for display output.

## Device record

The reaper.native-gpu-device/v1 record is:

~~~text
[schema, [slot, generation], state, provider, device_type,
 name, hardware_accelerated, device_local_bytes, features,
 available, present_supported]
~~~

Every device is generation-qualified. CPU software adapters must set hardware_accelerated=false. WARP and CPU Vulkan cannot claim physical hardware acceleration. CUDA and HIP cannot claim presentation support.

## Workload request

The reaper.native-gpu-request/v1 record contains sequence, workload kind (graphics, compute, present or general), required features, minimum device-memory capacity, whether software providers are allowed and whether WARP is allowed.

The selection result is a route description only. Duck's trusted host must re-check the caller process, capability grant, current device generation, resource ownership, byte ranges and command validity before dispatching to the API.

## Verification

tests/native_gpu_backend_router.rpr covers CUDA/HIP compute selection, D3D12-first graphics selection, software API classification, hardware-only rejection, presentation gating and false vendor-compute presentation claims. It is imported by tests/game_native_mechanisms.rpr.

## Non-goals and maturity

This policy does not establish that a shader compiler, Vulkan graphics pipeline, Direct3D 12 PSO, swapchain or CUDA Runtime compatibility layer is complete. It does not enable raw hardware access. The actual execution adapters and their test results remain independently reported by Pytyliki and the Duck system service.