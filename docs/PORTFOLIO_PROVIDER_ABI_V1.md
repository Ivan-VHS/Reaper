# Reaper Portfolio Provider ABI v1

## Purpose

This contract creates one native entry point for the twelve first-party peer repositories. Reaper owns language semantics, typed policy, compiler/IR, dispatch policy and the capability gate. Each peer remains the owner of its specialist implementation and exports a bounded provider callback.

The canonical entry points are:

- `rpr_ecosystem_invoke(registry, repository_id, request, per_call_grants, response)`
- `rpr_ecosystem_invoke_capability(registry, request, per_call_grants, response)`

The public, peer-consumable ABI is `include/reaper/ecosystem_provider.h` and depends only on the C standard headers. The Reaper-internal host permission bridge is separated into `include/reaper/ecosystem_provider_host.h`, which includes the existing host gateway types. The transport/registry implementation is `src/ecosystem_provider.c`.

## Runtime model

1. The host initializes one `ReaperEcosystemRegistryV1`.
2. A peer's native integration adapter supplies a `ReaperEcosystemProviderDescriptorV1` and registers it during startup.
3. Reaper validates ABI version, repository ownership, capability ownership, effect mask, callback presence and request/response limits.
4. Reaper routes an invocation through the canonical dispatcher. A capability grant is checked for every call; registration alone grants no effects.
5. The callback returns a bounded response or provider-specific failure status. Reaper normalizes the result.

Registration is deliberately explicit. Static inventory is not proof of a live implementation. Until an owner-side callback is linked and registered, dispatch returns `provider_unavailable`.

## Repository ownership and primary capabilities

The portfolio contains Reaper plus these twelve peer providers:

| Repository | Primary capability | Domain ownership |
|---|---|---|
| Pytyliki | `pytyliki.profile` | Native processor, hardware and measurement mechanisms |
| OPlague | `oplague.inspect` | Read-only device, driver and package inspection |
| VentuSample | `ventusample.audio` | Offline audio generation and DSP |
| DAK | `dak.system` | OS kernel, boot, DABI64, services and desktop/userland |
| Kaskad | `kaskad.research` | K3 mathematical research, definitions and evidence |
| SAM | `sam.delivery` | GitHub PR eligibility, merge policy and delivery evidence |
| Kungen | `kungen.knowledge` | Authored karate curriculum and handbook content |
| Potreby | `potreby.game` | Consuming tactical fighting-game application |
| DIND | `dind.production` | Reaper-native video/animation production planning |
| Noi | `noi.media` | Offline media review, look and lens workspace |
| Builder-UPT | `builder.build` | Toolchain discovery, reviewed builds and release packaging |
| HopeYouRise | `hope-you-rise.engine` | Reusable C17 deterministic game engine |

The machine-readable index is `ecosystem/portfolio-providers.v1.json`. The add-on index now contains twelve peer descriptors including HopeYouRise. Each peer also receives `integration/reaper/portfolio-provider.v1.json`, which identifies its exports and the other eleven peer routes through Reaper.

## Pinned native module host

The registry now has a Reaper-internal module host in `include/reaper/ecosystem_module_host.h` / `src/ecosystem_module_host.c`. It composes the existing `ReaperNativeModule` loader, which requires an explicit absolute path and a caller-supplied lowercase SHA-256 pin before resolving an initializer symbol.

At startup the host:
1. loads the pinned module using the existing platform loader;
2. resolves the explicitly named initializer (for example, `rpr_hope_you_rise_provider_v1`);
3. calls it with host-owned context;
4. verifies that the descriptor's repository ID matches the requested peer;
5. registers the descriptor through the canonical provider registry; and
6. retains the module handle for the lifetime of its function pointers.

On shutdown, the host must quiesce all provider calls, clear the registry and only then close the loaded modules. This is not a hot-unload or concurrency-control API. The SHA-256 pin verifies artifact bytes but is not signer authentication, a supply-chain attestation, or sandboxing.

HopeYouRise now has an owner-side C17 module exporting `rpr_hope_you_rise_provider_v1`. It calls the actual HYR world, simulation, collision, render-command, state-hash and rollback functions. Its module is marked `implementation_available` / `adapter-built-not-registered`: the Reaper loader exists, but a reviewed absolute artifact path and digest still have to be supplied by the deployment host and the pair-level Reaper↔HYR test must pass before it is called `registered`.

