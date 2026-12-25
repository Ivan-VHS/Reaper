# Unified Documentation and Semantics Standard

**Canonical specification:** [Ivan-VHS Unified Documentation and Semantics Standard v1.2](https://github.com/Ivan-VHS/DAK/blob/main/docs/UNIFIED_DOCUMENTATION_STANDARD.md).

This local page delegates shared terminology, maturity states, evidence hierarchy, compression, monolithization and unification to the DAK canonical standard. It is not a competing copy.

## Reaper application

- **Canonical owners:** Semantic Core and grammar profiles own language meaning; compiler and runtime contracts own execution boundaries; ABI/schema documents own external layouts; conformance tests own exercised examples.
- **Compression:** remove repeated prose, but preserve grammar, precedence, diagnostics, source spans, IR/VM behavior, resource bounds, effect rules, ABI layouts and platform qualifications.
- **Monolithization:** consolidate each language topic around a canonical contract and conformance suite; do not merge grammar, semantics, runtime, backend and Studio behavior into one undifferentiated specification.
- **Unification:** use exact Reaper spelling, .rpr/.ka file profiles, operator semantics, stable diagnostic IDs and shared maturity vocabulary across code, docs, examples and translations.

Python reference execution, native C17 subsets, Windows Studio, optional native FFI and hardware adapters remain distinct surfaces with explicit maturity. See [Documentation Control](DOCUMENTATION_CONTROL.md) and [Documentation Compression and Integrity Standard](DOCUMENTATION_COMPRESSION_STANDARD.md) for local gates.
