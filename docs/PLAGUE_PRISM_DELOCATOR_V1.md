# Prism / Base / Delocator Plan v1

**Status:** executable Reaper reference-runtime planning slice plus bounded C17 dependency-ordering primitive  
**Primary owner:** Reaper language engineering  
**Related system:** PLAGUE / controlled repository evolution

## Purpose

This increment brings Prism, Base and Delocator into Reaper as executable source and tested native support. It does not add a second runtime or replace the existing compiler pipeline.

- **Prism** is a versioned descriptor containing a target, lens, include/exclude patterns, selected saturators, declared capabilities, post-rules and explicit budgets.
- **Delocator** is a versioned, ABI-pinned manifest containing saturator identities, versions, dependency IDs, capability requirements, read/write pattern declarations and source digests.
- **Base** validates a bounded lifecycle history and permits only declared state transitions.
- **Prism plan** is an immutable deterministic projection produced from validated descriptors.

## Reaper source API

Implementation: plague/engine/prism.rpr, loaded through the normal Reaper module loader.

| Operation | Contract |
|---|---|
| valid_prism(prism) | Validate schema, identity, ABI, lens, path-pattern lists, selected saturators, capabilities, post-rules and budgets |
| valid_delocator(manifest) | Validate manifest, digest syntax, ABI consistency, saturator descriptors, uniqueness and dependency references |
| dependency_closure(prism, manifest) | Select only requested saturators and their transitive dependencies |
| deterministic_order(manifest, selected) | Dependency-first topological order; lexicographically smallest ready ID wins ties |
| compile_plan(prism, manifest) | Produce reaper.prism-plan/v1 after ABI, capability, read/write declaration and budget checks |
| base_new_run(id, target, revision) | Create a pure INIT run value pinned to a 64-character hexadecimal source digest |
| base_advance(run, next_state) | Validate complete state history and return a new run value only for an allowed transition |

## Delocator manifest v1

    {
      "schema": "reaper.delocator-manifest/v1",
      "id": "delocator_core",
      "version": "1.4.0",
      "abi": 1,
      "digest": "<64 hexadecimal characters>",
      "functions": [
        {
          "id": "scan_deps",
          "version": "1.0.0",
          "abi": 1,
          "depends_on": [],
          "capabilities": ["repo.read"],
          "read_set": ["src/public/**"],
          "write_set": [],
          "digest": "<64 hexadecimal characters>",
          "deterministic": true
        }
      ]
    }

## Prism descriptor v1

    {
      "schema": "reaper.prism/v1",
      "id": "structural_audit",
      "target": "repo://billing",
      "lens": "public_interfaces",
      "delocator_id": "delocator_core",
      "delocator_version": "1.4.0",
      "abi": 1,
      "include": ["src/public/**"],
      "exclude": ["src/public/generated/**"],
      "saturators": ["scan_deps"],
      "capabilities": ["repo.read"],
      "post_rules": ["no_circular_dependencies"],
      "budget": {
        "max_functions": 32,
        "max_capabilities": 128
      }
    }

## Plan and deterministic behavior

compile_plan returns either ["ready", plan] or ["blocked", stable_reason]. The plan includes the exact Delocator ID, version, ABI and manifest digest, plus ordered function descriptors and post-rule list.

Only requested saturators and their dependency closure enter the plan. Unselected manifest entries remain lazy and do not influence ordering. For simultaneously ready nodes, Reaper chooses the lexicographically smallest stable ID. Repeating the same valid descriptors produces an equivalent plan.

The C17 API in include/reaper/prism_plan.h applies the same dependency-first, lexical tie-break rule to bounded task IDs. It accepts at most 256 tasks and 4096 dependency edges, performs no allocation, and does not write partial order output when the graph is invalid or the destination is too small.

## Base lifecycle

Allowed transitions:

INIT -> MOUNT -> PROJECT -> PLAN -> SATURATE -> VERIFY -> COMMIT -> DONE

The implementation also permits declared failure and recovery edges: initialization, mount, projection and planning may fail; SATURATE may fail, cancel or enter ROLLBACK; VERIFY may fail or enter ROLLBACK; COMMIT may finish or fail; ROLLBACK ends as FAILED or CANCELLED. The helper validates transition history and returns a new value. It does not create a filesystem snapshot or perform a real transaction.

## Safety and maturity boundary

This increment validates declarations and constructs plans only. In v1 it does not:

- clone/fetch a Delocator repository or load remote .rpr code;
- authenticate a publisher, verify a signature or recompute a manifest digest;
- create a process sandbox or enforce OS-level isolation;
- expand glob patterns against actual files or prove that concrete paths are inside include/exclude policy;
- execute saturators or provide dynamic function dispatch by manifest name;
- apply Patch IR / Effect IR, write files, create branches, commit changes or perform rollback.

The read_set and write_set checks ensure exact declared patterns are present in the Prism include list and are not exactly excluded. This is declaration consistency, not concrete path authorization. A future host adapter must normalize and confine concrete paths, enforce exclusions, authenticate grants, run allowlisted checks in isolation and publish only through an explicit recoverable transaction.

No syntax keyword, parser claim, full native compiler parity or automatic repository mutation is introduced. The existing Reaper grammar and reference runtime remain authoritative.
