# Reaper Backend Foundations v1

**Contract:** `reaper.backend-foundations/v1`  
**Owner:** Reaper  
**Target mechanism owners:** Reaper, Pytyliki and explicitly trusted platform adapters  
**Status:** Reaper-authored registry and dependency validator implemented; subsystem bindings and target mechanisms have independent maturity states  
**Source of truth:** `backend/foundations.rpr`

## 1. Purpose

This contract gives the Reaper backend one canonical, validated inventory for thirteen cross-cutting foundations: memory arenas, ownership/lifetimes, SIMD, interrupts, DMA, MMIO, DABI64, deterministic replay, caller-buffer formatting, target dispatch, panic policy, capabilities and polyglot toolchain adapters.

The registry is executable Reaper source. It validates stable IDs, unique module names, ownership, maturity states, dependency references and dependency cycles. Its deterministic ordering is suitable for backend planning and documentation tooling.

The registry is **not** a claim that all thirteen mechanisms are implemented. It does not add parser syntax, IR opcodes, host permissions, hardware access or source-level built-ins. Existing implementation evidence and missing integration gates are recorded separately.

## 2. Naming decision

The previous `core.*` names were proposal labels, not established Reaper exports. A repository search found no existing public symbols using those exact names, so this registry adopts the selected names directly. No compatibility aliases are needed for this proposal. Existing C symbols, DABI64 fields, capability bits and typed-registry keys remain unchanged.

The naming review follows the [Ivan-VHS Naming Standard v1](IVAN_VHS_NAMING_STANDARD_V1.md): domain accuracy outranks portfolio styling. The Ivan-VHS-branded alternatives below are recorded but not selected where they add a prefix without clarifying a shared contract.

| Source ID | Previous name | A — Minimalist | B — Ivan-VHS portfolio alternative | C — Domain name | Selected |
|---|---|---|---|---|---|
| EXT-01 | `core.region` | `mem.arena` | `memory.region_pact` | `memory.arena` | **`memory.arena`** |
| EXT-02 | `core.borrow` | `mem.life` | `memory.borrow_lease` | `memory.lifetime` | **`memory.lifetime`** |
| EXT-03 | `core.simd` | `target.vector` | `target.vector_forge` | `target.simd` | **`target.simd`** |
| EXT-04 | `core.irq` | `irq` | `hardware.interrupt_gate` | `hardware.interrupt` | **`hardware.interrupt`** |
| EXT-05 | `core.dma` | `dma` | `hardware.dma_vault` | `hardware.dma` | **`hardware.dma`** |
| EXT-06 | `core.mmio` | `mmio` | `hardware.register_gate` | `hardware.mmio` | **`hardware.mmio`** |
| EXT-07 | `core.abi` | `abi` | `abi.contract_seal` | `abi.dabi64` | **`abi.dabi64`** |
| EXT-08 | `core.replay` | `replay` | `execution.trace_ledger` | `execution.replay` | **`execution.replay`** |
| EXT-09 | `core.fmt` | `fmt` | `format.output_pact` | `format.write_into` | **`format.write_into`** |
| EXT-10 | `core.dispatch` | `dispatch` | `target.route_adjudication` | `target.dispatch` | **`target.dispatch`** |
| EXT-11 | `core.panic` | `panic` | `runtime.failure_pact` | `runtime.panic` | **`runtime.panic`** |
| EXT-12 | `core.capability` | `capability` | `security.authority_pact` | `security.capability` | **`security.capability`** |

### Rationale and compatibility

- `memory.arena` names bulk-lifetime allocation, not every possible memory region.
- `memory.lifetime` covers ownership, shared/exclusive borrowing and lifetime analysis; it is broader and more accurate than `borrow`.
- `target.simd` retains the established ISA term and makes target-specific lowering explicit.
- `hardware.interrupt`, `hardware.dma` and `hardware.mmio` make the hardware boundary explicit while retaining standard domain abbreviations where they are already precise.
- `abi.dabi64` identifies the actual Reaper ABI family rather than promising arbitrary ABI reflection.
- `execution.replay` describes deterministic execution replay, not merely trace storage.
- `format.write_into` makes the caller-owned output destination part of the operation's contract.
- `target.dispatch` belongs to target selection and backend lowering, not generic runtime flow.
- `runtime.panic` identifies runtime failure policy; it does not promise that every backend currently supports unwinding.
- `security.capability` distinguishes authority checks from ordinary feature detection.

