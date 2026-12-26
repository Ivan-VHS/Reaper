# VHS Polyglot Fabric v1

**Owner:** Reaper  
**Scope:** concurrent language-toolchain checks across the Ivan-VHS repository fleet  
**Manifest:** `.polyglot-fabric.json` in each participating repository  
**Schema:** [`polyglot-fabric.v1.schema.json`](../schemas/polyglot-fabric.v1.schema.json)  
**Registry:** [`.vhs/polyglot-fabric.v1.json`](../.vhs/polyglot-fabric.v1.json)

## Purpose

Polyglot Fabric makes a multi-language repository behave like one observable engineering system without pretending its languages share a compiler or runtime. Each language keeps its own compiler, VM, package manager, tests and semantics. Fabric provides the common execution plane: one manifest, one task contract, concurrent execution, isolated CI jobs, captured logs and one health report.

Reaper owns the cross-repository contract and coordinator. Each repository owns the exact commands and language surfaces it declares. Existing language-specific workflows remain authoritative for deeper platform qualification; Fabric adds a comparable fleet-wide entry point rather than replacing those workflows.

## Execution model

1. **Discover.** Validate the local manifest, task IDs, working directories, runtime names and argv commands.
2. **Fan out.** Run each task in an independent GitHub Actions matrix job. Locally, `reaper-fabric run` starts task subprocesses concurrently up to the configured worker limit.
3. **Keep runtimes separate.** Each lane uses its native toolchain. C/C++, Rust, Python, Node, .NET, Swift, PHP, Erlang, Haskell, Kotlin and Zig are not merged into an artificial runtime.
4. **Capture.** Each task writes JSON status and a plain-text log. The aggregate report distinguishes passed, failed, blocked and optional skipped lanes.
5. **Interoperate through contracts.** Cross-language calls stay behind versioned boundaries such as C ABI, JSON-RPC/stdio or repository-owned adapters. A green build does not prove ABI compatibility unless the owner tests that boundary.

## Commands

Install the Reaper package or run the module from a Reaper checkout:

```bash
reaper-fabric --manifest .polyglot-fabric.json validate
reaper-fabric --manifest .polyglot-fabric.json run
```

A manifest task uses a list of argv arrays, not a shell string. This makes argument boundaries explicit and avoids shell interpolation. Missing required executables are reported as blocked, not silently treated as success.

GitHub Actions uses the reusable workflow in this repository. Participating repositories have a small caller workflow and a local manifest. Source changes and pull requests fan out declared language tasks; a scheduled run repeats the health check every six hours, and `workflow_dispatch` permits an on-demand run. SAM retains its existing comprehensive polyglot workflow and adds a common roll-up report rather than duplicating its language jobs.

## “Always online” boundary

Fabric keeps every declared language lane continuously represented in the repository's health surface and rechecks it on changes and on a recurring schedule. It does **not** keep every compiler or application process burning CPU in the background. Long-running application services should be supervised by their own service manager; Fabric validates and launches bounded engineering tasks. A local runtime is marked blocked when its toolchain is absent, rather than being presented as running.

## Task contract

Each task declares a stable ID, label, language, runtime adapter, GitHub runner, optional version, repository-relative working directory, sequential argv commands, bounded timeout, executable prerequisites and optional string environment values. Credentials do not belong in the manifest.

Tasks run independently. A failed command fails its lane; `fail-fast: false` lets other language lanes finish and report their own state.

## Safety and ownership

- Commands are passed to subprocesses as argv arrays; Fabric never uses `shell=True`.
- Working directories must resolve inside the repository root.
- Fabric does not download arbitrary toolchains or perform privileged host operations.
- Use GitHub secrets only in repository-owned workflows when a task genuinely needs credentials.
- Hardware, MMIO, DMA, firmware and privileged service operations remain behind target-specific capability and approval contracts.
- A static sentinel is not evidence of a shipped interpreter or production runtime.
- Existing CI, language conformance, native ABI and release workflows remain in place. Fabric is their fleet-level companion, not a replacement.

## Status vocabulary

| Status | Meaning |
|---|---|
| `passed` | All commands completed successfully. |
| `failed` | A command failed, could not start or exceeded its timeout. |
| `blocked` | A required executable is missing. |
| `skipped` | An optional lane was not run because its prerequisite is absent. |

The aggregate is green only when every lane passed or was explicitly optional and skipped.
