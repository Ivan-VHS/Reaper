# Native frontend fuzzing

The optional C17 fuzz target exercises the repository's production frontend code:

- `reaper_lex` for UTF-8 validation, tokens and byte spans;
- `reaper_parse_expression` for the expression grammar;
- `reaper_parse_program` for complete source units;
- `reaper_ast_write_json` for deterministic AST serialization.

It is an opt-in Clang/libFuzzer build; normal builds and public ABI do not change.

## Local run

```sh
cmake -S . -B build-fuzz \
  -DCMAKE_C_COMPILER=clang \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DREAPER_BUILD_FUZZERS=ON \
  -DREAPER_BUILD_TESTS=OFF
cmake --build build-fuzz --target reaper-native-frontend-fuzz --parallel
mkdir -p build-fuzz/artifacts
./build-fuzz/reaper-native-frontend-fuzz tests/fuzz/corpus \
  -runs=1000000 \
  -max_len=1048576 \
  -timeout=5 \
  -rss_limit_mb=2048 \
  -artifact_prefix=build-fuzz/artifacts/
```

The harness caps one input at 1 MiB, below the lexer's 16 MiB public source limit, to keep each fuzz iteration bounded. It skips inputs containing embedded NUL because the current lexer interface is NUL-terminated; the explicit-length FFI API has its own NUL rejection tests.

CI runs a short regression budget for pull requests and one million iterations on the scheduled job. Crashes, hangs, sanitizer findings and saved reproductions are CI failures/artifacts.

## Explicit coverage boundary

The C17 frontend and AST writer are covered by this target. The current repository does not expose a native bytecode deserializer/loader entry point in this pipeline, so this change does not claim fuzz coverage for bytecode loading. Add a separate harness when a bounded, versioned loader is implemented.