The old labels `EXT-01`–`EXT-12` are retained in this document for proposal traceability only. The canonical repository IDs are `RPR-BE-001`–`RPR-BE-013`.

## 3. Backend ownership model

Reaper owns the language-facing meaning, typed contracts, dependency graph, effect declarations, diagnostics and backend selection policy.

Pytyliki owns target-specific mechanisms that require low-level native execution: SIMD kernels, interrupt entry/exit mechanics, DMA pin/map/synchronization and processor/device-specific operations. A trusted platform adapter owns privileged operations such as physical MMIO transactions, interrupt registration, process scheduling and capability issuance.

A Reaper descriptor can request and validate a mechanism. It cannot manufacture host authority or claim that a driver, kernel service or physical device is present.

### Backend path

```text
Reaper source and typed declarations
    -> backend/foundations.rpr
    -> dependency and ownership validation
    -> type / lifetime / effect / capability checks
    -> canonical Reaper IR
    -> target-specific binding contract
    -> Pytyliki mechanism or trusted platform adapter
    -> selected execution backend
```

The registry is an inventory and validation boundary. It is not yet a source-to-native lowering pipeline for all thirteen modules.

## 4. Canonical subsystem records

Each record has eleven positional fields:

| Index | Field | Meaning |
|---:|---|---|
| 0 | `id` | Stable `RPR-BE-NNN` identifier |
| 1 | `module` | Canonical module name |
| 2 | `title` | Human-readable responsibility |
| 3 | `layer` | Backend domain |
| 4 | `contract_owner` | Owner of the Reaper-facing contract; always `reaper` |
| 5 | `mechanism_owner` | `reaper`, `pytyliki` or `platform-host` |
| 6 | `status` | Evidence-backed maturity state |
| 7 | `contract` | Responsibility and safety boundary |
| 8 | `depends_on` | Canonical module dependencies |
| 9 | `effects` | Effects a future binding must declare |
| 10 | `evidence` | Repository sources describing current evidence |

The registry exposes:

- `backend_foundation_catalog()` — all thirteen records;
- `backend_foundation_ids()` — stable IDs;
- `backend_foundation_modules()` — canonical names;
- `backend_foundation_find(key)` — lookup by ID or module;
- `backend_foundation_order()` — deterministic dependency-first order; an empty result signals a cycle or unresolved dependency;
- `backend_foundation_validate()` — structural, uniqueness, reference and cycle validation.

## 5. Maturity states

| State | Exact meaning |
|---|---|
| `native_contract` | A bounded native contract or adapter boundary exists. This does not imply compiler bindings or real hardware access. |
| `partial` | Some related runtime or ABI behavior exists, but the complete subsystem contract is not enforced end to end. |
| `delegated` | The target mechanism belongs to Pytyliki. The registry does not claim that the mechanism is already implemented there. |
| `specified` | The responsibility, effects and dependencies are recorded; an executable backend mechanism is not yet established. |

The canonical registry currently records this state:

| Module | Status | Existing evidence and limit |
|---|---|---|
| `memory.arena` | `native_contract` | Caller-owned bounded arena slots exist in the native system-features API. They are not yet a general source-language intrinsic. |
| `memory.lifetime` | `partial` | The reference memory ledger tracks regions; compiler-enforced ownership and borrow checking are not complete. |
| `target.simd` | `delegated` | Reaper declares the target boundary; vector IR lowering and qualified target kernels are not claimed. |
| `hardware.interrupt` | `delegated` | The typed hardware profile can describe IRQ capability; no Reaper-owned interrupt registration or ISR execution is claimed. |
| `hardware.dma` | `delegated` | The contract names buffer lifetime, pinning and cache synchronization; no physical DMA mapping or transfer engine is claimed. |
| `hardware.mmio` | `native_contract` | Checked region/register descriptors and a host bus adapter exist. Reaper does not map or dereference physical addresses itself. |
| `abi.dabi64` | `partial` | DABI64 desktop framing and validators exist; full target calling-convention lowering and cross-backend ABI parity are not implied. |
| `execution.replay` | `specified` | Deterministic planning and conformance fixtures exist, but there is no complete event journal and replay executor in this increment. |
| `format.write_into` | `specified` | The required bounded caller-buffer formatting contract is recorded; no allocation-free general value formatter is claimed. |
| `target.dispatch` | `specified` | Dispatch policy is recorded; a verified runtime ISA selector and measured kernel-cost feedback are not claimed. |
| `runtime.panic` | `partial` | Runtime errors and native status returns exist; one cross-backend abort/unwind and cleanup policy is not complete. |
| `security.capability` | `native_contract` | Host dispatch checks explicit capability masks; source-level typed capability bindings and host grant issuance remain external. |
| `interop.toolchain_adapter` | `specified` | The 55-entry technology catalog and artifact manifest contract are recorded separately; discovery, adapter admission, semantic import and execution are not implemented. |

