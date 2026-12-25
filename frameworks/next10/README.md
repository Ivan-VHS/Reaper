# Reaper Next10 Framework Family

**Contract:** `reaper.next10-framework-family.v1`  
**Source language:** Reaper (`.rpr`)  
**Entrypoint:** `frameworks/family_next10.rpr`  
**Standard-library facade:** `stdlib/next10.rpr`

Next10 is a second, separately importable family. It does not replace or alter the original ten-framework family. Every module owns one focused, pure policy surface and can be imported without loading the other modules.

| Framework | Domain | Core contract |
|---|---|---|
| Flow123 | Workflow | Ordered stages, backward-only dependencies, ready-stage selection |
| RepRep | Replication | Bounded repeat plans, unique replica keys, stable de-duplication |
| Beppo Grillo | Events | Monotonic event sequences, subscription validation, bounded delivery plans |
| Silican | Typed data | Schema validation, record/type validation, field projection |
| So Sweetie | Results | Explicit Result values, mapping, fallback and error accumulation |
| Pacific Planet | Distributed policy | Node/link checks, region-diverse replica selection, majority quorum |
| JUI-fennemen | UI state | Declarative state descriptors, transition validation and state reduction |
| HlopCHINSO | Bulk data | Contiguous chunk manifests, indexed lookup and backpressure decisions |
| BARRE | API boundaries | Route-table validation, route lookup and quota admission |
| Treath | Cooperative concurrency | Task dependency validation and resource/isolation-bounded ready batches |

## Import

```reaper
import "stdlib/next10.rpr" as next10

make pipeline := next10["get_framework"]("Flow123")
make plan := pipeline["validate_flow"]([
    ["load", []],
    ["parse", ["load"]],
    ["emit", ["parse"]]
])
emit plan[0]
```

## Shared rules

- Each source module contains its own public API and owns its behavior.
- Inputs are explicit lists and scalar values. Results carry structured success flags and error lists.
- Ordering is deterministic. APIs do not inspect the host, access files, use the network, launch processes, create threads, load libraries or touch devices.
- A plan is not execution. Pacific Planet does not replicate data; Beppo Grillo does not operate a broker; Treath does not start threads; BARRE does not listen on sockets.
- Host effects require explicit versioned adapters and capability grants. Runtime scheduling remains owned by ДОМ.
- The Python reference runtime is the behavioral target for this source slice. Native C17 in this family is limited to immutable discovery metadata and catalog integrity; it does not execute the Reaper module functions.

## Verification

Run the source-level smoke suite through the reference runtime:

```sh
python -m unittest tests.test_next10_frameworks -v
```

Run the native discovery registry check through CMake/CTest:

```sh
cmake -S . -B build
cmake --build build --target reaper-next10-framework-tests
ctest --test-dir build -R native-next10-framework-registry --output-on-failure
```

The implementation does not claim native-AOT parity for these list-oriented modules.

## Runtime-evolution policy additions

The existing framework ownership remains unchanged:

- Beppo Grillo validates non-empty update-stream policies and derives per-topic admission decisions.
- So Sweetie adds ordered best-effort selection with an explicit fallback and retained failure records.
- HlopCHINSO adds deterministic growth shaping against a pending-work ceiling and admission quantum.

The related Portable Bortable and Porteo modules add strict target-capability audits and bounded additive component-registry planning, respectively. These are policy functions and immutable plans; they do not start components, update a live broker or allocate payloads.
