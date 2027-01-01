# Universum IR v1 — Unified Semantic and Executable IR

**Canonical format:** `universum.ir.v1`  
**Schema:** `language-fabric/universum/v1/ir.schema.json`  
**Opcode registry:** `language-fabric/universum/v1/opcode-registry.v1.json`  
**Semantic owner:** Reaper  
**Status:** canonical format, scalar reference adapter and experimental native C17 normalized CFG verifier introduced; non-scalar execution remains profile-gated.

## 1. Decision

The former scalar-only compiler representation becomes the initial **scalar profile** of Universum IR. Scalar values are no longer the top-level shape of the intermediate representation.

Universum IR is the canonical, typed, language-preserving representation between frontends and execution backends. It is not a universal source AST and does not force every language to adopt Reaper syntax or erase its source semantics. Each frontend keeps its grammar, type rules, evaluation behavior, diagnostics and runtime contract. A frontend adapter may emit Universum IR only for constructs whose observable semantics it can preserve.

The old `vhs.ir.v2` envelope remains a compatibility format. Existing v2 modules and their verifier are not silently rewritten. New canonical producers use `universum.ir.v1`; compatibility adapters are explicit and versioned.

## 2. Canonical pipeline

```text
source language
  -> language-owned parser / AST / semantic model
  -> UHIR: typed semantic representation with exact source provenance
  -> UMIR: canonical typed SSA + CFG + memory/effect/ownership tokens
  -> Universum verifier
  -> verified, profile-qualified module
       |-> reference VM
       |-> native AOT / JIT
       |-> WASM/WASI
       |-> DABI64
       |-> qualified graphics, audio, hardware or domain backend
```

- **UHIR** retains source-level types, generics, language rules, evaluation behavior, effects, ownership intent and precise source locations.
- **UMIR** is the canonical interchange graph: typed SSA values, block parameters, explicit terminators, dominance, exceptional edges, suspension points, resource regions and cleanup scopes.
- **ULIR** is target-specific lowering after verification. It may contain virtual registers, ABI details and machine-oriented instructions, but it is not a competing cross-language interchange format.

A backend publishes its own capability matrix. A valid Universum module is not automatically executable on every backend.

## 3. What the canonical module carries

Every module records:

- language, adapter, toolchain and source identity, including SHA-256 source digests;
- canonical UTF-8 byte source maps with half-open ranges;
- a **semantic profile** for evaluation order, integer overflow, floating-point behavior, null model, exception model, allocation model, concurrency, string representation and dynamic dispatch;
- a target policy that can be portable, constrained, multi-target or pinned;
- target-specific data layouts separately from target-independent type identity;
- nominal/generic type descriptors, value ownership and region references;
- typed SSA definitions, basic blocks, block arguments and verified CFG edges;
- declared instruction/function/module effects, separate from supervisor-granted capabilities;
- memory-token and effect-token chains for observable state;
- explicit cleanup scopes and region lifetimes;
- runtime profile, deterministic resource budgets, provenance and extension contracts.

Portable modules do not bake one machine ABI, pointer width, size, alignment or field offset into their semantic type table. Type records retain semantic field names and types; backend-specific size, alignment, stride and field offsets live only in qualified target layout sets. Layout must never be guessed from the host running the compiler.

## 4. Type and domain universe

The core type space is open to registered, verified constructors rather than being restricted to scalar numbers:

| Type family | Examples |
|---|---|
| Primitive | unit, bool, signed/unsigned integers, f16/f32/f64, decimal |
| Text/data | UTF-8 text, bytes, fixed strings, encoded buffers |
| Aggregate | tuples, records, enums, tagged unions, options, results |
| Sequence | arrays, slices, views, iterators, streams |
| Callable | functions, closures, generic functions, trait/interface objects |
| Memory | references, pointers, address spaces, regions, opaque handles |
| Vector/SIMD | fixed lane vectors, masks, shuffles and reductions |
| Tensor/math | ranked tensors, matrices, shapes and contractions |
| Concurrency | tasks, futures, actors, channels and atomics |
| Data/resource | SQL rows, relations, transactions and resource handles |
| Domain | audio buffers/graphs, spatial values, graphics resources and hardware contexts |

A type family is representable only when its type rules, layout rules, ownership model and verifier contract are registered. Listing a type does not claim a runtime implementation.

## 5. Operation registry and fail-closed rule

Operations live in closed namespaces: `const`, `value`, `arith`, `compare`, `call`, `cf`, `mem`, `exception`, `async`, `concurrency`, `actor`, `sql`, `audio`, `host`, `aggregate`, `vector`, `tensor`, `geometry`, `graphics`, `hardware` and `distributed`.

