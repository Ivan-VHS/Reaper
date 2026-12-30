# Software GPU 32 GiB virtual-VRAM policy v1

## Ownership

Pytyliki owns actual page reservation, host-memory commitment, reads, writes and decommit. OPlague owns the target catalogue and checks the emitted accounting report. Reaper validates target eligibility, memory accounting and the route decision used by applications.

## Target selection

A target is an architecture compatibility profile plus an exact model SKU selected from that family, not a fabricated PCI identity. Reaper's profile tuple carries both the architecture ID and the selected model name; OPlague validates that the SKU belongs to the family before emitting it. The profile generation is relative to its own vendor family. A profile may be selected only when its generation is the current catalogue head or no more than two generations behind it. NVIDIA and AMD generation numbers are never compared against each other.

## Memory truth

The policy requires a 32 GiB software-managed resource-pool capacity with 64 KiB allocation pages. The current manager does not reserve OS/driver GPU virtual addresses. The report must separately account for reserved bytes, committed host bytes and the host-memory budget. Dedicated VRAM, disk backing, physical-device presence, hardware acceleration and memory pinning must remain zero/false for the CPU-only provider.

The 32 GiB figure is internal software resource-pool capacity, not OS/driver GPU virtual-address space. It is not 32 GiB of GDDR/HBM, not a guaranteed contiguous physical allocation, and not guaranteed pinned or permanently resident RAM. The current provider allocates pageable host-memory pages on demand.

## Validation

The conformance fixture is examples/software_gpu_vram_policy.rpr. It accepts a target at the two-generation boundary, rejects a target three generations behind, checks vendor-scoped generations, and rejects false dedicated-VRAM or over-budget claims.

Run it with the Reaper language runner from the repository root:

~~~sh
python -m reaper examples/software_gpu_vram_policy.rpr
~~~

This module is a policy layer only. It does not provide a signed Windows display driver, Vulkan ICD, Direct3D driver, CUDA runtime, GPU shader compiler or game compatibility. A selected profile must not be exposed to applications as a real vendor adapter unless a future, separately verified native adapter actually implements the advertised API and features.