## Capability and effect rules

Capabilities identify *which domain provider* may receive a request. Effects identify *what authority the request needs*. These are separate dimensions.

- A provider can only register the primary capability assigned to its repository.
- Request capability must be a single known bit and must be provided by the selected owner.
- A request's effects must be a subset of both the provider's declared effects and the explicit per-call host grants.
- The default grant set is empty.
- Unknown repositories, unknown capability bits, ABI mismatches, duplicate providers, oversized payloads and invalid provider responses fail closed.

The ABI currently defines filesystem read/write, process, network, device and real-time effect categories. Domain-specific permission profiles must be reviewed before a host grants them.

## Existing host-grant bridge

The Reaper-internal provider bridge also accepts the existing `ReaperHostGatewayGrantV1` through:

- `rpr_ecosystem_invoke_with_host_grant_v1(...)`
- `rpr_ecosystem_invoke_capability_with_host_grant_v1(...)`

This reuses Reaper's existing host grant as the admission decision for provider effects instead of inventing a parallel permission record. File reads require the host filesystem-read, rooted-path and resource-acquire permissions plus the filesystem adapter. File writes require the corresponding write permissions. Network requests require the connect/send/receive host permissions and the HTTPS adapter. Input and output sizes are capped by the grant's payload limit. This bridge currently accepts hosted/simulator grants only; kernel and boot profiles are denied.

The current host gateway does not define provider grants for process execution, device mutation/access or real-time callbacks. Those effects are therefore denied by the bridge even when a provider declares them. They require future owner-specific host operations and explicit policy; they are not enabled by registration or by the ABI manifest.

This bridge is an authorization/admission check, not syscall interception. Provider calls are synchronous; the host grant's timeout field is validated as grant metadata but is not an execution watchdog, so callbacks must not block indefinitely. A native callback is still trusted in-process code and could attempt effects outside the declared contract. The host must only link reviewed providers; untrusted modules need an isolated process and a narrower IPC transport.

## Important ownership and timing boundaries

- **DAK:** Reaper policy cannot grant kernel, bootloader, syscall or driver authority. Those mechanisms remain DAK-owned.
- **VentuSample:** Reaper is not inserted into real-time audio/DSP callbacks. Audio generation and DSP remain VentuSample-owned.
- **Pytyliki / OPlague:** hardware reads and inspections are bounded and explicitly granted; inspection does not imply driver installation or device writes.
- **HopeYouRise / Potreby:** HopeYouRise remains the reusable engine; Potreby remains a consuming game with application-owned content and rules.
- **Noi / DIND:** media decode/playback/rendering stays with the owning host/provider; Reaper owns typed plans and evidence, not the media clock.
- **Builder-UPT / SAM:** process and network effects require separate explicit host grants; merge policy never bypasses required checks or approvals.
- **Kaskad / Kungen:** research claims and authored methodology remain owner-controlled content. Reaper validates and routes records but does not invent proofs or doctrine.

## Trust model

Provider callbacks execute in-process. This ABI provides a versioned, bounded dispatch contract; it is **not** a sandbox and cannot stop a malicious or memory-unsafe native callback from corrupting the host. Only reviewed trusted code may be linked and registered. Untrusted or crash-prone providers need a future out-of-process transport with OS-enforced isolation.

Registration must finish before concurrent dispatch begins. The registry does not add locks or schedule work; providers must be thread-safe for concurrent calls. Real-time providers must not block the audio path.

## Maturity status

The provider ABI, native registry, SHA-pinned module host, per-call effect checks, existing-host-grant bridge and tests are implemented in the Reaper branch. The twelve peer integration manifests are contracts, not runnable native callbacks. Each peer is currently marked `contract-only` / `not_registered` until it ships a callback and passes pair-level tests.

A provider may be promoted to `verified` only after owner-side implementation, ABI and malformed-input tests, resource-bound tests, target ABI checks, clean build, runtime integration and reproducible evidence all pass. A JSON record, addon descriptor or successful parse is not runtime integration.
