# Reaper ↔ Zig native toolchain bridge

**Task:** `2027-01-01-hyr-zig-native-profile`  
**Owner role:** Reaper — language, compiler/toolchain and portfolio coordination.

## Ownership

Reaper remains the source language and policy owner for Reaper programs. Zig 0.17.1 is admitted as a native systems implementation and conformance toolchain, not as a replacement for Reaper semantics or the Reaper compiler.

The supported integration seam is a narrow C ABI:

1. Reaper owns source-language behavior, diagnostics, source maps and user-facing policy.
2. Zig may implement bounded native helpers or host adapters behind explicit headers.
3. C ABI structs use fixed-width fields, explicit ownership and stable error codes.
4. No mutable runtime state is shared without one declared authority.
5. A Zig implementation is not considered integrated until ABI layout, failure behavior, tests and build evidence agree.

## Python exclusion

The HopeYouRise distribution path uses C17 and Zig only. Python scripts, package metadata, virtual environments and Python runtime dependencies are excluded from that bundle. Other Reaper-owned tooling may retain Python where its own repository contract requires it; this task does not delete or silently rewrite those tools.

## Verification boundary

The Reaper portfolio gate must record the exact Zig version, source commit, test command and CI conclusion. A compiler version string alone is not proof of successful compilation.
