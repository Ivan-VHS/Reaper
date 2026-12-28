# NEKO Polyglot Add-on v1

**Registry:** `reaper/neko_addon_registry.v1.json`  
**Schema:** `schemas/neko-polyglot-addon-registry.v1.schema.json`  
**Runtime facade:** `reaper/neko_addons.py`  
**CLI:** `reaper-neko addon`  
**Status:** NEKO-hosted versioned add-on; normalized catalog and bounded reference-runtime epoch integration; foreign runtime adapters are catalog-only.

The original workbook filename and worksheet labels remain unchanged as source provenance. The historic catalog entry previously identified as `neka` is now exposed as `neko` under the NEKO add-on; its old sheet identifier remains only as source provenance. The standalone NEKA module and command have been retired.

## 1. Source normalization

The supplied workbook contains 64 worksheets: 63 module sheets and one dashboard. Each module sheet repeats 126 numbered template rows. The integration collapses the 7,938 rows into 63 module records and preserves exact module names and vocabulary.

The workbook's four status strings (including "Эталон" and "Верифицировано"), four execution levels, generated ABI symbol names and numerical SLA/arena samples are source metadata only. They do not prove that the named feature, target or performance level exists in the repository. The sample values are retained as illustrative ranges, not as runtime limits or benchmarks.

## 2. Canonical Reaper compatibility

NEKO polyglot add-on is a profile/catalog for Reaper, not a second compiler or independent language:

- source files remain `.rpr`; `code.neka.rpr` is an ordinary Reaper source filename;
- the selected grammar remains `reaper-core-v1`;
- `::` remains the canonical composition operator;
- the workbook's `~>` is kept as documentation metadata and is **not** accepted as a Reaper pipeline operator;
- `bind!` is catalog metadata, not an executable keyword or statement;
- the МОСТ words continue to use the exact, versioned alias registry; this catalog does not add a parallel parser or infer Russian inflections.

These constraints preserve existing source compatibility and the rules in [Language Canon](LANGUAGE_CANON.md).

## 3. Reuse of implemented runtime contracts

The new `NekoAddonExecution.run_epoch` facade composes two existing reference-runtime primitives:

1. `EpochArena` provides a bounded Python reference-lifetime group. It holds strong references and releases them on close; it is not a native arena allocator and does not claim zero-copy memory.
2. `RuntimeTransaction` stages JSON-compatible state, validates the staged checksum, commits one generation, and rolls back when the operation raises.

The callback may retain temporary objects, stage a nested state patch or bind a state key. On success, the transaction is committed and the epoch is closed. On failure, staged state is rolled back and the epoch is still closed. The transaction facade deliberately does not expose commit/flash methods to the callback.

The capability family continues to rely on the existing [CapabilityAuthority](../reaper/capabilities.py) and the C17 [Polyglot Runtime Bridge](POLYGLOT_RUNTIME_BRIDGE_V1.md). The C bridge's exact language/runtime registration, registry sealing, operation capability mask and host authorization callback remain authoritative. This integration does not manufacture capability tokens or mark adapters verified.

## 4. Foreign language adapters

The 14 adapter families in the workbook are visible in the registry and through `reaper-neko addon list --category language-adapter`. Every family is marked `catalog-only`. No runtime is auto-discovered, installed, loaded or executed. A family becomes executable only after a real adapter is registered with the existing bridge and passes host verification, budget enforcement and positive/negative conformance tests.

## 5. NEKO host contract

The catalog is loaded through the existing NEKO package. It is not a second compiler, language or independent runtime. Use the NEKO command surface:

```sh
reaper-neko addon validate
reaper-neko addon list
reaper-neko addon list --category language-adapter
reaper-neko addon show flow --json
```

The native C17 contract in `include/reaper/neko_addon.h` validates add-on IDs, API version, category and readiness. Metadata cannot promote a foreign adapter to executable status.

## 6. Use

```sh
reaper-neko addon validate
reaper-neko addon list
reaper-neko addon list --category language-adapter
reaper-neko addon show flow --json
python -m unittest tests.test_neko_addons
```

Python API:

```python
from reaper.neko_addons import NekoAddonExecution, NekoAddonRegistry

registry = NekoAddonRegistry.load()
flow = registry.get("flow")

receipt = NekoAddonExecution.run_epoch(
    {"frames": 0},
    lambda epoch: epoch.patch(("frames",), 1),
)
assert receipt.snapshot.payload["frames"] == 1
```

The Python reference epoch is a bounded orchestration helper, not a hard-real-time path. Do not call it from audio callbacks, IRQs or other latency-critical code. Native zero-copy SHM, SIMD, network isolation, DAP unification, foreign compilers and the workbook's generated `neko_addon_abi::*` symbols remain separate implementation projects.


The `.neka.rpr` suffix remains a valid ordered role composition (`ne` + `ka`) in Reaper source tooling. It is not the name of the retired standalone catalog and is not rewritten by this product migration.
