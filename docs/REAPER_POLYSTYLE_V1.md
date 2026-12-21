# Reaper PolyStyle — Style Fabric v1

**Status:** integrated registry and structural validator; style-specific lowering remains staged.
**Owner:** Reaper Language Engineering
**Canonical intermediate representation:** FlowIR
**Manifest:** reaper/style_fabric.v1.json
**C17 API:** include/reaper/style_fabric.h

## 1. Design rule

Reaper has one language core and multiple ways to express a program. A style may change source grammar and the shape of a domain expression, but it must not create a second type system, ownership model, effect model, module system, diagnostic model, runtime or compiler IR.

Every built-in style ultimately lowers into Reaper FlowIR. Source spans and origins survive normalization and lowering. Backends accept only verified IR. Style selection is explicit and deterministic; the compiler never guesses a style from source meaning.

This extends the existing Flow Compiler architecture. It does not replace the established Flow-first identity or the :: composition operator.

## 2. Built-in style catalogue

| Style | Programming model | Canonical lowering target |
|---|---|---|
| MORPH | Grammatical and semantic transformations | FlowIR.TypedTransform |
| RAIL | Dataflow and composition | FlowIR.DataflowGraph |
| THEATRE | Actors, scenes, states and transitions | FlowIR.StateMachine |
| PULSE | Signals, events and time | FlowIR.ReactiveGraph |
| FORGE | Memory layouts and machine operations | FlowIR.MachineOperation |
| CONTRACT | Preconditions, postconditions and invariants | FlowIR.VerificationContract |
| QUERY | Relational and collection queries | FlowIR.RelationalPlan |
| PARALLEL | Structured concurrency and task graphs | FlowIR.TaskGraph |
| PROOF | Verification conditions and proof obligations | FlowIR.VerificationCondition |
| LENS | Typed paths and structural transformations | FlowIR.StructuredTransform |
| CANVAS | Component trees and view state | FlowIR.ComponentTree |

The built-in v1 catalogue is closed. User Style Packs may add vocabulary only through a versioned adapter contract, capability declaration, source-map bridge and conformance suite. A manifest entry alone never authorizes execution.

## 3. Shared semantics

All styles use the existing Reaper semantic core: one type and symbol system; one ownership, lifetime and resource model; explicit effects and capability grants; common function calls and modules; common typed diagnostics; common concurrency and cancellation contracts; stable source maps; and one canonical FlowIR verifier and backend pipeline.

A style block cannot weaken safety rules or grant ambient authority. FORGE does not silently bypass unsafe boundaries. PULSE does not create unbounded queues. PARALLEL does not infer unbounded concurrency. QUERY and RAIL must declare bounded memory and backpressure behavior for streams.

## 4. Source-level selection contract

The v1 structural form consists of top-level declarations:

- styles enable [MORPH, RAIL, ...]
- style default RAIL
- scoped using MORPH: and using RAIL: regions

Nested using regions inherit their parent as structural context. The default must be enabled. Every referenced style must be registered and enabled. Empty, duplicate, unknown and over-nested declarations are rejected.

Legacy source with no Style Fabric declarations retains the RAIL default and is not rewritten. The reaper-style-fabric command exposes --list and --check SOURCE.

The checker validates the style plan, limits, nesting and source regions. The first executable adapter, RAIL, reuses Reaper's existing parser and lowers source into verified CanonicalIR. The CLI supports --compile SOURCE for this RAIL path. MORPH, THEATRE, PULSE, FORGE and the other pending styles are rejected for lowering with RPR-E0311 until their adapters exist.

## 5. Implementation status

This increment introduces the versioned registry, immutable descriptors, selection validator, nested region analysis, CLI entry point, a real RAIL-to-CanonicalIR lowering path, public C17 catalogue/selection API, schema and regression tests.

It does not yet ship executable grammar adapters or semantic lowerers for all eleven styles. RAIL reuses existing Flow syntax and the verified stack CanonicalIR; its using scope is structurally checked before lowering. Remaining styles are marked registered-adapter-pending. No execution, backend parity, optimization or runtime claim should be inferred from registration.

An adapter is complete only when it has a bounded parser or precisely documented parser reuse; typed syntax with stable source spans; name, type, effect and ownership checks; deterministic lowering into verified FlowIR; positive, negative, malformed, boundary and differential tests; and shared CLI, LSP and Studio diagnostics.

## 6. Stable diagnostic range

| Code | Meaning |
|---|---|
| RPR-E0301 | Unknown or malformed style ID |
| RPR-E0302 | Duplicate enabled style |
| RPR-E0303 | Invalid or empty style selection |
| RPR-E0304 | Default style is not enabled |
| RPR-E0305 | A style region uses a disabled style |
| RPR-E0306 | Malformed or duplicate top-level style declaration |
| RPR-E0307 | Empty or missing style region body |
| RPR-E0308 | Style region count exceeds its limit |
| RPR-E0309 | Style nesting depth exceeds its limit |
| RPR-E0310 | Source or manifest resource limit exceeded |
| RPR-E0311 | Style has no executable lowering adapter |

## 7. Compatibility

Existing .rpr, .rflow, MOST and localized syntax profiles remain intact. RSF is a selection and composition layer, not a replacement for syntax profiles. Legacy source continues to use the established parser unless a style-specific adapter is available and explicitly selected.

The C catalogue is an immutable process-lifetime descriptor table. Its selector is bounded and allocation-free. The Python manifest is the canonical metadata source for CLI and structural analysis.

## 8. Delivery gates

- The eleven IDs occur exactly once in manifest and native catalogue.
- Manifest and JSON Schema agree on the v1 contract.
- Default, enabled-set, duplicate, unknown, empty, nesting and resource bounds have regression tests.
- C17 warnings remain clean under repository policy.
- Python packaging includes the manifest and command entry point.
- Existing syntax profiles, .rpr behavior, FlowIR and backend contracts remain unchanged.

Subsequent grammar/lowering work proceeds one adapter at a time. Each adapter is independently reviewable and verified.
