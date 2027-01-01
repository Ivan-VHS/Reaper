# Reaper Loom v0.1.0

An optional, dependency-free, read-only workspace indexer that produces a local relationship graph and HTML atlas. Kept outside Reaper's compiler core under `tools/reaper-loom-v0.1.0/`.

## Important integration boundary

Loom v0.1.0 has its own lightweight regex scanner; it is not the canonical Reaper lexer/parser, compiler, or LanguageService. Its example/default mapping treats `.rpr` as a project file and `.reaper`, `.rpl`, `.rp` as source. That mapping does **not** match this repository's canonical `.rpr` source profile. Configure the source and project globs before indexing a Reaper workspace; never use Loom's scan as a substitute for Reaper semantic checks.

Loom does not edit source or project files, launch toolchains, access the network, or send telemetry. It writes only its own `.loom/` index and dashboard in the selected workspace.

## Quick start

Python 3.10+, standard library only:

```bash
cd tools/reaper-loom-v0.1.0
python reaper_loom.py --help
python reaper_loom.py init ./my-workspace
python reaper_loom.py scan ./my-workspace
python reaper_loom.py check ./my-workspace
```

## Configuration

Edit the generated `reaper-loom.json` to set `roots`, `source_globs`, `project_globs`, `asset_globs`, and ignored directories. The scanner intentionally uses explicit globs. For a Reaper project, set source patterns to the actual profile/extension you use, and keep project patterns separate only where a separate project-document format exists.

## Outputs

- `.loom/index.json` — machine-readable files, relationships and diagnostics.
- `loom-dashboard.html` — self-contained local workspace atlas.

## Design boundary

The next integration step is a read-only adapter over Reaper's canonical parser, project schemas, and versioned build service. Until that adapter exists, Loom's relationship extraction is best-effort indexing only. See `docs/ARCHITECTURE.md` for its current model and planned adapter interfaces.
