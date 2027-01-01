# Reaper bootstrap division module

Owns the native C17 bootstrap implementation of checked Euclidean integer
division, divisibility checks and balanced contiguous partition planning.

## Boundary

- Public header: `<reaper/division.h>`
- Build target: `reaper_division`
- Implementation: `src/division.c`
- Verification: `tests/test_division.c`

The module uses only the C runtime and fixed-width integer types. It does not
depend on the lexer, parser, compiler IR, runtime, host adapters or Pytyliki.

## Compatibility

The aggregate native bootstrap target `reaper_core` publicly links
`reaper_division` so existing consumers retain access to the API. The focused
division test links directly to `reaper_division` to verify the module in
isolation. This module is compatibility/bootstrap infrastructure; it does not
define or extend Reaper language semantics.

## Build

```sh
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --target reaper_division reaper-division-tests
ctest --test-dir build -R native-division --output-on-failure
```
