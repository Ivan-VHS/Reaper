# Reaper package manager v1

**Status:** implemented first offline-first source-package slice  
**CLI:** \`reaper-package\`  
**Manifest:** \`reaper.package.json\`  
**Lockfile:** \`reaper.lock.json\`  
**Artifact:** \`.rpk\` source bundle

## 1. Goal and boundary

Package tooling is part of a usable language: projects need a stable identity, an explicit file boundary, exact dependency state, an integrity-checked distribution artifact and a repeatable installation location.

v1 provides those mechanics without introducing an implicit remote registry. It resolves only local path dependencies declared in the manifest, writes a deterministic lockfile, bundles the complete locked source graph and installs verified bundles into a content-addressed cache. The package tool never executes project code, lifecycle hooks or build scripts.

This is a source distribution contract. It does not claim that every source construct is supported by the native AOT compiler, nor does it yet change the semantics of the language's \`import\` statement.

## 2. Project manifest

Create \`reaper.package.json\` in the project root:

\`\`\`json
{
  "schema": "reaper.package.v1",
  "name": "hello-world",
  "version": "1.0.0",
  "edition": "1.0",
  "entry": "src/main.rpr",
  "files": [
    "README.md",
    "src/main.rpr"
  ],
  "dependencies": {
    "math-kit": {
      "path": "../math-kit"
    }
  }
}
\`\`\`

The v1 manifest is intentionally strict:

- Package names are lowercase ASCII identifiers matching \`[a-z][a-z0-9-]{0,127}\`.
- Versions are strict numeric \`MAJOR.MINOR.PATCH\`; prerelease/build metadata and leading-zero components are not in v1.
- \`entry\` must name a \`.rpr\` file listed in \`files\`.
- \`files\` is an explicit allowlist. Files are not discovered implicitly.
- Project file paths use portable printable ASCII, forward slashes and relative paths. Traversal, reserved metadata paths, symlinks and case-insensitive collisions are rejected.
- Dependencies have a local relative \`path\`. Their package name is checked against the dependency directory's own manifest.
- A lock resolves exact versions and content hashes. A dependency name may resolve to only one version/content identity in a single graph.

The canonical JSON Schema is [reaper.package.v1.schema.json](../schemas/reaper.package.v1.schema.json).

## 3. Commands

\`\`\`sh
# Validate the manifest and allowlisted files
reaper-package validate .

# Resolve local dependencies and write reaper.lock.json atomically
reaper-package lock .

# Verify manifest, all local dependency content and lockfile freshness
reaper-package verify .

# Create a reproducible source bundle (includes locked dependency sources)
reaper-package pack . -o dist/hello-world-1.0.0.rpk

# Verify and install into a content-addressed cache
reaper-package install dist/hello-world-1.0.0.rpk --cache-dir .reaper/cache
\`\`\`

The command emits JSON reports and exits with status 2 for a rejected project, lock or artifact.

## 4. Lock and identity

The lockfile records:

- root package identity, manifest hash and source-tree hash;
- every resolved local dependency, with strict version, manifest hash, source-tree hash and direct dependency names;
- each dependency edge and its manifest-relative local source path;
- a SHA-256 integrity digest over the canonical lock body.

A project is considered locked only when a fresh deterministic resolution exactly matches the stored lock. A content change in any allowlisted root or dependency file makes the lock stale.

The package tree hash is portable across the Python package tool and the C17 host API:

1. hash the domain separator \`REAPER-PACKAGE-TREE-V1\\0\`;
2. append the file-entry count as an unsigned 64-bit big-endian integer;
3. for each path in strict bytewise ascending order, append its 64-bit big-endian byte length, ASCII path bytes and the 32 raw bytes of its SHA-256 digest.

The root tree includes the canonical \`reaper.package.json\` bytes as an entry. Dependency trees use the same rule. \`include/reaper/package_tree.h\` exposes the C17 counterpart; it accepts precomputed file digests and does not access the filesystem.

## 5. Reproducible bundle

A \`.rpk\` file is a ZIP container with normalized timestamps, regular-file permissions, fixed entry order and fixed compression settings. It contains:

- the canonical root manifest and lockfile;
- exactly the root allowlisted source files;
- each dependency under \`.reaper/packages/<name>/<version>/\`, with its own canonical manifest and allowlisted files.

The verifier checks the complete archive entry set, package identities, lock integrity, dependency edges and content hashes. Unknown entries, duplicate names, unsafe paths, symlink entries, excessive file sizes and altered content are rejected before installation.

## 6. Installation and trust model

Install location:

\`\`\`text
<cache>/<package-name>/<version>/<package-tree-sha256>/
\`\`\`

Installation verifies the entire archive before writing files. It writes into a fresh temporary directory on the destination filesystem and promotes the complete tree with an atomic rename. Reinstalling identical content reuses the existing content-addressed entry; an invalid collision is an error.

v1 security boundaries:

- offline-only dependency resolution; no registry/network access;
- no install scripts or package code execution;
- explicit file allowlists;
- path traversal, symlink and zip-slip defenses;
- bounded dependency depth, file count and uncompressed sizes;
- content integrity, not publisher authenticity.

**SHA-256 integrity is not a signature.** Signed provenance, trusted registries, package removal/rollback policy and a sandboxed build-hook model are not part of this release slice.

## 7. Current integration limits

The package tool is a separate CLI entry point. It does not yet add package search paths to the runtime module loader, infer packages from arbitrary directories, produce native executables, publish to a remote registry or certify an installed package signature. The existing \`reaper build\` command remains limited to its documented native compiler subset.

Those are separate follow-on contracts; v1 deliberately establishes deterministic dependency and artifact identity first.
