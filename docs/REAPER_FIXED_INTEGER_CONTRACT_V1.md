# Reaper fixed-width integer contract v1

**Status:** source slice added; CI verification required.  
**Canonical source:** `reaper/frameworks/06-basis/fixed_integer_types.rpr`.  
**Bootstrap bridge:** `is_integer(value)` distinguishes integer values from integral floats and booleans.

The standard-library module provides exact bounds and admission results for `i8`, `u8`, `i16`, `u16`, `i32`, `u32`, `i64` and `u64`. Rejected inputs return a structured status instead of silently narrowing.

The reference runtime and conservative type checker expose `is_integer(value)` as a pure builtin. It returns true for Python integer values, including the internal fixed-width integer subclass, and false for booleans and floating-point values such as `1.0`. This closes a numeric-kind ambiguity needed for exact fixed-width migrations.

The Reaper source contract has a standalone regression module and is run against both the tree-walk interpreter and bytecode VM in CI.

**Migration boundary:** this does not retire the Python bootstrap implementation or claim native C17 parity. Native lowering must independently pass the same signed/unsigned overflow vectors before the bootstrap implementation can be removed.
