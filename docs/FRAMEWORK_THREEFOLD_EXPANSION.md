# Three-layer framework expansion

This branch adds an allocation-free C11/C17-compatible scale core for contract validation, deterministic dependency resolution and runtime health evidence. It complements the existing 66-profile and runtime framework registries; it does not authorize callback loading, host dispatch, source mutation or merge operations. Existing framework maturity and evidence requirements remain authoritative.

Build and test with `cmake -S . -B build -DBUILD_TESTING=ON`, `cmake --build build`, then `ctest --test-dir build -R ivhs-framework-scale3-contracts --output-on-failure`.
