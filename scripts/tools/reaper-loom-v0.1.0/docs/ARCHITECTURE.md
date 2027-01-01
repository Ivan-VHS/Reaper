# Reaper Loom architecture

## Product role

Loom is the integration plane between Reaper source modules, `.rpr` project documents, linked resources, and the development toolchain. It does not replace the language compiler or the project editor. It gives every subsystem one stable workspace identity and one machine-readable system index.

## Data flow

```text
reaper-loom.json
      |
      v
 Workspace Scanner -----> File Registry (nodes + fingerprints)
      |                               |
      +---- Reaper Source Adapter ----+----> Dependency Graph
      |                               |
      +---- RPR Project Adapter ------+
                                      |
                                      v
                             Integrity Diagnostics
                                      |
                         +------------+------------+
                         |                         |
                         v                         v
                   .loom/index.json        loom-dashboard.html
```

## Stable contracts

### Workspace identity

A workspace is a directory containing `reaper-loom.json`. The config owns roots, file globs, ignored directories, and resource-size limits. File paths in the index are normalized relative POSIX paths, independent of host OS.

### Node kinds

- `source`: Reaper language source unit.
- `project`: `.rpr` project document.
- `asset`: media, libraries, configuration, and other configured resources.

Every node has a stable path ID, kind, size, mtime, optional SHA-256 prefix, and incoming/outgoing relationship counts.

### Edge kinds

- `imports`: a source module imports another source module.
- `references`: a project document points to another project, source, or asset file.

### Diagnostics

Diagnostics carry stable code, severity, originating file, and human-readable message. CI should fail on `error`; warnings can be promoted to a stricter policy later.

## Planned adapters

### ReaperParserAdapter

Replace regex import extraction with the canonical Reaper lexer/parser and AST. It should return import declarations with source spans, normalized module names, and optional semantic symbol references. Keep the current scanner as a bootstrap fallback only.

### RprProjectAdapter

Parse the real `.rpr` grammar into project objects, tracks/sections if applicable, resource references, project metadata, and format version. Preserve unknown fields and never rewrite files during indexing. A future formatter/migrator must be a separate opt-in command.

### ToolchainAdapter

Register compiler, formatter, linter, test runner, and package builder commands from explicit project configuration. Capture command, exit code, duration, stdout/stderr paths, and produced artifacts. A command must never be inferred from a tool name alone.

## Future unified artifact

The next stable artifact should be a versioned `loom.lock.json`: a reproducible snapshot containing workspace identity, normalized file registry, module/project/resource graph, toolchain profile IDs, and build artifact fingerprints. It should be generated only after the parser and `.rpr` adapters are grounded in the actual formats.

## Safety and reversibility

The current build is read-only toward all source/project files. Generated data is isolated under `.loom/` plus the dashboard file. It does not follow symlinks, skip configured generated directories, avoid huge files, and performs no network access.
