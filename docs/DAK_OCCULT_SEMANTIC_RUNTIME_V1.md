# DAK Occult Semantic Runtime v1

**Purpose:** map each supplied term to an individually callable Reaper function and a stable DAK semantic operation.

This is a language/runtime extension, not an atlas or passive glossary. It does not alter Reaper's lexer or grammar: the terms are UTF-8 runtime symbols resolved by the explicit dispatch API. Every unique registered term has its own exported Reaper `craft` wrapper and stable numeric symbol ID.

## Contract

- Schema: `reaper.dak-occult-runtime.v1`
- Registry: `language/dak_occult_symbols.v1.json`
- Reaper module: `stdlib/dak_occult.rpr`
- OS implementation: DAK C11 host/user-space policy library `dak_occult_runtime`
- Capabilities: none; no ambient file, network, device, process or kernel access.

## API

```reaper
import "stdlib/dak_occult.rpr" as occult

make route := occult["occult_dispatch"]("люцифер", [])
make exact := occult["occ_0001_lyutsifer"]([])

emit occult["occult_runtime_info"]()
emit route
```

Every per-term function accepts one bounded context list (0–16 values) and returns the same versioned result envelope. `occult_dispatch(term, context)` resolves the UTF-8 term, then invokes its registered function.

## Semantic handlers

| Handler | DAK operation | Meaning |
|---|---|---|
| `lore_entity` | `lore.entity.resolve` | Resolve a mythic/folkloric entity into a symbolic model. |
| `cosmology_node` | `cosmology.node.resolve` | Resolve a mythic afterlife/place/concept as a narrative node. |
| `symbolic_model` | `symbol.resolve` | Return a symbolic/religious-literary representation. |
| `culture_reference` | `culture.reference_only` | Historical/cultural reference; no ritual is performed. |
| `narrative_motif` | `narrative.motif.resolve` | Resolve imagery, mood or literary motif. |
| `health_gate` | `health.safety.notice` | Safety notice; never diagnoses possession or replaces medical care. |
| `hazard_gate` | `safety.hazard.notice` | Hazard notice; never provides preparation, extraction, dosage or use instructions. |
| `harm_gate` | `safety.harm.reject` | Explicitly blocks requests to enact violence, torture, sacrifice or injury. |

The first five handlers yield a deterministic local semantic record. Health/hazard handlers return a safety-gate result. Harm handlers return a denied result. None of the handlers performs a real-world ritual, opens a device, starts a process or changes privileged OS state.

## DAK C11 service API

`dak_occult_runtime` publishes the same IDs and handlers through:
- `dak_occult_symbol_count()`
- `dak_occult_symbol_at(index)`
- `dak_occult_find_term(utf8_term)`
- `dak_occult_find_id(symbol_id)`
- `dak_occult_dispatch(utf8_term, context_bytes, result)`

The native C API expects the canonical lower-case UTF-8 spelling for exact lookup. Reaper normalizes case with its reference runtime before dispatch. C dispatch only creates a bounded result record; `host_action_performed` remains false and `required_capabilities` is zero.

## Build and test in DAK

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --target dak_occult_runtime_tests --parallel
ctest --test-dir build -R dak-occult-runtime --output-on-failure
```

The integration is a host-testable user-space policy library and Reaper source module. It is not kernel code, not a DABI64 syscall implementation, and not a claim that the DAK image has already been rebuilt or boot-tested.