## 6. Dependency contract

Dependencies are expressed as module names and validated against the canonical registry. They are not runtime initialization commands.

The current graph establishes these constraints:

- `memory.lifetime` depends on `memory.arena`;
- `target.simd` depends on `memory.lifetime` and `abi.dabi64`;
- interrupt, DMA and MMIO operations depend on lifetime, DABI64 and explicit capability contracts;
- `format.write_into` depends on lifetime-safe access to the caller-owned sink;
- `execution.replay` depends on lifetime, bounded formatting and capability checks;
- `target.dispatch` depends on SIMD, DABI64 and capability validation;
- `interop.toolchain_adapter` depends on lifetime safety, DABI64 compatibility, target dispatch and explicit host capability checks;
- `runtime.panic` depends on lifetime cleanup and bounded failure formatting.

The dependency order is deterministic in registry order. A cycle or unresolved dependency fails validation; it is never silently dropped.

## 7. Safety invariants

1. A declared module does not grant a capability.
2. Hardware effects require a matching host-issued capability and a compatible target profile.
3. Reaper source cannot directly access physical memory, install a driver or register an interrupt without a trusted adapter.
4. DMA buffers have one explicit owner and a validated state transition from allocation through device transfer to completion and release.
5. MMIO descriptors must retain width, alignment, access, byte-order and memory-order checks.
6. SIMD dispatch must check CPU support, OS-enabled state and per-process availability before selecting an instruction path.
7. Replay records only declared nondeterministic inputs and must be versioned and bounded.
8. Caller-buffer formatting must report insufficient capacity and must not silently allocate.
9. Panic handling must specify whether the target unwinds or aborts; cleanup guarantees follow that policy.
10. Capability grants are issued by the host, scoped and revocable where supported; source declarations only request/check authority.
11. External toolchains remain catalogued and disabled by default; catalog presence does not grant process, filesystem, network, device or execution authority.

## 8. Integration and acceptance

The Reaper-side increment consists of the executable registry in `backend/foundations.rpr`, a Reaper-source conformance fixture in `conformance/manifest.v1.json`, and this contract. The conformance fixture is expected to run through the existing tree-walk and bytecode-VM compatibility paths. It is explicitly outside the current native scalar AOT subset.

This registry increment adds one contract record, not an executable toolchain adapter. It does not add new language keywords, IR opcodes, C ABI symbols, external compiler execution or hardware access. Those require separate changes with matching Reaper/Pytyliki contracts and independent evidence.

Acceptance for a future subsystem binding requires, at minimum:

1. a versioned typed interface and explicit effect/capability requirements;
2. a Reaper source-level binding or compiler intrinsic with stable diagnostics;
3. canonical IR representation and verifier rules where applicable;
4. a Pytyliki implementation or trusted platform adapter for low-level mechanisms;
5. positive, negative, malformed-input, boundary and deterministic replay tests;
6. backend parity evidence for each backend that advertises support.

## 9. Verification

Run the Reaper-authored fixture through the existing conformance harness:

```sh
python -m unittest tests.test_conformance -v
node --test tests/conformance-traceability.test.mjs
```

These are existing compatibility/traceability harnesses. The new fixture itself is Reaper source. Passing it verifies the registry contract and tree-walk/VM parity only; it does not verify physical hardware access or native code generation.
