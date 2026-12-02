# Reaper Native AOT Compiler

**Author and project maintainer:** Ivan-VHS  
**Status:** experimental, usable scalar AOT slice  
**Source language:** Reaper (.rpr)  
**Target:** C17, then the host platform's GCC- or Clang-compatible toolchain

## Purpose

The normative language contract is [Reaper Semantic Core v1](REAPER_SEMANTIC_CORE_V1.md). The Python interpreter is the temporary executable compatibility implementation and differential oracle; it does not define the language. The Native AOT path adds a separate, statically checked route for programs that fit a deliberately narrow scalar subset:

\`\`\`text
.rpr source
    -> existing Reaper lexer and parser
    -> source-located semantic and type checks
    -> deterministic C17 source
    -> local C compiler and linker
    -> host executable
\`\`\`

This is a compiler bridge, not a claim that the partial C17 expression IR has become a complete native runtime. It does not write ELF/PE/Mach-O files directly, implement DABI64, or replace the Python interpreter. The operating-system C toolchain owns target object generation and linking.

## Quick start

Emit inspectable C17 without invoking a compiler:

\`\`\`sh
python -m reaper examples/native_scalar.rpr --emit-c build/native_scalar.c
\`\`\`

Build a native executable:

\`\`\`sh
python -m reaper examples/native_scalar.rpr --native build/native_scalar
./build/native_scalar
\`\`\`

On Windows, use an executable name such as build/native_scalar.exe. A GCC- or Clang-compatible compiler named cc, clang, or gcc must be available on PATH. Set the CC environment variable or pass --cc to select the compiler. Use --optimization 0, 1, 2, 3, or s to select the optimization level. The special path - writes generated C17 to standard output.

The compiler is launched with an argument vector, never through a shell. The generated temporary C file is stored in a private temporary directory and removed after the build. The requested output path is explicit; the source file cannot be used as the output path. Builds happen beside the destination, then replace the target only after a successful compile, preserving an existing executable if compilation fails.

## Supported source subset

| Feature | Native AOT behavior |
|---|---|
| make / vary | Lexically scoped immutable/mutable bindings |
| change | Assignment to a previously declared vary binding |
| craft | Top-level functions with integer parameters; direct recursion is bounded; functions cannot emit or mutate globals |
| yield | Integer result on every control-flow path |
| emit | Integer, boolean, or string output at top level |
| when / otherwise | Conditional blocks |
| loop while | Bounded while loop |
| Expressions | +, -, *, //, %, **, comparisons, not |
| Strings | String literals and bindings; equality and output only |
| Integers | Checked signed 64-bit arithmetic; floor division and modulo follow Reaper semantics, while overflow and division by zero fail at runtime |
| Diagnostics | Unknown names, duplicate bindings, immutable assignment, bad arity and unsupported types are rejected before C generation |

Boolean values are represented as int64_t at the C ABI boundary. Function arguments and results are integers. Every function path must yield a value. Native functions cannot write output or mutate global bindings, keeping calls side-effect free. The generated runtime enforces a one-million-step limit and a 256-frame call-depth limit.

The native backend rejects `and` and `or` for now. Semantic Core v1 requires short-circuit operators to return the selected operand value; the current scalar C lowering would reduce them to a boolean. Accepting that lowering would create a semantic fork, so these expressions remain available through the tree-walk runtime and VM until operand-preserving native lowering is implemented.

## Explicit native-backend limits

This release does not natively compile each, lists, indexing, :: collection pipelines, ++ concatenation, decimal numbers, nothing, imports/exports, nested functions, closures, dynamic dispatch, asynchronous execution, effects, modules, or arbitrary FFI calls. A program using one of these features receives a source-located native-compiler diagnostic. Run it with the reference interpreter or VM instead:

\`\`\`sh
python -m reaper program.rpr
python -m reaper --engine vm program.rpr
\`\`\`

The backend does not infer that an unsupported construct is safe, and it does not silently route an unsupported expression through Python at runtime. Native programs use only the generated scalar runtime and standard C library output. There is no file, network, process, or hardware API in this subset.

## CLI backend selection

The run command exposes three explicit backend policies:

- `reaper program.rpr --backend=py` runs the Python tree-walk compatibility runtime.
- `reaper program.rpr --backend=native` compiles to a temporary host executable and runs it. Use the legacy `--native PATH` form when the compiled executable must be kept on disk.
- `reaper program.rpr --backend=auto` tries native compilation first. Unsupported source or a missing C toolchain is an error unless `--allow-fallback` is present. A found C compiler that fails to compile generated C is treated as a toolchain/backend defect and is never hidden by fallback.

Fallback is compile-time only. With `--backend=auto --allow-fallback`, the CLI prints an explicit warning (or records the fallback in JSON) and runs the complete program through the Python tree-walk runtime. A native executable that starts and then fails at runtime is **not** retried under Python; doing so could hide a real program failure or observable side effects.

The native run is bounded by a 60-second host timeout and the limits embedded in the generated scalar runtime. Python-specific `--steps`, `--items`, `--text-length`, `--heap-bytes` and `--open-resources` overrides cannot be combined with `--backend=native/auto`. The existing `--engine=treewalk|vm` switch remains available when no `--backend` is selected.

## Safety and reproducibility

- Compilation validates names, mutability, function arity and the supported scalar types before writing output.
- C source generation is deterministic for the same parsed AST and compiler version.
- Arithmetic helpers detect signed overflow, division by zero and invalid exponents rather than relying on C signed-overflow behavior.
- Floor division and modulo use the same sign convention as the Reaper reference runtime.
- The host compiler runs as a subprocess with an explicit argument list and a build timeout.
- No shell command, plugin, FFI library or external process can be invoked by a Reaper source program through this backend.
- The output executable is for the host target selected by the installed C compiler. Cross-compilation and reproducible binary toolchain pinning are separate work.

## Development gates

1. Treat Semantic Core v1 and the versioned conformance corpus as normative. Use the Python implementation only as a temporary executable oracle while implementations are brought into conformance.
2. Add a new construct only with a type rule, a defined runtime behavior, a negative test and a native execution test.
3. Extend the source map before introducing optimization passes so C diagnostics can be mapped back to .rpr locations.
4. Keep generated C inspectable through --emit-c.
5. Do not describe the backend as a direct ELF linker, a full native interpreter, or self-hosting. Those milestones require their own implementation and acceptance tests.

The current native AOT compiler analyzes the parsed AST directly; it does not yet consume the Python stack IR or a canonical Typed AST. The next gates are a versioned Typed AST, a shared verified IR contract, explicit runtime-call/effect contracts, collection lowering, ownership and deterministic drop, and only then additional machine-code/object backends. LLVM, WASM and JIT are roadmap targets, not current capabilities. Each milestone needs conformance tests before it is advertised.
