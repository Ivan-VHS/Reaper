# Repository change-plan implementation — wave 1

**Date:** 2026-12-28  
**Branch:** `maintenance/plan-wave-1-20261228`  
**Scope:** Compiler correctness and language-service consistency.

## Canonical ownership

Reaper remains the sole authority for source grammar, parsing, name resolution, type/effect semantics, stable diagnostics and typed FlowIR. CLI, Studio, LSP and DAP must call the same compiler services rather than maintaining parallel language interpretations.

## Wave 1 acceptance

- [ ] Add negative parser cases for empty input, malformed tokens, nested constructs, `::` composition and invalid source spans.
- [ ] Require stable diagnostic identifiers and source ranges for malformed programs.
- [ ] Fail closed when FlowIR invariants, capabilities, bounds or target constraints are not satisfied.
- [ ] Keep I/O, process, device and network effects explicit; denied capability must not fall back to ambient authority.
- [ ] Validate each advertised object/ELF/DABI64 target through its own conformance fixture.
- [ ] Keep application integrations (DIND, SAM, Pytyliki and DAK) as consumers of the language/runtime contracts, not compiler forks.

## Existing verification entry points

```sh
python -m pip install -e .
python -m reaper --check examples/flow.rpr
```

Run the repository's targeted compiler, runtime, language-service and target-pack workflows before claiming support for a new backend.

## Maturity rule

A parser/type-checker result, a reference runtime, native code generation, self-hosting and a desktop package are separate maturity claims. This wave does not promote one into another.
