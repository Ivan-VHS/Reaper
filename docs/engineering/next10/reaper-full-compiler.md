# Reaper full-compiler development forecast

**Task:** turn existing Reaper-authored compiler slices into a connected, evidence-gated toolchain.  
**Primary workstream:** Language Engineering.  
**Current increment:** host C17 runtime and reaper compile command.  
**Base revision:** 4a8f25db6bbd2afe5599989f8617166b8851d21c.

## Known / Inferred / Unknown

- **Known:** Reaper owns a reference lexer/parser/runtime, bytecode VM, typed/checking modules, a Reaper-written compiler pipeline, and a host C17 compiler slice.
- **Known:** selfhost/compiler.rpr connects source analysis, Typed AST construction, CFG/IR lowering, verification, optimization and C17 emission for a restricted scalar subset.
- **Known:** the C17 emitter embedded integer helpers in generated source; generated output was tested by a separate harness, not exposed through a stable reaper compile command.
- **Known:** native DABI64/LIR, ELF writer/linker and loader components have separate interfaces and qualification evidence. They must not be conflated with the Reaper-authored C17 path.
- **Inferred:** keeping Reaper as semantic owner while extracting bounded C runtime primitives is the least disruptive bridge to a more complete self-hosted compiler.
- **Unknown:** complete semantic parity between tree-walk, VM, self-hosted compiler and every target; these require their own differential and end-to-end suites.

## Ten-stage rolling horizon

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Connect Reaper-authored compiler to a public CLI and a shared checked C17 runtime | reaper compile emits C17 or a host executable; C arithmetic runtime passes boundary tests | Keep source parsing/lowering in Reaper; do not duplicate it in the host wrapper | High | In progress |
| 2 | Expand compiler AST/Typed AST coverage to declarations, function signatures and nested scopes | Differential fixtures against reference runtime; stable source diagnostics | Unresolved type/overload behavior remains explicit | Medium | Predicted |
| 3 | Add effect-aware function/call lowering and complete CFG/SSA invariants | Verifier rejects malformed calls, dominance and invalid control-flow | Preserve evaluation order and trap behavior | Medium | Predicted |
| 4 | Add typed collections, string and iterator runtime contracts | Reaper source, C ABI and VM tests share one versioned runtime contract | Do not claim support before allocation/ownership and failure tests exist | Medium | Predicted |
| 5 | Add ownership, borrow/lifetime and deterministic drop lowering | Negative alias/lifetime tests and cleanup-on-error evidence | Keep unsafe/host effects denied by default | Low | Predicted |
| 6 | Unify bytecode VM and native backend consumption of canonical typed IR | Differential execution corpus matches values, output, errors and resource accounting | Preserve legacy IR migration and compatibility | Medium | Predicted |
| 7 | Add target-aware register allocation, stack layout and ABI lowering | Independent ABI vectors and call-frame boundary tests per target | x86-64 SysV and DABI64 remain distinct ABIs | Medium | Predicted |
| 8 | Connect verified native LIR to object emission and linker pipeline | Deterministic object bytes, relocation, symbol and malformed-object tests | Existing ELF tools are not assumed connected to Reaper source output | Medium | Predicted |
| 9 | Add debug metadata, source maps, unwind and reproducible build provenance | Source-level debugger frames map to emitted native code; clean rebuild hashes match | Do not infer machine-code locations from line/column-only bootstrap spans | Low | Predicted |
| 10 | Reach a reproducible self-host bootstrap (stage 0 -> stage 1 -> native stage 2 -> rebuild) | Compiler rebuilds itself and passes the same full conformance corpus across successive builds | Keep signed recovery bootstrap and Python reference fallback until parity is proven | Low | Predicted |

## Current increment acceptance

- Generated C17 imports one checked runtime API rather than embedding a second arithmetic implementation.
- The host CLI executes the Reaper-authored compiler and publishes outputs only after complete success.
- C and Python regression tests cover successful build, unsupported-feature rejection, arithmetic overflow, division by zero and signed boundaries.
- Completion reporting names exact CI checks and leaves all higher stages unverified until their own gates pass.