The registry is not a bag of opcodes. Each operation needs a typed signature, operand/result rules, effects, memory/ownership behavior, target requirements, verifier implementation and backend qualification. An unknown opcode or extension fails closed. A registered-but-unimplemented operation is rejected by the selected execution profile.

## 6. Effects, capabilities and memory are separate

An effect declares what an instruction may observe or change. A capability is permission granted by the execution supervisor. A module cannot grant itself authority by declaring an effect or requesting a capability.

Memory and effect tokens establish ordering dependencies for loads/stores, resources, I/O, hardware operations, transactions and other observable effects. Optimizers may reorder pure operations only when dependencies and source-language semantics permit it.

Ownership is explicit: trivial/value, owned, borrowed, shared, weak, raw or target-defined values are not interchangeable. Regions and cleanup scopes model move/borrow/drop/release/finalization and guarantee the required cleanup edges. Unsafe pointer, FFI, MMIO and DMA operations require explicit unsafe authority and a qualified target contract.

## 7. Initial scalar profile

The first executable profile is `scalar.cfg.reference.v1`. It is intentionally small and maps Universum IR modules to the existing bounded reference engine without pretending that the engine implements the full operation registry.

Currently executable:

- `const.int` and `const.bool`;
- `value.copy` for trivial values;
- `arith.add.checked` for same-width fixed integers;
- `return`, `branch`, `conditional_branch` and `unreachable` terminators;
- SSA identity, fixed-width range, block-argument, dominance, source-span, effect-declaration and execution-budget checks.

The adapter is `reaper/universum_ir_v1.py`; execution is delegated to the existing `reaper/vhs_ir_v2.py` engine after strict profile checks and an internal compatibility normalization. Universum-facing diagnostics use the `UNIV-IR` / `UNIV-XR` code families.

### Experimental native C17 verifier

`src/universum_ir_v1.c` adds a native verifier for a **normalized in-memory projection** of this same scalar/CFG subset. It reuses the existing C17 CFG dominance analysis and checks reachability, dominance-based SSA availability, block arguments, scalar operation signatures, fixed-width integer ranges, panic effects and UTF-8 byte-span bounds. Its records use caller-interned numeric IDs while the adapter remains responsible for canonical schema identities and source provenance.

This verifier is not a JSON parser or serializer, does not perform semantic analysis or execute IR, and is not yet fed by the Reaper source frontend. The full envelope/profile gate and executable reference remain with the Python adapter. See [Universum IR v1 Native C17 CFG Verifier](UNIVERSUM_IR_V1_NATIVE_CFG.md) for resource bounds and the remaining acceptance gates.

Not yet executable in this profile: floating point, strings, aggregates, collections, memory/resource operations, effect-token chains, async/concurrency, SQL, audio, SIMD/tensors, graphics, spatial and hardware operations. These are represented by the canonical model and registered contracts only; each needs its own verified vertical slice.

## 8. Migration contract

| Existing representation | Universum migration |
|---|---|
| Native scalar `ReaperCompilerIr` HIR/MIR/LIR | Remains a narrow internal frontend/lowering slice; a source-located producer to `universum.ir.v1` is still required. |
| `vhs.ir.v2` | Frozen compatibility serialization. Its current four-opcode reference executor remains available. |
| Python stack bytecode | Dedicated runtime format; never relabeled as Universum IR. |
| `reaper.ir.v1` | Requires an explicit source-map and semantic adapter; legacy offsets are not guessed as UTF-8 byte offsets. |
| Typed IR / native MIR | Lower through a checked adapter that preserves type, ownership, effects and control flow. |
| Resource IR | Map handle generations, resource tags, memory/effect tokens and cleanup scopes into the canonical resource model. |
| HIR / MIR / LIR | UHIR and UMIR remain language/target pipeline stages; ULIR is backend-private. |
| DABI64, ELF, PE/COFF, Mach-O, WASM | Artifact and ABI layers downstream of Universum IR, not alternate source-level IRs. |

No old runtime or producer is deleted by this change. Every migration must preserve source digest, adapter/toolchain version, type/effect/ownership semantics and conformance evidence. Unsupported source constructs remain explicit diagnostics rather than being coerced into scalar opcodes.

## 9. Acceptance gates

1. Schema and registry validation, canonical serialization and deterministic digests.
2. Scalar adapter conformance against the existing reference VM and legacy fixtures.
3. Native Reaper frontend producer for the same scalar corpus.
4. Full CFG verifier parity, including dominance, block parameters and exceptional edges.
5. Aggregate/type-layout, memory-region, ownership and cleanup vertical slices.
6. Effect-token and capability enforcement.
7. Per-domain qualification for vectors/tensors, SQL, audio, graphics, spatial and hardware.
8. Differential reference-VM/native-backend tests for every claimed operation and target.

A schema-valid module is not, by itself, proof of successful verification, execution, native code generation or target support.
