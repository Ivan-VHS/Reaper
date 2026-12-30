# Reaper Stream Processing — native frontend slice v1

**Contract:** `reaper.stream-processing.native-frontend/v1`  
**Status:** experimental, structural frontend only  
**Compatibility:** Semantic Core v1 is unchanged; its canonical data-flow operator remains `::`.

## Delivered in this slice

This opt-in C17 library adds two entry points:

- `reaper_stream_parse_source()` parses top-level `flow` and `stage` declarations from the Stream Processing proposal. It records flow names, the first typed parameter, input/output type expressions, stage identifiers, and source spans.
- `reaper_neka_validate_source()` validates the registered composite `.neka.rpr` extension and a `neka_manifest` with a plain identifier name, `major.minor` API version, and unique non-empty export list.

The parser delegates tokenization and UTF-8 validation to the repository's canonical lexer. The extension check delegates filename policy to the existing extension registry. The parser applies bounded capacities (64 flows, 128 stages per flow, 16 levels of generic nesting, 96 bytes per type expression, and 64 exports per manifest).

## Deliberate non-goals

This is not the complete 60-point implementation and does not promote the proposal to normative language syntax. It does not lower a flow body to IR, type-check stage-to-stage compatibility, execute stages, evaluate pre/post contracts, parse arbitrary expressions/lambdas, implement incremental reparsing, generate a Python/C17 VM parity result, or expose these APIs through the CLI/LSP/Studio. It therefore does not claim production readiness or runtime parity. Those require a versioned semantic contract and dedicated conformance/runtime work.

## Build and test

The CMake target is opt-in by linkage and leaves existing core users untouched:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --target reaper-stream-profile-tests
ctest --test-dir build -R native-stream-profile --output-on-failure
```

## Stable diagnostics

The parser emits stable identifiers in the `RPR-SP-*` family; manifest validation uses `RPR-NEKA-*`. The API also returns a typed error enum and a bounded source span. Invalid UTF-8 is rejected by the canonical lexer before structural parsing.

## Fixtures

- `examples/stream_profile/native_minimal.rpr` — a small flow with explicit pipeline stages.
- `examples/extensions/synth_nodes.neka.rpr` — a valid extension manifest fixture.

Both fixtures are structural examples, not executable programs or ABI-loaded extensions.
