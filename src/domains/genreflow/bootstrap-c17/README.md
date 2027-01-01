# C17 bootstrap source bundle

`source.tar.gz` is the clean source-only archive of GENREFLOW 0.1.0-alpha.
It intentionally excludes generated executables, object files and build
folders. Its SHA-256 is recorded in `SOURCE-SHA256SUMS`.

Extract with:

```sh
tar -xzf source.tar.gz
cmake -S genref-bootstrap -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```

The bundle is a migration/bootstrap implementation. Reaper's `.rpr` contract
and its conformance suite remain the canonical ecosystem policy boundary.
