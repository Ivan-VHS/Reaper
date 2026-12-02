# Native build cache v1

**Status:** opt-in cache for the existing single-source native C17 backend. This is not yet a project-wide incremental module graph.

## Use

```sh
reaper program.rpr --native build/program --cache-dir .reaper/cache/native
```

Run the same source, compiler and optimization profile again to reuse the verified executable:

```sh
reaper program.rpr --native build/program --cache-dir .reaper/cache/native --optimization 2
```

The cache is disabled unless `--cache-dir` is supplied. The directory is local and disposable; delete it at any time to force a clean build. `--cache-dir` is accepted only with `--native`.

## Cache identity

Each content-addressed cache key includes:

- Exact UTF-8 source digest and generated C17 source digest.
- Resolved compiler path and SHA-256 of the compiler executable.
- C17 command flags and optimization level.
- Build host system and machine.
- Compiler search and include/link environment: `PATH`, `CPATH`, `C_INCLUDE_PATH`, `LIBRARY_PATH`, `SDKROOT`, `COMPILER_PATH` and `GCC_EXEC_PREFIX`.

Changing any keyed input creates a different cache entry. No compiler version command is executed for discovery; the compiler itself is hashed and invoked only on a cache miss.

## Integrity and failure behavior

A cache entry contains the executable and a versioned JSON manifest. The manifest binds the executable's SHA-256 to the cache key and build identity. The executable is re-hashed before reuse. Symlinked cache executables/manifests are rejected.

- A valid hit is copied to a temporary file beside the requested output, then atomically replaces the destination.
- A miss compiles the generated C17 source with an argument vector (no shell).
- A corrupt or stale entry is quarantined and rebuilt.
- A cache write failure does not fail a successful compilation.
- The requested output is only replaced after the compiler has produced a valid executable.
- Temporary build and cache directories are isolated per build, so concurrent builds for different destinations do not share mutable compiler inputs.

Individual cache files are bounded to 512 MiB during hashing. The cache does not execute binaries during validation.
The SHA-256 check detects accidental corruption and binds an artifact to its recorded build identity; it is not a digital signature. Treat the local cache directory as user-owned build output, not as a trusted software distribution channel.

## Scope and limits

The current Reaper native backend compiles one `.rpr` source unit to generated C17 and then to a host executable. This cache avoids repeating that single-unit compilation when all keyed inputs match. It does not yet cache parsed ASTs, IR/MIR/LIR, transitive module graphs, LSP state or multi-file link products. Those belong to the incremental dependency graph in the wider toolchain roadmap.

The Python reference runtime remains separate. The cache does not make the native subset feature-complete or imply ABI parity with Duck OS.
