# Reaper Engine Foundry v1

**Contract:** `reaper.engine-foundry.v1`  
**Implementation:** `stdlib/engine_foundry.rpr`  
**Conformance:** `selfhost/engine_foundry.rpr`  
**Maturity:** Reaper reference-runtime engine factory and bounded cooperative dispatch implemented; native and privileged backends are not implemented by this increment.

## Purpose

Engine Foundry gives the twenty engine names one real implementation rather than twenty unrelated runtimes. Each public operation resolves a stable profile and delegates to one descriptor constructor, registry, lifecycle state machine and execution path.

| Public operation | Profile | Operation |
|---|---|---|
| `harvester_motor_generate` | Harvester Motor | Generate |
| `gatherer_powerplant_create` | Gatherer Powerplant | Create |
| `collector_drive_instantiate` | Collector Drive | Instantiate |
| `scavenger_mechanism_launch` | Scavenger Mechanism | Launch |
| `reaper_propulsion_system_initialize` | Reaper Propulsion System | Initialize |
| `executioner_power_unit_produce` | Executioner Power Unit | Produce |
| `destroyer_core_construct` | Destroyer Core | Construct |
| `terminator_runtime_initialize` | Terminator Runtime | Initialize |
| `extinguisher_execution_engine_summon` | Extinguisher Execution Engine | Summon |
| `processor_processing_engine_materialize` | Processor Processing Engine | Materialize |
| `compiler_computing_engine_originate` | Compiler Computing Engine | Originate |
| `translator_software_engine_generate_instance` | Translator Software Engine | Generate Instance |
| `interpreter_system_engine_bring_forth` | Interpreter System Engine | Bring Forth |
| `transformer_engine_module_reproduce` | Transformer Engine Module | Reproduce |
| `generator_operating_core_allocate` | Generator Operating Core | Allocate |
| `assembler_processing_unit_deploy` | Assembler Processing Unit | Deploy |
| `orchestrator_execution_unit_activate` | Orchestrator Execution Unit | Activate |
| `engine_kernel_invoke` | Engine Kernel | Invoke |
| `runtime_generator_fork` | Runtime Generator | Fork |
| `executor_automation_engine_provision` | Executor Automation Engine | Provision |

## Request contract

Every profile receives the same positional request:

`[engine_id, target, budget_ms, memory_bytes, requested_effects, requested_capabilities, provenance]`

- `engine_id`: 1–96 characters and unique within one registry.
- `target`: `reaper_reference` or `reaper_native`.
- `budget_ms`: integer from 1 through 60,000.
- `memory_bytes`: integer from 1 through 67,108,864.
- `requested_effects`: at most ten unique values from `pure`, `io`, `mmio.read`, `mmio.write`, `irq`, `dma`, `clock`, `process`, `network`, `unsafe`.
- `requested_capabilities`: at most nine unique non-pure values. Every non-pure effect must have its matching declared capability, and every capability must correspond to a requested effect.
- `provenance`: a non-empty source/reason label no longer than 256 characters.

The effect/capability fields are declarations, not grants. Creation never enables an effect.

## Descriptor and lifecycle

A descriptor has thirteen positional fields:

`[schema, engine_id, profile_id, display_name, role, operation, target, budget_ms, memory_bytes, effects, capabilities, state, provenance]`

Allowed states: `requested`, `provisioned`, `ready`, `active`, `degraded`, `stopping`, `stopped`, `failed`.

| Transition | Required host evidence |
|---|---|
| requested → provisioned | `host-provisioned` |
| provisioned → ready | `runtime-ready` |
| ready → active | `activation-authorized` |
| active → degraded | `fault-observed` |
| active/degraded → stopping | `stop-requested` |
| stopping → stopped | `host-stopped` |
| any non-terminal state → failed | `fatal-fault` |

Stopped and failed instances are terminal. The lifecycle API validates the declared evidence token, but it does not authenticate the caller or prove an external host action. A trusted adapter must own and attest real provisioning, activation, fault and stop events.

## Execution and boundaries

`engine_foundry_execute` and `engine_foundry_dispatch` are connected to the existing `stdlib/system.rpr` worker-budget service. On the current `reaper_reference` target they invoke a caller-supplied Reaper function under the existing cooperative time and tracked-region accounting, and return the worker result, elapsed time, step count and isolation label. A worker that reports a halted status is surfaced as a structured dispatch error.

This is **not** a security sandbox or OS-enforced memory/process isolation. Blocking host calls and untracked host allocations cannot be forcibly pre-empted/accounted by the cooperative reference runtime. Dispatch is synchronous and does not start threads.

Two fail-closed boundaries are deliberate:

1. `reaper_native` descriptors can be created and lifecycle-checked, but execution returns a diagnostic until a separately verified native backend is connected.
2. A descriptor requesting any non-pure effect cannot run through the reference worker. Filesystem, network, process, MMIO, DMA, IRQ, clock, unsafe and other privileged effects require a trusted host adapter that verifies the grant; the descriptor itself conveys no authority.

Engine Foundry does not load binaries, map physical memory, write CPU registers, install drivers, access devices, create OS processes or bypass DAK kernel policy.

## Public Reaper API

Import the module explicitly:

```reaper
import "stdlib/engine_foundry.rpr" as engines

make request := [
    "sample.worker",
    "reaper_reference",
    1000,
    65536,
    ["pure"],
    [],
    "examples/engine_foundry.rpr"
]

make created := engines.harvester_motor_generate(request)
make provisioned := engines.engine_foundry_transition(created[1], "provisioned", "host-provisioned")
make ready := engines.engine_foundry_transition(provisioned[1], "ready", "runtime-ready")
make active := engines.engine_foundry_transition(ready[1], "active", "activation-authorized")
```

The generic operations are `engine_foundry_create`, `engine_foundry_request_check`, `engine_foundry_descriptor_valid`, `engine_foundry_transition`, `engine_foundry_register`, `engine_foundry_registry_valid`, `engine_foundry_find`, `engine_foundry_execute` and `engine_foundry_dispatch`.

All functions return structured `["OK", ...]` or `["ERR", code, message]` results where the operation can fail. The registry is caller-owned and bounded to 256 descriptors; no global mutable singleton is created.

## Verification

The Reaper-authored fixture invokes every one of the twenty public operations, validates profile ordering, checks malformed targets/effects/budgets, duplicate IDs, forged duplicate registries, registry capacity, registry lookup, lifecycle gates, terminal-state behavior, cooperative worker output, native-backend refusal and non-pure effect refusal.

Run the conformance fixture with the repository's standard self-hosting test:

```sh
python -m unittest tests.test_self_hosting -v
```

A successful reference-runtime fixture does not prove bytecode VM or native C17 parity. Those remain separate conformance gates.
