# Reaper Technical Vocabulary — 400 Modules

This catalog converts the supplied 400-term glossary into Reaper-native source modules.

## Layout

- `modules/<layer-id>/rpr-tvt-NNNN.rpr` — one independent `.rpr` file per source term.
- `layers/<layer-id>.rpr` — one layer manifest and membership integrity contract.
- `index.rpr` — canonical registry, exact lookup, layer filtering and conformance report.
- `../../tools/technical_vocabulary_check/` — bounded C17 structural checker.

## Contract

Every term module exports `vocabulary_term_module()` and `vocabulary_term_module_valid()`. Its record preserves the source wording, canonical label, parsed parenthetical aliases, stable term ID, layer, exact path and explicit `metadata_only` maturity marker.

The source list supplies names and aliases, not implementation requirements. These modules are catalog contracts; they do not claim that LLVM, network stacks, Kubernetes, cloud services, machine-code backends or other named technologies are implemented.

## Verify

```sh
python -m reaper --check domains/technical_vocabulary/index.rpr
python -m reaper domains/technical_vocabulary/index.rpr
python -m reaper --engine vm domains/technical_vocabulary/index.rpr
```

The dedicated workflow compiles the C17 checker, runs regression tests, validates all 400 module paths and parses each `.rpr` source file.
