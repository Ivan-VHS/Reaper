> **Authority:** Canonical work and ordering are governed by [SOVEREIGN-ROADMAP.md](../SOVEREIGN-ROADMAP.md). The agent is a local bounded executor, not a remote GitHub portfolio writer or autonomous merger.

# Reaper Task Evolution Agent — Local Execution Specification v1

The evolution agent is a local host for **Reaper-native improvement tasks**. The task logic is authored in `.rpr`; the host supplies a bounded source snapshot, runs the task, validates the proposed edits, and optionally applies them.

## Run

From a clean topic branch in a Reaper checkout:

```sh
python -m pip install -e .
reaper-evolve-agent . --cycles 1
```

The default is a **dry run**. It scans the registered Reaper source roots, runs every `evolution/tasks/*.rpr` task in deterministic order, and prints one JSON report per cycle.

To inspect a single source file:

```sh
reaper-evolve-agent . --target selfhost/optimizer_core.rpr
```

To apply verified changes, explicitly opt in on a clean non-`main` topic branch:

```sh
reaper-evolve-agent . --apply --cycles 1
```

For a continuous service loop, use `--cycles 0`; it repeats at `--interval` seconds until interrupted or until `--stop-file PATH` exists. Continuous mode does not imply continuous improvement: progress depends on tasks producing new, valid, non-duplicate proposals. The sample normalizer becomes a no-op once its target sources are clean.

## Task contract

Each task is a standalone `.rpr` source file in `evolution/tasks/` and must define:

```reaper
craft evolve(context) {
    # Return a proposal or `nothing`.
}

craft self_test() {
    # Optional deterministic checks for the task's own logic.
    yield true
}
```

The proposal is a five-item list:

```reaper
[
    "reaper.rpr-evolution-proposal.v1",
    "stable-proposal-id",
    "A concise description of the improvement.",
    [["selfhost/example.rpr", "expected-sha256", "replacement source"]],
    ["tests/evolution/example_check.rpr"]
]
```

Each change is a whole-file replacement pinned to the SHA-256 of the original file. Only existing `.rpr` files in the registered source roots can be changed. Checks are standalone `.rpr` programs: their assertions execute in the same restricted task runtime and they cannot import project modules.

`context` contains the cycle number, selected target, bounded list of source records (`path`, `sha256`, `source`, `size_bytes`), and a truncation indicator. `--include` can be repeated to narrow or extend the source globs. Snapshot limits can be adjusted with `--max-files` and `--max-context-bytes`. When a repository has more source files than fit in one snapshot, the window rotates between cycles.

## Safety and promotion boundary

- Task execution uses the Reaper reference interpreter with an explicit allowlist of in-memory functions. File, process, network, prompt, application-dispatch, FFI, capsule, Maza and module-import capabilities are removed.
- Source size, context size, file count, task count, patch size, interpreter steps, call depth, collection size, and text length are bounded.
- A Reaper-native `.rpr` contract validates the proposal shape. The host rejects stale hashes, duplicate paths, no-op patches, traversal/absolute paths, symlinks, non-`.rpr` targets, disallowed roots, oversized content, invalid UTF-8, parse failures, and type-check errors.
- `--apply` requires a clean Git working tree on a branch other than `main` or `master`. All replacement files are staged before replacement; materialized hashes and source checks are repeated after writing. A failed post-write verification triggers compensating rollback.
- This is **not an operating-system sandbox**. Only trusted local task files should be executed. The restriction is a Reaper-language capability boundary, not a defence against vulnerabilities in the host process or interpreter.
- The agent does not commit, push, approve, or merge. Changes remain on the local topic branch for normal CI and human review.

“Indefinite” means the host can continue cycling until stopped and can consume newly added/updated `.rpr` tasks. It does not promise mathematically endless improvements or allow unverified edits to promote themselves.
