# Kaskad cascade runtime v1

## Scope and ownership

Reaper owns the executable graph semantics and deterministic orchestration. Kaskad remains the source of mathematical definitions, algebraic claims, proof records and research evidence. The native K3 arithmetic implementation in the Kaskad repository is unchanged by this slice.

This change adds a bounded C17 graph-analysis kernel to Reaper and a matching \`.rpr\` contract module. It does not rewrite Kaskad mathematical source material, add another Python engine or promote computational output to proof.

## Implemented C17 surface

- Typed edge vocabulary: \`DATA\`, \`GUARD\`, \`INVALIDATE\`, \`MOD_RESIDUE\` and \`FALLBACK\`.
- Domain descriptors for \`Z/mZ\`, prime \`GF(p)\` (degree one) and custom number-theory descriptors with an axiom hash.
- Overflow-safe modular addition and modulus compatibility classification (\`IDENTITY\`, \`LIFT\`, \`PROJECT\`).
- Deterministic Tarjan SCC analysis and a stable topological order of the SCC condensation graph.
- Cycles accepted only with per-node positive step budgets bounded by the domain maximum and a matching modular convergence descriptor.
- Deterministic invalidation closure over \`INVALIDATE\` edges, with monotonic epoch checks.
- Stable FNV-1a state fingerprint over epoch and nodes ordered by \`(strata, node_uid)\`.
- Caller-owned fixed-capacity workspace; the core performs no heap allocation, file I/O, network I/O or process execution.

## Explicit limits

- The first finite-field arithmetic surface supports \`GF(p)\` only. Extension fields \`GF(p^k)\` for \`k > 1\` return an explicit unsupported status.
- Custom number-theory descriptors are identity-compatible only when both domain ID and axiom hash match. Their rule evaluators and rewrite termination proofs are not implemented here.
- Graph analysis validates cycle budgets and modular convergence metadata; it does not execute arbitrary node callbacks or prove evaluator monotonicity.
- The state fingerprint is deterministic but non-cryptographic and is not mathematical proof evidence.
- The C API is linked into \`reaper_core\`; an in-language \`.rpr\` FFI call path and full Python/C17 differential VM execution are not yet exposed by this slice.

## Build and verification

The top-level Reaper C17 build registers \`reaper_kaskad_cascade\` and the \`native-kaskad-cascade-v1\` CTest target. The Kaskad differential workflow also syntax-checks \`ecosystem/kaskad/cascade_graph.rpr\`.

Run locally:

\`\`\`sh
cmake -S . -B build-native -DREAPER_BUILD_TESTS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-native --target reaper-kaskad-cascade-tests --parallel 2
ctest --test-dir build-native -R native-kaskad-cascade-v1 --output-on-failure
python -m reaper --check ecosystem/kaskad/cascade_graph.rpr
\`\`\`

A passing CTest run establishes only the finite software behaviors in its fixtures. It does not establish a theorem, production VM integration, or support for field extensions/custom evaluators.
