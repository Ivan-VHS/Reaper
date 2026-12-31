# Reaper Zig native layer

This is the first executable Zig boundary for Reaper. It is a small, allocation-free
C ABI library for checked native size arithmetic; it does not replace Reaper's
canonical language, parser, runtime, C17 core or existing polyglot workers.

## Toolchain

The supported stable compiler is Zig **0.17.1**. Use the same pinned version in
local development and CI.

## Build and test

From this directory:

```sh
zig fmt --check build.zig src/root.zig
zig build test --summary all
zig build --summary all
```

The static archive is installed under `zig-out/lib`. Include
`include/ivhs_reaper_zig.h` from a C/C++ host and link the archive built for the
same target. Foreign runtimes should call only the C ABI and retain ownership of
their own memory.

## ABI rules

- Every exported entry point is versioned through
  `ivhs_reaper_zig_abi_version()`.
- No allocator, pointer ownership, exception or Zig runtime object crosses the ABI.
- Callers must pass valid pointers for the duration of each call.
- Status values are explicit and stable: 0 success, 1 invalid output pointer,
  2 arithmetic overflow.
- New functions require tests, a matching C declaration and an ABI compatibility
  review before they are used by production hosts.
