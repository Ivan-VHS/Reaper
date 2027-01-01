# Reaper 8-Gate Verification Contract

Machine-readable specification: [bootstrap/gates.v1.json](../bootstrap/gates.v1.json)
Runner: [scripts/gates/run_all_gates.sh](../scripts/gates/run_all_gates.sh)
Release blocker: [scripts/gates/release_gate.sh](../scripts/gates/release_gate.sh)
CI workflow: [.github/workflows/reaper-8-gates.yml](../.github/workflows/reaper-8-gates.yml)

| # | Gate | Purpose | Evidence artifact |
|---|---|---|---|
| 1 | Seed Gate | Reproducible SHA-256 manifest of Reaper seed inputs | `build/gates/01-seed.sha256` |
| 2 | Compiler Gate | Build frontend, semantic pipeline, C17 runtime (`reaper_stdlib_host`), and DABI64 backend without Python | `build/gates/02-compiler.status` |
| 3 | Stage Chain Gate | Execute `Stage0 -> Stage1 -> Stage2 -> Stage3` build chain | `build/gates/03-stage-chain.status` |
| 4 | Reproducibility Gate | Byte-for-byte comparison of Stage2 vs Stage3 outputs (`version`, `tokens`, `dabi64 .s`) | `build/gates/04-reproducibility.sha256` |
| 5 | Conformance Gate | Run CTest, `reaper-stdlib-host-tests`, `check-program`, and DABI64 LIR smoke with Stage3 compiler | `build/gates/05-conformance.status` |
| 6 | Clean Host Gate | Verify Python, Node, Go, Rust, Java, and Ruby are absent and repeat clean build | `build/gates/06-clean-host.status` |
| 7 | Release Gate | Fail-closed check blocking release unless Gates 1–6 all passed with SHA-256 evidence | `build/gates/07-release-manifest.sha256` |
| 8 | Merge Gate | Active GitHub ruleset `30706264` on `main` requiring PRs, linear history, no force-push/delete, and check `reaper-8-gates` | Ruleset `30706264` |
