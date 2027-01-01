# Reaper File Format Backend v1

**Status:** implemented metadata slice; parser/tool adapters and native source lowering remain separate milestones.  
**Python API:** `reaper.file_formats`  
**Native API:** `include/reaper/file_format.h`, `src/file_format.c`  
**Registry version:** 1

## 1. Purpose

Reaper needs to understand what a repository path represents before it can choose a safe workflow. A suffix or canonical basename selects a *candidate format descriptor*. It is not proof that the file contents are valid, trusted, safe, or executable.

The registry turns extension descriptions into machine-readable metadata used by Reaper programs, repository tooling, the reference runtime, and native C17 code. It does not claim that Reaper parses every external programming language or implements every external build tool.

## 2. Reaper source functions

The reference runtime exposes these pure metadata functions:

| Function | Result | Meaning |
|---|---|---|
| `file_format(path)` | `Map` | Full descriptor, or explicit `known: false` record |
| `file_kind(path)` | `Text` | Semantic category |
| `file_backend(path)` | `Text` | Candidate parser/compiler/tool family |
| `file_is_text(path)` | `Bool` | Declared text/binary classification |
| `file_is_generated(path)` | `Bool` | Generated suffix or generated directory convention |
| `file_is_artifact(path)` | `Bool` | Build output or binary artifact classification |
| `file_is_secret(path)` | `Bool` | Sensitive key/container suffix classification |
| `file_is_test(path)` | `Bool` | Test extension or conventional test path/name |
| `file_format_registry()` | `List[Map]` | Deterministic registry snapshot |

Example:

```rpr
make source := file_format("src/kernel.c")
emit source["format_id"]
emit source["backend"]

when file_is_generated("generated/client.pb.go") {
    emit "generated source"
}

when file_is_test("tests/runtime_test.py") {
    emit "test input"
}

when file_is_secret("release/signing.pem") {
    emit "sensitive material — do not print or upload"
}
```

These operations inspect the path string only. They do not open the file, probe its contents, invoke a compiler, run a script, or grant a filesystem capability.

## 3. Descriptor model

Each descriptor contains:

- `extension`: suffix, exact basename, or explicit filename pattern;
- `format_id`: stable semantic identifier;
- `family`: language or format family;
- `kind`: source, header, script, UI component, data, schema, configuration, build, infrastructure, documentation, test fixture, generated source/metadata, binary artifact, or secret material;
- `backend`: candidate processor family such as `reaper`, `native-c17`, `native-cxx`, `rustc`, `typescript`, `json`, `yaml`, `protobuf`, or `deny-by-default`;
- flags: `text`, `generated`, `binary`, and `secret`.

Compound suffixes are matched before shorter suffixes, so `.d.ts` is not misclassified as ordinary `.ts`. `.S` is case-sensitive and remains distinct from `.s`. Canonical build names such as `Dockerfile` and `Makefile`, and filename patterns such as `.env.*`, are handled explicitly.

Unknown suffixes remain unknown. The registry does not guess a backend from a similar filename.

## 4. Native C17 surface

The C17 registry is an immutable, allocation-free metadata service:

- `reaper_file_format_count()` and `reaper_file_format_at()` enumerate descriptors;
- `reaper_file_format_find_suffix()` resolves a suffix;
- `reaper_file_format_for_path()` resolves a bounded path to a candidate descriptor;
- `reaper_file_format_has_flag()` checks descriptor flags;
- `reaper_file_kind_name()` returns the stable kind label.

Path inspection is bounded by `REAPER_FILE_FORMAT_MAX_PATH_BYTES`. The registry performs no file I/O and stores no caller pointer.

The CMake target `reaper_file_format` is linked into `reaper_core`, and the native conformance test is registered as `native-file-format-registry`.

## 5. Mandatory polyglot source admission

For source files in the registered Reaper/Pytyliki/OPlague family, candidate metadata is not enough. Reaper exposes a separate fail-closed admission API and CLI, backed by `include/reaper/source_admission.h`, `src/source_admission.c`, and `language/source-admission.v1.json`.

- `.ka`, `.most` and `.most-uk` route into registered Reaper language profiles and the canonical managed parser/AST/IR/runtime.
- `.gdr` routes to the static GodRa syntax validator; its proof obligations are not automatically proven.
- `.ptl` routes to a Pytyliki-owned versioned frontend (KREMNIY v1 semantic subset or hardware-construct structural frontend).
- `.opl` routes to an OPlague-owned bounded read-only inspection adapter.
- Unknown extensions and attempts to force a conflicting Reaper syntax profile fail closed. No default parser fallback is permitted.

Admission is performed before domain-specific parsing and does not read the file, execute a tool, load a driver/library, or grant filesystem/device/process/network capabilities. The content adapter remains responsible for grammar, version, semantic, resource and capability validation. See `docs/SOURCE_ADMISSION_AND_FORMAT_ROUTING_V1.md`.

## 6. Connection to actual file processing

The registry deliberately sits *before* content processing:

```text
path
  |
  v
file format registry
  |
  +--> semantic kind / safety metadata
  |
  +--> candidate adapter identifier
           |
           v
      capability + target check
           |
           v
      format parser / compiler / host tool
           |
           v
      validated result / typed IR / diagnostics
```

Reaper already has managed reference-runtime file handles (`file_open`, `file_read`, `file_write`, `file_close`, `with_file`) and a native filesystem host boundary. Those file operations continue to require the existing explicit filesystem handle/read/write capabilities. The format registry does not bypass that boundary.

Likewise, a backend label such as `rustc` or `typescript` is routing metadata, not a command that Reaper executes. A real external-tool adapter must later receive an explicit toolchain identity, argument vector (never a concatenated shell command), working directory, allowed environment, time/resource budget, output bound, cancellation behavior, and filesystem capabilities. A parser backend must return validated structured output and stable Reaper diagnostics.

## 7. Security and repository policy

- Secret suffixes are labels for cautious handling, not a secret scanner. Contents must never be logged merely because a file was classified.
- Generated/artifact flags are repository workflow hints. They do not delete, rewrite, or ignore files by themselves.
- Extension classification does not establish MIME type or content validity. Content sniffing, when added, must be bounded and separately specified.
- The `.bav` extension remains owned by the external DAK BAV security contract. Reaper's buffer specification uses `.bufspec`; these namespaces must not be conflated.
- The classifier is offline and deterministic. It never follows symlinks or resolves paths on disk.

## 8. Implementation boundary

Implemented in this increment:
- broad file-format metadata registry for source, header, script, UI, data, schema, configuration, build, infrastructure, documentation, test, generated, artifact, and sensitive-material families;
- Reaper runtime builtins and type-checker signatures;
- native C17 metadata ABI, static registry and CTest fixture;
- Python positive/negative unit tests.

Not claimed in this increment:
- full parsers or validators for all listed languages and data formats;
- automatic toolchain discovery, command execution, package installation, or code generation;
- compiler source-to-native lowering for every file-format builtin;
- ELF/PE/Mach-O/WASM linking or dynamic loading;
- content-based malware, credential, MIME, or binary-format inspection.

A format becomes an executable adapter only when its parser/tool implementation, capability contract, diagnostics, resource limits, conformance fixtures, and CI evidence are present.
