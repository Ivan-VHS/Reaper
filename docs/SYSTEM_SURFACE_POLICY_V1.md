# Reaper Unified System Surface v1

**Contract:** `reaper.system-surface.v1`  
**Implementation:** `stdlib/system_surface_v1.rpr`  
**Conformance:** `selfhost/system_surface_v1_tests.rpr`  
**Status:** Reaper-native policy module and source fixture added; host dispatch and kernel providers are not implemented by this change.

## Purpose

The module supplies one Reaper-authored admission contract for application runtime, core services, filesystem/clock/network adapters, DAK service providers, device providers and desktop integration. It removes the need for each consumer to invent its own request envelope or independently check target, ABI, deadline, budget, effect and host-grant fields.

The module is deliberately pure. It validates a request and returns a policy decision. It does not issue a syscall, invoke DABI64, create a process, open a file, access a device, post a notification or grant a capability. The `host-contract` marker describes a registered ABI operation only; per-platform providers and source-level bindings remain separate implementation gates.

## Ownership model

| Layer | Reaper contract responsibility | Execution owner |
|---|---|---|
| Application/backend | Declared operation, effects, request identity and bounded input/output | Application runtime |
| Core/runtime | Process, thread, synchronization and resource-handle policy | Reaper runtime plus trusted host adapter |
| System services | Filesystem, clock, network and service orchestration | DAK system-service provider |
| Kernel boundary | Device, firmware, ACPI, isolation, power and hypervisor request policy | DAK kernel/HAL or a DAK-owned service |
| Device services | GPU, audio, NPU, tensor and model-operation policy | Reviewed device/compute provider |
| Desktop/tray | Window/surface/session/notification policy and tray-item state model | DAK desktop host / Mora shell |

Reaper owns the meaning of the request, its declared effects and the policy result. The selected provider still validates the live capability, handle, process identity, quota, target ABI and resource lifetime immediately before performing an operation. A Reaper policy result is not proof of native completion.

Kernel-only work is not made callable from ordinary `.rpr` code. A process requests a DAK service; the DAK provider decides whether it can safely route that request to a privileged kernel or HAL primitive.

## Operation catalogue

`system_surface_operation_catalog()` maps the registered operation symbols to:

1. the owning architectural layer;
2. the coarse Reaper v1 effect set;
3. the required host capability;
4. a readiness marker: `host-contract` for an operation already present in the System Runtime host ABI catalogue, or `planned` for a DAK service whose native provider is not yet qualified.

The registry combines the System Runtime ABI v1 symbols with the DAK system-service contract symbols. The vocabularies remain separate at their source authorities; this module provides one lookup surface for consumers. The 67 System Runtime ABI entries are marked `host-contract`: this means that their host ABI contract is registered, not that every operating-system adapter or Reaper source binding is implemented. The 20 DAK service entries remain `planned` until their owning provider and conformance evidence exist.

The effect vocabulary intentionally uses the current Semantic Core v1 names only: `console`, `filesystem`, `network`, `clock`, `native`, `process`, `device`, `allocate` and `synchronize`. It does not invent fine-grained effect syntax such as `filesystem.read`.

## Request and host envelopes

A request is a nine-field positional record:

| Index | Field | Rule |
|---:|---|---|
| 0 | schema | `reaper.system-surface.request.v1` |
| 1 | ABI major | Must be 1 |
| 2 | ABI minor | Must be within 0–255 and supported by the host |
| 3 | operation | Must exist in the registered operation catalogue |
| 4 | request ID | Positive integer |
| 5 | deadline | Positive monotonic timestamp in nanoseconds |
| 6 | input bytes | 0–1 MiB |
| 7 | output bytes | 0–1 MiB |
| 8 | target | Explicit target identity |

The host envelope is an eight-field record:

| Index | Field | Rule |
|---:|---|---|
| 0 | schema | `reaper.system-surface.host.v1` |
| 1–2 | ABI version | Major 1 plus supported minor |
| 3 | target | Exact target identity |
| 4 | grants | Host-issued capability names |
| 5–6 | transfer limits | Input/output limits, each at most 1 MiB |
| 7 | host ID | Positive host identity |

`system_surface_authorize` performs checks in a fixed order: request shape, host shape, ABI compatibility, target identity, deadline, transfer budgets, provider readiness, declared Reaper effects and host capability grant. It returns either an `OK` policy decision record or an `ERR` tuple with a stable reason. Every DAK operation marked `planned` fails with `system.provider.not-ready`, even when a host grant is present. A grant cannot promote a missing or unqualified provider. The host must publish only capabilities backed by a real adapter.

`now_ns` must come from the host's monotonic clock domain. Wall-clock timestamps must not be substituted for deadline evaluation.

## Handle and resource rules

The handle validator checks the envelope, generation, process owner, resource kind, required right and open state. This is a policy-side consistency check only. Handles crossing the privilege boundary must remain opaque and host-issued; the provider must authenticate them rather than trusting a user-supplied positional record.

The transition validator permits only forward lifecycle changes:

- `created -> open | failed`
- `open -> closing | revoked | failed`
- `closing -> closed | failed`
- `revoked -> closed`
- `failed -> closed`

The budget validator requires finite step, memory, handle, deadline and queue limits. Providers must enforce those limits while executing, not merely validate the descriptor once.

## Desktop and system tray

The operation catalogue includes the registered `desktop.notification.post` capability. The module also defines a pure tray-item descriptor and a small visibility/attention state machine so applications can validate their local tray model consistently.

**Native tray icon/menu/command dispatch is not claimed.** System Runtime ABI v1 lists notification posting, windowing, surfaces, input and session operations, but this change does not add a tray-icon registration, menu callback or tray-command host operation. The local tray model and notification posting are separate: posting a notification does not create a tray icon or expose a command menu. `system_surface_tray_native_icons_available()` therefore returns `false`. A real tray provider must be added to the desktop host ABI and DAK/Mora implementation before this capability can be enabled.

## Non-goals and acceptance boundary

This increment does not:
- add new Reaper grammar productions or compiler intrinsics;
- claim that the current type checker infers this registry automatically;
- add a `syscall`, raw pointer, MMIO, DMA or privileged instruction escape hatch;
- implement DAK kernel dispatch, a service manager, a driver, NPU/GPU/audio execution or a tray icon host;
- replace DABI64 v1 or overload it as a syscall ABI;
- promote every DAK system-service contract from Planned to Delivered.

The next compiler increment should connect declared effect rows and target identity to the verified IR and emit a dedicated system-call operation only after provider ABI negotiation is defined. DAK rows may move from `planned` only after the provider implementation, capability-denial tests, malformed-request tests, resource cleanup tests, target qualification and CI evidence are attached to the same reviewed revision. Until then, this module is the shared Reaper source-level policy contract, not an executable native service bridge.

Run the fixture through the repository's pinned Reaper source runner:

```sh
python -m reaper selfhost/system_surface_v1_tests.rpr
```

The current repository bootstrap still uses its documented reference package for this command; the fixture is Reaper source, but this does not imply Python-free self-hosted execution.
