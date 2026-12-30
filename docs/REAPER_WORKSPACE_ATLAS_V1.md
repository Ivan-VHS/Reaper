# Reaper Workspace Atlas v1

**Command:** python -m reaper workspace
**Manifest:** reaper.workspace.json
**Schema:** schemas/reaper.workspace.v1.schema.json
**Report:** reaper.workspace-atlas/v1

## Purpose

Reaper brings the language frontend, native pipeline, standard library, self-hosted sources, Studio, domain workspaces, conformance suite and ecosystem contracts into one repository. The Workspace Atlas gives these pieces one declared composition map and generates a portable, browsable artifact from the actual workspace tree.

The manifest records component ownership and explicit consumes relationships. It is a small repository-level contract; it does not replace the compiler graph, CMake target graph, package manifests or per-project import manifests.

## Quick start

From the repository root:

    python -m reaper workspace inspect .
    python -m reaper workspace inspect . --json
    python -m reaper workspace build .

The build writes build/reaper-workspace-atlas/index.html (a self-contained offline dashboard with component cards, integrity summaries and a filterable source index) and build/reaper-workspace-atlas/atlas.json (the machine-readable report for CI, Studio adapters and future tooling).

The generated dashboard has no external assets, network requests, telemetry or runtime dependency.

## What is connected

| Component | Owns / groups | Consumes |
|---|---|---|
| Language Core | canonical frontend and semantic services | — |
| Native Pipeline | native compiler, runtime, platform and targets | Language Core |
| Language Sources | standard library, self-hosted sources and examples | Language Core |
| Reaper Studio & UX | Studio, editors, Mora and shared design surfaces | Language Core |
| RPR Product Workspaces | domains, frameworks, applications and backend modules written in Reaper | Language Core, Language Sources |
| Verification & Conformance | tests, specifications, conformance and audit evidence | Language Core, Native Pipeline, RPR Product Workspaces |
| Ecosystem Contracts | schemas, federation, governance and cross-project contracts | Language Core |
| Delivery & Tooling | build utilities, automation, release and packaging | Language Core, Native Pipeline, Verification |
| Documentation & Product Content | documentation, site, localization and assets | Language Core, Studio, RPR Product Workspaces |

The paths are explicit in reaper.workspace.json. A path can have only one component owner; overlapping roots, unknown dependencies and component dependency cycles fail validation. Files outside declared roots remain visible as unassigned, exposing repository areas that need an ownership decision rather than silently absorbing them.

## Integrity model

The Atlas inventories source and configuration files, counts .rpr modules across the workspace, computes bounded SHA-256 content fingerprints and records indexed paths and sizes. Product/domain folders containing Reaper source are first-class workspace components, rather than being hidden inside a generic source bucket. Where the hash budget is exceeded, files remain visible but are marked as unhashed; the report does not claim a complete content fingerprint.

Nested reaper.project.json manifests are checked with the existing project checker. Their transitive import closure, static diagnostics, effect closure and deterministic graph digest are summarized. Nested reaper.package.json manifests are checked with the existing package manager, including its content-addressed tree digest.

The Atlas does not execute Reaper, Python, native code, build hooks or package scripts. It does not install dependencies, modify source files, infer backend maturity or turn file presence into a claim that a feature is implemented.

## Safety and limits

- Directory traversal does not follow symlinks and excludes VCS, virtual environments, generated build output, dependency caches and common tool caches.
- Workspace manifests are bounded to 256 KiB; the component graph is limited to 64 nodes.
- Inventory is bounded to 50,000 files; each hash is bounded to 32 MiB and the aggregate hash budget to 256 MiB.
- Project and package validation is bounded to 128 manifests of each kind.
- The HTML dashboard escapes source paths and metadata, performs filtering locally and works offline.

## Report contract

The JSON report includes workspace identity and manifest fingerprint; component ownership, declared dependencies and per-component file/source counts; total indexed files and bytes, .rpr count and hash coverage; project-check and package-validation summaries; stable workspace/index fingerprints and bounded warnings.

The HTML is a presentation of the same report, not a second source of truth. Future Reaper Studio integration should consume reaper.workspace-atlas/v1 rather than reimplementing filesystem discovery or dependency semantics.
