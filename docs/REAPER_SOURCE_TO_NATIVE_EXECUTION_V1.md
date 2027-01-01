# Reaper source-to-native execution vertical slice v1

**Status:** implemented, bounded, Reaper-authored AOT vertical slice.  
**Target:** `x86_64-unknown-linux-gnu`, System V AMD64, static ELF64 `ET_EXEC`.  
**Source profile:** signed `i64` literals, unary negation, binary `+`, `-`, `*`, and parentheses.

## What is now connected

```text
.rpr source expression
  -> Reaper lexer
  -> Reaper Pratt expression parser
  -> checked i64 literal conversion
  -> canonical Typed IR + source map
  -> verified HIR
  -> verified MIR
  -> verified LIR
  -> Reaper-authored x86-64 instruction encoder
  -> Reaper-authored static ELF64 image writer
  -> Linux process entry (_start)
  -> process exit status
```

The integration lives in `selfhost/native_expression_aot.rpr`. It consumes the existing frontend and target-qualified lowering/encoding modules; it does not invoke a C compiler, textual assembler, external linker, Python code generator, or dynamic interpreter to construct the executable image.

The output is a versioned `REAPER_NATIVE_EXECUTABLE_V1` envelope containing the typed module, verified LIR, machine-code artifact, static ELF64 artifact, and source provenance. Unsupported syntax is rejected with stable `RPR-AOT-SOURCE-*` diagnostics before an executable image is returned.

## Verification

Run the source-level conformance tests:

```sh
python -m reaper selfhost/native_expression_aot_tests.rpr
```

On Linux x86-64, the host integration test serializes the image emitted by the Reaper module, marks it executable, starts it directly, and verifies exit status `42`:

```sh
python -m unittest tests.test_native_expression_aot -v
```

The source-level test also checks deterministic repeated output, ELF identity, machine target, ABI identity, source-map coverage, `INT64_MIN`, and fail-closed behavior for division, strings, and malformed syntax.

## Exact boundary — not yet full self-hosting

This closes source-to-machine-to-process execution for a narrow expression language. It does **not** establish that the full Reaper compiler can compile itself or run without the transitional compatibility host.

Still-open engineering gates:

1. Extend the native frontend and lowering from expression ASTs to declarations, bindings, functions, calls, CFGs, loops, modules, collections, effects, and runtime services.
2. Extend machine code generation from a straight-line function to verified multi-block CFGs, branches, calls, stack-frame/ABI lowering, register allocation, and relocations.
3. Connect independently emitted object files to the Reaper ELF linker and loader; the current direct AOT profile intentionally emits one static executable segment with no unresolved relocations.
4. Remove the nested compiler helper/closure blocker in `selfhost/compiler.rpr`, complete its import and collection ABI, and compile that compiler from a Reaper seed.
5. Publish and pin a reviewed Stage-0 Reaper seed; pass Stage0 -> Stage1 -> Stage2 -> Stage3 with byte-identical rebuild artifacts, full Stage2 corpus execution, and Python absent.

The Python compatibility runtime currently orchestrates the test source files. That is a test-host fact, not part of the generated executable and not evidence of a Python-free bootstrap. The release/self-hosting status must remain **PARTIAL** until every gate above has independent execution evidence.
