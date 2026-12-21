# Reaper compiler release candidate v1 — scope and gate

**State:** pre-release candidate increment; not a stable compiler release.
**Implementation:** Reaper-authored compiler in selfhost/compiler.rpr.
**Conformance:** selfhost/compiler_pipeline.rpr, selfhost/compiler_c17_smoke.rpr, selfhost/compiler_c17_text_smoke.rpr, and tests/test_selfhost_c17_codegen.py.

## Release profile

This candidate freezes a deliberately bounded scalar source subset:

- immutable/mutable declarations, assignments, integer/bool/text literals and typed emit;
- signed i64 arithmetic and same-type scalar comparisons;
- when/otherwise and loop while;
- ordered name resolution, block-local declaration scope and explicit type/mutability diagnostics;
- verified multi-block reaper.ir.v1 with branch/jump/return terminators;
- explicit storage slots for mutable values crossing basic-block boundaries;
- host C17 source emission and host-compiled executable smoke coverage.

The compiler implementation—lexing, parsing, semantic checks, typed nodes, CFG lowering, IR validation and C17 emission—is authored in Reaper. Python is retained as the bootstrap interpreter/CI host driver; this is not yet a Python-free bootstrap.

## Execution and arithmetic contract

The Reaper-authored C17 emitter emits one translation unit with a main entry. It uses checked i64 add/subtract/multiply, checks division and modulo by zero, protects the INT64_MIN / -1 case, and implements floor division/modulo consistently with the reference semantics. Integer and boolean emit operations print decimal values. Text constants are emitted as escaped C string literals; text bindings use const char pointers, and text emit writes the string followed by a newline. Runtime arithmetic or output failure returns a non-zero process status. Runtime text concatenation, indexing and owned/dynamic string storage remain outside this slice.

The host C compiler is responsible for machine-code generation and the host process ABI. The artifact returned by compile_c17 is C17 source, not an ELF/PE/Mach-O object, a linked binary or cross-target machine code.

## Explicit exclusions

The release profile does not claim support for:

- functions/craft bodies, parameters, calls, closures, imports/exports or module linking;
- list/indexing/each, aggregates, generics, ownership or exception handling;
- floating-point native emission and runtime text operations such as concatenation or indexing;
- dominance proof, branch-sensitive SSA, phi construction/elimination or optimization over multi-block CFG;
- register allocation, target instruction encoding, object writers, relocation, linker, loader or a Reaper-native executable runtime;
- canonical UTF-8 byte spans/source maps or full structured diagnostic related-location tuples;
- Python-free bootstrap or whole-language backend parity.

Multi-block optimization is deliberately an identity pass until CFG dataflow and dominance are implemented. The existing constant-folder/DCE is retained for the proven one-block linear subset.

## Required acceptance evidence

A candidate build must:

1. execute the Reaper-authored compiler conformance fixture;
2. reject unsupported dynamic text operations and malformed conditions with stable diagnostics;
3. compile the generated C17 source under a host compiler with strict warnings;
4. execute the generated loop/conditional integer program and generated escaped-text/branch program with their exact expected output;
5. pass the dedicated Linux/macOS/Windows host workflow;
6. pass required repository gates, release-readiness traceability and a clean-checkout repeatability run.

The focused C17 smoke test is wired into the repository's three-host compiler workflow. A red or unexecuted required check is not treated as evidence.

## Release decision

This document defines the candidate scope; it does not certify release readiness. Do not publish a stable tag or mark the full Reaper compiler complete until all required checks pass and the explicitly excluded features are either implemented or excluded by an approved, versioned compatibility profile. The repository-wide native C build and the Python-free bootstrap are independent release blockers until their own gates pass.
