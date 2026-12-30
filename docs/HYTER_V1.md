# Hyter v1 — Reaper framework unifier and plan compiler

**Product:** Hyter  
**Owner:** Reaper  
**Status:** executable reference planner + bounded C17 pruning kernel  
**Lock format:** workframe.lock v1  
**Plan container:** wfplan.bin v1

Hyter is the framework unifier and builder integrated into Reaper. It composes small framework descriptors through typed, explicit bridges and produces one deterministic execution-plan artifact. The existing Workframe catalogue and autoscaling API remain compatible and are not renamed by this product addition.

## 1. What v1 executes

The Reaper-native planner in reaper/hyter_core.rpr applies five bounded pruning stages:

- **L0 — Domain masking:** rejects a node containing both members of a forbidden domain pair. A mandatory conflict fails the solve; it is never silently removed.
- **L1 — Connected projection:** for compositions of five or more frameworks, an unconnected optional node is retained as an explicit serial leaf rather than participating in the tensor frontier.
- **L2 — Idempotence folding:** pure read-only nodes with identical namespace, phase and digest fold to one canonical node. The lock retains the alias.
- **L3 — Budgeted frontier:** mandatory work is selected first. If mandatory work alone exceeds the cap, the solve fails. Optional nodes are then ranked by bridge weight and canonical key.
- **L4 — Reachability:** the selected graph is reduced to nodes reachable from INIT/TICK roots. Empty optional barriers are removed; a mandatory unreachable node fails the solve instead of being silently pruned.

The published order is stable and independent of source-file declaration order: phase, tier, bridge weight, then the canonical namespace/node key. Bridge references are validated as a DAG before the Reaper planner runs.

The C17 kernel in src/hyter.c exposes the same bounded pruning policy to native Reaper consumers. Mandatory barriers are not removed by dead-barrier elimination. It performs no allocations and stores no global state: callers provide index, queue, degree, reachability and folding workspaces. Its workspace limits are explicit in include/reaper/hyter.h.

## 2. Project manifest

A project is described by hyter.json; the JSON schema is schemas/reaper.hyter-project.v1.schema.json.

    {
      "schema": "reaper.hyter.project.v1",
      "version": 1,
      "frameworks": [
        {
          "id": "tiny_router",
          "version": "2.4.1",
          "namespace": "rt",
          "role": "ingress",
          "nodes": [
            {
              "id": "dispatch",
              "phase": "INIT",
              "tier": 0,
              "bridge_weight": 90,
              "domains": ["RT"],
              "mandatory": true,
              "root": true
            }
          ]
        }
      ],
      "bridges": [],
      "pruning": {
        "max_tensor_steps": 4096,
        "forbidden_domain_pairs": [["RT", "IO"]]
      }
    }

Node keys are formed from namespace and node ID. Every bridge must resolve both endpoints, be unique, and participate in an acyclic graph. Framework versions use semantic version syntax. A framework may supply manifest_path to bind its provenance digest to a separate project-local file; absolute paths, traversal and symlink targets are rejected.

Imported framework source is treated as data. Hyter does not evaluate, compile, load or execute C, C++, Rust, Zig, assembly or proprietary input. A manual descriptor is the supported input boundary until language-specific frontends and ABI adapters have their own parser, type, licensing and conformance gates.

## 3. Build and use

Install Reaper in the active Python environment:

    python -m pip install -e .

Compile a project:

    hyter solve examples/hyter
    wf-solve examples/hyter
    wf-cli verify examples/hyter
    hyter verify examples/hyter
    hyter promote examples/hyter --reason canary-green
    hyter rollback examples/hyter --to-epoch 1 --verify-digest

The `wf-solve` and `wf-cli` entry points retain the concise command names from the original Workframe design. Use the --update flag on solve only when the changed framework manifests have been intentionally accepted. A lock mismatch without that flag is a hard error.

Output files:

- workframe.lock — canonical, reviewable TOML lock with framework digests, bridge definitions, pruning decisions and rollback epoch.
- .hyter/wfplan.bin — versioned binary envelope containing canonical JSON plan bytes and a SHA-256 digest. This is a compiled plan container, not a native executable.
- .hyter/report.json — readable pruning report.
- .hyter/state.json — host publication state used for integrity verification.
- .hyter/epochs/<epoch>/ — immutable last-known-good snapshots created by promote.

Publication writes each artifact through same-directory atomic replacement and replaces the root lock last as the commit marker. Verify recomputes the plan and rejects a mixed or stale publication.

Rollback requires a verified snapshot digest. Epoch numbers continue increasing after restoration. A framework major-version crossing is rejected unless the operator explicitly passes --confirm-major-downgrade; integrity checking remains mandatory.

## 4. Native C17 kernel

Build the bounded native kernel and its tests:

    cmake -S hyter -B build/hyter -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Debug
    cmake --build build/hyter --parallel
    ctest --test-dir build/hyter --output-on-failure

The caller must allocate each workspace array for at least the supplied node/bridge capacities; the folding table must hold at least 2 * node_count + 1 slots. hyter_prune fails closed on invalid bridge indexes, missing roots, domain conflicts, insufficient workspace and a mandatory budget overflow.

## 5. Production boundary

v1 ships a deterministic descriptor-to-plan compiler slice, a TOML lock writer, digest-verified plan container, explicit promote/rollback snapshots, the Reaper reference planner and a no-allocation C17 pruning API.

The following are deliberately not claimed as shipped capabilities:

- general C/C++/Rust/Zig source parsers or ABI adapters;
- cross-language typed SSA import, type algebra, complete IR graph fusion or universal optimizer parity;
- native ELF/PE/Mach-O executable code generation or a zero-overhead fused runtime;
- live framework activation, I/O dispatch, real-time execution or runtime saga compensation;
- distributed locking, remote artifact signing or a package registry.

These features require separate frontends, typed-IR and backend implementations, platform evidence, licensing review and end-to-end conformance tests. v1 produces an auditable plan and does not pretend that a plan is an executable binary.
