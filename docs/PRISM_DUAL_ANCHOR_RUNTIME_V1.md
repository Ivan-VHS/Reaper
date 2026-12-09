# Prism Dual-Anchor Runtime v1

**Status:** Implemented reference-runtime slice and bounded native C17 executor  
**Language:** Reaper 0.2  
**Canonical source:** `.rpr`  
**Grammar change:** None

## Purpose

A Prism is an explicit coordinator that applies a selected, ordered set of Reaper functions to a detached view of a target value. Every Prism requires two separate anchors:

- **Osnova** owns the invariants, step limit, checkpoint policy and recovery decision.
- **Vtoraya** owns the named Reaper callables that supply transformations or optional scoring/formatting capabilities.

The target value remains data. Capability functions are supplied separately and are invoked only through a Prism that names both anchors.

## Reference-runtime API

The first release deliberately uses ordinary Reaper built-in functions. It does not introduce a parallel grammar or parser-only keywords.

```reaper
craft add_one(value) {
    yield value + 1
}

craft double(value) {
    yield value * 2
}

make base := osnova({
    invariants: [
        "non_destructive",
        "deterministic_order",
        "traceable_steps",
        "preserve_type"
    ],
    max_steps: 8,
    checkpoint: "before_apply",
    on_error: "rollback"
})

make extensions := vtoraya({
    add_one: add_one,
    double: double
})

make arithmetic := prism(
    "arithmetic",
    base,
    extensions,
    ["add_one", "double"]
)

make result := saturate(3, arithmetic)
emit result.value
emit result.status
emit inspect_saturation(result).ledger
```

Output:
```text
8
sealed
[...]
```

### Built-ins

| Built-in | Purpose |
|---|---|
| `osnova(config?)` | Create the invariant/checkpoint/recovery anchor |
| `vtoraya(capabilities)` | Bind a non-empty map of named Reaper functions |
| `prism(name, osnova, vtoraya, facets?)` | Create an ordered Prism; both anchors are mandatory |
| `bind_secondary(prism, name, function)` | Return a Prism with one additional capability |
| `saturate(target, prism)` | Apply selected capabilities in order; return a sealed or rolled-back view |
| `project_slice(entity, selector, prism)` | Select bounded map keys or a sequence range, preserve selector lineage, then saturate the slice |
| `refract(target, prism, facets?)` | Produce detached, ordered facet projections |
| `synthesize(fragments, prism)` | Build a bounded result; optional `score` and `format` capabilities are read from Vtoraya |
| `guard_step(step, state, prism, fallback?)` | Run one protected capability and optionally a Vtoraya fallback |
| `weave_functions(primary, secondary)` | Merge two named function maps; collisions are rejected |
| `compose_prisms(left, right)` | Compose compatible Prism plans and anchors |
| `inspect_saturation(view)` | Return the execution ledger and status |
| `diff_against_osnova(view)` | Compare a result value with its captured baseline |
| `rollback_to_osnova(view)` | Return a result view restored to its captured baseline |

### Osnova configuration

Supported fields:

- `invariants`: unique list from `non_destructive`, `deterministic_order`, `traceable_steps`, `preserve_type`, and `preserve_map_keys`.
  `non_destructive` and `deterministic_order` are mandatory; trace records are always emitted by the reference runtime.
- `max_steps`: positive integer no larger than the interpreter step limit or the Prism hard limit of 256.
- `checkpoint`: currently `"before_apply"`.
- `on_error`: `"rollback"` (default) or `"raise"`.

Unknown configuration keys, invariant names, capability names, duplicate facets and invalid functions fail closed. Vtoraya must contain at least one callable. Meta-capabilities named `score` and `format` are not implicitly inserted into the ordinary facet list.

### Slice selector contract

For map values, `project_slice` accepts either a list of exact keys or
`{ keys: ["name", "score"] }`; missing or duplicate keys are rejected.
For lists, tuples and text, pass `{ start: 0, stop: n }` using a half-open
range with `0 <= start <= stop <= size`. The returned `lineage` records the
source value kind and normalized selector. It does not invent a persistent
identity for otherwise anonymous Reaper values.

### Result and recovery contract

`saturate` returns a versioned map with `kind`, `prism`, `status`, `value`, `baseline`, `completed_steps`, `failed_capability`, `error`, and `ledger`.

Every successful ledger record has a stable plan index, capability name, source `vtoraya`, and status `applied`. A failing capability is recorded as `failed`; with `on_error: "rollback"`, the returned `value` is the original baseline and status is `rolled_back`. With `on_error: "raise"`, the runtime raises a Reaper runtime error. Execution-limit failures are never converted into an ordinary rollback result.

For `guard_step`, an explicit fallback receives a fresh copy of the pre-step state. The failed primary callback cannot mutate that copy through its argument and contaminate the fallback input.

The reference runtime snapshots only bounded Reaper data values: null, booleans, finite numbers, text, lists, tuples and text-keyed maps. Cycles, unsupported objects, excessive nesting, collection sizes and text lengths are rejected.

**Important effect boundary:** rollback restores the target data value represented by the Prism result. It cannot undo arbitrary I/O, FFI, network, clock, or other host effects performed by a callback through captured capabilities. Callbacks used in a reversible Prism must therefore be side-effect-free with respect to external state, or must use an independently explicit compensating protocol. The current reference-runtime slice does not provide static effect inference for Prism callbacks.

## Native C17 executor

The public ABI is `include/reaper/prism_runtime.h`; the implementation is `src/prism_runtime.c`.

- `reaper_prism_plan_v1_t` binds both anchors and an explicitly ordered capability-ID list.
- Osnova owns the original checkpoint, step bound, verification and recovery callbacks.
- Vtoraya owns caller-managed capability descriptors and callback data.
- No allocation, callback ownership transfer, or hidden buffer retention occurs.
- Checkpoint memory is caller-owned. The initial transaction checkpoint and per-step fallback checkpoint are separate buffers; the latter is required whenever a selected capability has a fallback.
- The two checkpoint extents must not overlap. The executor rejects aliased/overlapping buffers before running any capability.
- A failed callback restores the per-step checkpoint before fallback. If fallback or verification fails, the original Osnova checkpoint is restored.
- The C API is a native executor contract. It is not yet a lowering path from `.rpr` Prism expressions into native machine code.

## Verification

Reference-runtime regression coverage is in `tests/test_prism_runtime.py`; it exercises both tree-walk and VM dispatch. Native contract tests are in `tests/test_prism_runtime.c` and are registered as CTest target `native-prism-dual-anchor-runtime`.

Run the focused checks from the repository root:

```sh
python -m unittest tests.test_prism_runtime
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --target reaper-prism-runtime-tests
ctest --test-dir build -R native-prism-dual-anchor-runtime --output-on-failure
```

## Explicitly out of scope

This version does not add `anchor` or `prism` grammar productions, a complete static effect system, arbitrary plugin loading, async scheduling, durable cross-process checkpoints, automatic compensation for host effects, or native compiler lowering/bytecode parity for the C executor.
