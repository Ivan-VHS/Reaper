# XENOLITH Flow Contract v1

**Profile:** XENOLITH  
**Canonical language owner:** Reaper  
**Native contract validator:** Pytyliki  
**Status:** design contract plus native plan validation; XENOLITH source parsing and execution are not implemented.

## 1. Intent and boundary

XENOLITH is a precise authoring notation for data-flow, state-transition and contract-oriented system designs. It is not a second general-purpose language and does not replace Reaper syntax.

The notation may use words such as **ritual**, **gate**, **fold**, **attempt**, **held**, **lent**, **stone** and **flux** to make invariants visible. Those words do not become executable Reaper tokens by appearing in a design document. A XENOLITH example is pseudocode unless it is explicitly presented in canonical .rpr syntax.

Reaper remains the sole owner of source grammar, name resolution, type/effect semantics, canonical IR, source maps, bytecode and application policy. Pytyliki validates the bounded native flow-plan descriptor emitted by a future Reaper lowering pass. It does not parse XENOLITH text or invent application policy.

This follows the existing Expressive Precision rule: domain vocabulary may be expressive, but parsing and execution must remain deterministic.

## 2. Vocabulary and canonical lowering

| XENOLITH notation | Intended meaning | Reaper-side representation |
|---|---|---|
| ritual | named transformation with declared inputs and outputs | craft function |
| gate | explicit two-way decision | when / otherwise |
| fold | bounded stream reduction | existing fold(stream, seed, transformer) combinator |
| attempt | operation with an explicit recovery path | explicit Result handling; not a new postfix operator |
| seal | make a produced value immutable | immutable binding / future ownership metadata |
| held<T> | owned value | ownership metadata; not a currently accepted source annotation |
| lent<T> | borrowed value | ownership metadata; borrow checking is not implied |
| stone<T> | immutable value | immutable binding plus metadata |
| flux<T> | mutable value | mutable binding plus metadata |
| thread<T> | handle/reference to a resource | an explicitly typed host handle; never an ambient pointer |

The notation arrows ->, =>, ~> and >> are visual flow edges. The canonical Reaper collection operator remains ::. No alternative pipeline token is added by this profile.

A XENOLITH design can therefore be shown beside its canonical Reaper form:

~~~text
ritual clamp(sample, ceiling) yields Sample
  gate sample > ceiling ->
    path_true: ceiling
    path_false: sample
~~~

~~~reaper
craft clamp(sample, ceiling) {
    when sample > ceiling {
        yield ceiling
    } otherwise {
        yield sample
    }
}
~~~

The second block is ordinary Reaper syntax. The first block is explanatory notation and is not accepted by the current lexer or parser.

## 3. Flow-plan model

The cross-repository descriptor is identified as **reaper.flow-plan.v1**. Its native representation is defined in Pytyliki's src/flow_contract.h:

- **pl_flow_plan_v1** — versioned plan header, capability envelope and resource budget;
- **pl_flow_stage_v1** — one typed stage with ownership, effect requirements, source span and outgoing edges;
- **pl_flow_error_v1** — caller-owned validation diagnostic.

A plan is a directed acyclic graph in topological order. Stage identifiers equal their array indices. Every stage is reachable from the single source at index zero. Every non-terminal stage has a valid successor; a gate has exactly two distinct successors. All paths terminate at one or more sinks.

Each edge must preserve both the producer's output type and output ownership into the consumer's input contract. A merge is valid only when every incoming edge satisfies the same input contract. Backward edges and cycles are rejected.

### Stage kinds

| Stage | Contract |
|---|---|
| SOURCE | introduces one typed stream/value into the plan |
| TRANSFORM | maps one explicit input contract to one output contract |
| GATE | preserves the inspected value and selects one of two successors |
| FOLD | reduces a stream to an accumulator under a non-zero iteration bound |
| RECOVER | maps an explicit Result-shaped input to a declared output |
| SEAL | converts an owned value into an immutable value of the same type |
| SINK | consumes a value and terminates a path |

A gate is a graph node, not an implicit language-level truthiness rule. The predicate itself is represented by the Reaper-owned operation attached to the stage; the validator only verifies the graph and its declared types.

## 4. Type, ownership and effect rules

The v1 native type catalogue is intentionally small: BOOL, I64, F64, BYTES, STREAM, RESULT, PCM_F32 and HANDLE. NONE is reserved for the absent input of a source or the absent output of a sink.

Ownership states are explicit: HELD, LENT, STONE and FLUX. NONE is used only where no value exists. These tags are contract metadata; the validator does not claim to implement a borrow checker or to prove alias safety.

Effect bits are explicit: file read/write, process, clock, network, device read/write and randomness. Every stage requirement must be declared by the plan, and every declared effect must be present in the caller's granted capability mask. A deterministic plan must declare no external effects. Capability masks are admission evidence, not permission to execute a device operation.

## 5. Determinism and resource bounds

Every plan declares:

- a non-zero maximum step budget;
- a maximum memory budget, which may be zero for a no-allocation plan;
- the total declared effect mask;
- the capability mask granted by its caller.

Every fold declares a non-zero maximum iteration count. The validator conservatively sums stage work and fold iteration bounds, checks arithmetic overflow, and rejects plans exceeding the declared step budget. It also sums per-stage memory reservations and rejects plans exceeding the memory budget.

Source offsets and lengths are byte-based. Empty spans and overflowing offset/length pairs are invalid. Plan and stage structures carry explicit size and ABI version fields. Unknown flags, effect bits, reserved fields, stage kinds, types, ownership states and incompatible ABI versions are rejected.

## 6. Native API and validation result

Pytyliki exposes the validator through the native core and the explicit shared-library ABI:

- **pl_flow_contract_validate** — native C11 validation;
- **pytyliki_v1_flow_contract_validate** — versioned host ABI entry point;
- **pytyliki_v1_flow_error_init** — initializes a caller-owned diagnostic record.

A successful result means only that the descriptor is structurally and contractually valid. It does not mean the graph was executed, a native kernel was called, memory was mapped, a driver was loaded or a physical device was touched.

## 7. Security and failure policy

- Validation is read-only and performs no source execution.
- No ambient filesystem, process, clock, network, native-library or device access is introduced.
- MMIO, DMA, IRQ, firmware writes, driver installation and privilege changes remain outside this contract.
- Missing capabilities fail closed; no implicit capability escalation or fallback is permitted.
- A validation error identifies a stable status, stage index and source byte offset.
- The validator uses caller-owned stage and diagnostic storage and a fixed bounded reachability array.

## 8. Implementation status

Implemented in this change:

- normative v1 descriptor and stage catalogue;
- bounded native C11 validation of stage kinds, types, ownership, source spans, DAG edges, reachability, effects and resource budgets;
- explicit Pytyliki shared-library ABI entry points;
- CTest coverage for positive, negative, boundary and ABI cases;
- a canonical Reaper .rpr example showing the current lowering style.

Not implemented by this change:

- a XENOLITH lexer/parser or .xen source extension;
- XENOLITH syntax tokens in Reaper;
- full static ownership/borrow analysis in Reaper;
- automatic Reaper IR-to-Pytyliki plan lowering;
- execution of validated plans or native dispatch from the plan.

The next compiler slice must add the Reaper-owned lowering and its golden IR/Span vectors before describing XENOLITH source as executable.
