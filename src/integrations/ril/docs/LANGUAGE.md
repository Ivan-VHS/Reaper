# RIL language reference — v0.1

## Lexical rules

- UTF-8 source; one instruction per line.
- `#` begins a line comment.
- Names use ASCII letters, digits and `_`; first character must be a letter or `_`.
- SSA values begin with `%`.
- A function begins with `fn name(parameters) -> result {` and ends with `}`.
- Every function begins with `entry:`. Each basic block must end with exactly one terminator.
- Types are `void`, `ptr`, `i1`, `i8`, `i16`, `i32`, `i64`, `i128`. `void` is only a return type.

## Declarations

```ril
module module_name

fn mix(left: i32, right: i32) -> i32 {
entry:
    %out = xor %left, %right
    ret %out
}

extern fn abs(value: i32) -> i32
```

External declarations must appear in the same module as calls to them. In v0.1, the external call boundary uses ordinary platform C ABI scalar and pointer arguments.

## Values and operations

```ril
%limit = const i64 4096
%is_zero = icmp eq %limit, %limit
%small = trunc i8 %limit
%wide = zext i64 %small
%sign_wide = sext i64 %small
```

The compiler checks widths and signedness-sensitive operation selection. `icmp` predicates are `eq`, `ne`, `ugt`, `uge`, `ult`, `ule`, `sgt`, `sge`, `slt`, `sle`.

Arithmetic/bitwise operators require equal integer operand types wider than `i1`:

`add sub mul udiv sdiv urem srem and or xor shl lshr ashr`

`zext` and `sext` require a wider destination; `trunc` requires a narrower destination.

## Memory

```ril
%slot = alloca i64
store i64 %value, %slot
%loaded = load i64, %slot
%next = gep i8, %base, %offset
```

`alloca` allocates in the current function's stack frame. `load`/`store` are explicit and use `ptr`; `gep` scales the index by the supplied element type. As in C and assembly, arbitrary pointer use can cause undefined behavior or a process fault. RIL 0.1 does not insert bounds checks.

## Control flow

```ril
br next_block
cbr %condition, yes_block, no_block
ret %value
ret void
unreachable
```

`cbr` accepts only `i1`. Branch targets must exist in the current function. A block may not contain instructions after its terminator.

## Calls

```ril
%answer = call i64 @calculate(%left, %right)
call void @notify(%pointer)
```

A call must match a declared function's argument count, parameter types and return type. A non-void call must bind its result; a void call must not.

## Deliberate exclusions in v0.1

No inline assembly, physical register names, naked functions, interrupt handlers, atomics, SIMD/vector types, floating point, variadic functions, global variables, exception handling or linker-script language. These need explicit semantics and target-specific tests before becoming stable language features.
