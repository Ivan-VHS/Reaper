# Reaper scalar runtime core v1

**Canonical implementation:** `selfhost/runtime_core.rpr`  
**VM consumer:** `selfhost/bytecode_vm.rpr`  
**Native implementation anchor:** `src/compiler_runtime.c` / `include/reaper/compiler_runtime.h`  
**Status:** bounded scalar-runtime slice; not a claim of complete self-hosting or a full native runtime.

## Value domains

The shared runtime contract distinguishes exact integer values from floating-point and non-numeric values.

| Type | Valid range |
|---|---|
| `i64` | `-9223372036854775808 .. 9223372036854775807` |
| `u64` | `0 .. 18446744073709551615` |

The Reaper source validators reject fractions, values outside the declared width and values of another runtime kind before arithmetic is attempted.

## Arithmetic semantics

The Reaper source module owns the reference semantics:

- Signed `i64`: checked addition, subtraction, multiplication, floor division and floor modulo. Division by zero and the `INT64_MIN / -1` overflow are errors.
- Unsigned `u64`: checked addition, subtraction, multiplication, integer division and modulo. Overflow, underflow and zero divisors are errors.
- Comparisons return booleans; unsupported operations return structured errors.
- Runtime operations return `["OK", value]` or `["ERR", stable_code, message]`.

The expression bytecode VM delegates `u64` `+`, `-`, `*`, `//` and `%` to this module rather than maintaining a second implementation of overflow and divide-by-zero policy. Its separately bounded exponentiation operation remains in bytecode v1.

## Native C17 mirror

The native compiler-runtime library exposes checked `u64` operations and decimal formatting through the C API. As with the existing `i64` API, a failed operation leaves its output parameter or destination buffer unchanged. The C API is a native implementation anchor for this contract; it is not evidence that every Reaper backend currently emits calls to these helpers.

## Verification

- `selfhost/runtime_core_tests.rpr`: exact type/range checks and positive, negative and boundary arithmetic cases.
- `selfhost/bytecode_vm_tests.rpr`: bytecode-level unsigned arithmetic parity and overflow behavior.
- `tests/test_self_hosting.py`: executes both Reaper-authored conformance fixtures through the reference interpreter.
- `tests/test_compiler_runtime.c`: strict C17 arithmetic and output-buffer boundary checks.
- CTest target: `native-compiler-runtime-i64` (the existing stable test identifier; its coverage now includes both widths).

The whole runtime remains a bounded experimental language implementation. Native AOT parity, general-purpose memory ownership, host I/O effects, cross-target ABI execution and self-hosted bootstrap independence remain separate acceptance gates.
