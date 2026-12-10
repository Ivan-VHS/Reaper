# PulseDSL v1 — формальная спецификация

**Contract:** vhs.pulse-contract.v1  
**Owner:** Reaper language/compiler. Native plan validation: Pytyliki. Audio transport: VentuSample. Managed device/driver evidence and approved Windows lifecycle operations: OPlague.  
**Status:** specified profile; native validator and specialist primitives exist; parser and end-to-end executor are not implemented.

## Purpose and ownership

PulseDSL describes control orchestration, bounded device inspection or explicitly virtual operations, and prepared audio work. Reaper owns syntax, parsing, type/effect analysis, SourceMap and lowering. Pytyliki validates the native descriptor. VentuSample retains ownership of offline audio rendering. OPlague owns device evidence, reviewed operation plans and explicit Windows driver/device lifecycle actions; Reaper plans and admits actions but does not perform host effects itself.

A plan descriptor is not an authority grant. The host supplies separate capabilities and isolation. Persistent project identities follow the shared `ivan-vhs.project-hierarchy.v1` contract: native pointers, process/kernel/physical addresses, MMIO and DMA addresses are runtime-only and never serialized as project references.

## Proposed surface syntax

This example is a proposal only. It is not accepted by Reaper Semantic Core v1 until a separate grammar version, parser, typed lowering and conformance suite are delivered.

~~~text
pulse "studio-control" {
    context control
    target virtual
    budget { steps 128; memory 64 KiB; queue 16; deadline 100 ms }

    driver "fan-controller" as fan {
        grant read identity, status, telemetry.temperature, telemetry.rpm
        grant write pwm_duty range 0 percent .. 75 percent
        max_calls 10 per second
    }

    on xrun {
        classify output_underrun, input_overrun,
                 callback_deadline_miss, host_stream_error
        recover through control_policy
    }
}
~~~

All surface notations lower to one canonical typed plan. The Semantic Core v1 pipeline operator remains ::; this proposal does not redefine it or silently add tokens to the active grammar.

## Contexts

| Context | Responsibility | Forbidden authority |
|---|---|---|
| control | orchestration, validation, graph preparation, recovery | ambient hardware and unrestricted process access |
| worker | bounded non-callback computation | unbounded work and undeclared effects |
| audio_rt | reviewed DSP, preallocated buffers, atomic state, fixed queues | parsing/VM calls, allocation, locks, I/O, syscalls, logging |
| driver | signed Windows INF install/update and allow-listed PnP device lifecycle delegated to the OPlague transaction executor | raw pointers, ambient registers, unreviewed kernel modules and firmware writes |
| inspection | bounded device/package evidence; a separate reviewed operation plan may be delegated to OPlague | arbitrary package execution, wildcard device targets, signature bypass and implicit mutation |

The type checker rejects context escape. Driver capabilities cannot be captured implicitly by workers or AudioRT.

## Capability model

A grant binds subject, target ID, operation, parameter ID, value range, call budget, generation and optional expiry. Broad read_write access is not part of v1. Grants are deny-by-default and generation-bound:

DISCOVERED → VALIDATED → GRANTED → ACTIVE → REVOKED

Revocation advances the generation; prior handles become invalid. Persistent identifiers are logical IDs, never native pointers.

Allowed families are device identity/status/telemetry reads, bounded package inspection, virtual test-target writes within an explicit range, and prepared audio operations (process buffer, set/ramp parameter, bypass node, switch prepared graph, read atomic state and publish bounded status).

Physical MMIO, DMA submission, IRQ installation, firmware/BIOS/microcode, voltage, clock and power-limit writes are not admitted by PulseDSL v1 because no qualified Pulse native backend exists. Windows driver installation/update and allow-listed PnP lifecycle actions are delegated to OPlague's managed executor; Pytyliki v1 additionally exposes reversible calling-thread affinity.

## Budgets and determinism

Each plan declares max steps, operation calls, memory reservation, queue capacity, optional control deadline, bounded iteration count and data/archive limits. Unknown effects, operations, ABI versions and capability bits fail closed. Budget aggregation checks integer overflow.

Determinism requires explicit seeded randomness and no undeclared clock, network, process or device effects. Validation proves descriptor consistency only, not semantic correctness, callback WCET or behavior of opaque native code. Cooperative in-process budgets cannot preempt arbitrary native functions; untrusted non-RT code needs process isolation and host-enforced limits.

## Audio real-time contract

AudioRT does not parse Pulse source, run the Reaper VM, allocate/free memory, access files/network, acquire mutexes, wait, issue general syscalls, mutate graphs, format strings or log. Allowed work is limited to reviewed DSP kernels, preallocated buffers, fixed-size packets, target-verified lock-free atomics and bounded queues. If the atomic type is not lock-free on the target, RT admission fails.

Control-to-RT and RT-to-control communication uses fixed-capacity SPSC queues with one producer and one consumer. Overflow is explicit; queues never block or grow dynamically.

Control prepares and validates a replacement graph. Audio switches only a prepared graph at a defined block boundary. Control reclaims retired memory after ownership/epoch confirmation. At 48 kHz, 128 frames give about 2.67 ms and 64 frames about 1.33 ms; these are budgets, not guarantees. Timing percentiles are observations, not WCET proofs. Desktop scheduling does not establish hard real-time behavior.

## Xrun taxonomy and recovery

The xrun classes are output_underrun, input_overrun, callback_deadline_miss and host_stream_error. AudioRT records bounded counters/flags and may publish a fixed-size event. Control owns classification, logging, adaptation and user notification.

Possible future recovery levels include bypassing optional analysis, bypassing a declared low-priority node with smoothing, switching to a prepared low-cost graph, reconfiguring buffer size or reopening the host stream. These are Control/host operations, never callback operations. Core pinning and scheduling priority require a separate host capability and user approval.

## Transaction semantics

- staged — prepare/validate, then publish one committed descriptor or generation;
- transactional — the target provides a real transaction with documented rollback;
- compensating — an explicit inverse/recovery operation is attempted, with partial failure reported.

A compensation plan is not an atomic transaction.

## Repository ownership

| Repository | Owns | Current status |
|---|---|---|
| Reaper | Pulse language, typed effects, source maps and lowering | profile specified; parser/executor missing |
| Pytyliki | C11 descriptor validation and exact capability/range checks | pl_pulse_plan_validate implemented; no scheduler or physical backend |
| VentuSample | offline renderer, xrun telemetry taxonomy and fixed SPSC transport | primitives implemented; no live RT engine |
| OPlague | device/package evidence plus approved Windows INF install/update and PnP lifecycle | Pulse inspection validator implemented; host mutation remains in the separate OPlague executor, not inside the Pulse validator |

Companion specifications: Pytyliki docs/PULSE_NATIVE_CONTRACT_V1.md, VentuSample docs/PULSE_AUDIO_BOUNDARY_V1.md and OPlague docs/PULSE_INSPECTION_POLICY_V1.md.

## Delivery gates

1. Versioned grammar and parser, preserving Semantic Core v1.
2. Typed Pulse AST with canonical UTF-8 byte spans, SourceMap and effect checker.
3. Deterministic lowering to vhs.pulse-execution-plan.v1.
4. Schema/native-validator conformance for positive, negative, overflow and boundary cases.
5. Host capability broker and process isolation for untrusted non-RT work.
6. Prepared-graph executor with target-specific atomic and callback evidence.
7. Separate OPlague evidence adapter and managed Windows operation boundary.

Documents, schemas and tests do not prove a missing executor exists. Each gate has separate status and acceptance evidence.
