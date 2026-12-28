# Reaper semantic source-role composition v1

**Status:** implemented reference-runtime helpers and native C17 filename helpers; full compiler/linker composition remains a later gate.

## Purpose

**Extension ownership:** all generic two-letter code validation, ordered composition and filename-derived extension labels are now owned by [NEKO](NEKO_V1.md). The historical helpers below remain compatibility APIs and delegate to that shared core. The NE/KA/CP module composer retains its Reaper-specific source and dependency validation; it is not the general-purpose binary-file joiner.

A tagged Reaper source keeps `.rpr` as its final source-language suffix. The preceding segment is metadata describing semantic role, not a new grammar:

- `module.ne.rpr` — one role pair (`ne`).
- `module.ka.rpr` — one role pair (`ka`).
- `code.neka.rpr` — ordered composition `ne` + `ka`.
- `code.nekacp.rpr` — ordered composition `ne` + `ka` + `cp`.

The code is case-insensitive on input and normalized to lowercase. It must contain ASCII letters in pairs and may contain at most 64 letters (32 role pairs). The parser and syntax router continue selecting the Reaper grammar from the final `.rpr` suffix. A role code never activates a grammar or runtime by itself.

## Assigning a role

Use `# reaper-role: xx` in the first 32 source lines to declare any two-letter ASCII code. A host may also inject a classifier callable returning any valid pair. Without either, a small deterministic rule set recognises common terms (`ne`, `ka`, `cp`, `tr`, `ax`, `vx`). A tie or no match is an error: Reaper does not pretend a shallow lexical heuristic can understand arbitrary program meaning. Add project-specific `EssenceRule` entries or supply a classifier for additional roles.

Before renaming, the helper reads bounded UTF-8 source and calls Reaper's canonical `parse`. The rename creates a same-directory hard link and then removes the old name, so an existing destination is never overwritten; if the unlink fails, the newly created link is rolled back. The source bytes are not rewritten.

## Composition

`merge_reaper_sources(first, second, base_name="code")` accepts tagged files in the same directory, preserves argument order, validates both sources and the combined source with the canonical parser, records a SHA-256 provenance marker for the second input, and writes `code.<first-code><second-code>.rpr` atomically. Inputs remain unchanged. The result is not executed.

Keeping both files and the output in the same directory preserves the relative base used by existing imports. The helper imposes a 2 MB combined-source limit by default and rejects output collisions unless `overwrite=True` is explicit. Overwrite never targets either input.

This is deterministic source concatenation, not a linker: it does not yet perform symbol resolution, duplicate-export reconciliation, dependency graph rewriting, IR linking or native object emission. The normal Reaper compiler/runtime still owns those semantics. CI and compiler conformance must establish those capabilities before they are claimed.

## Python API

```python
from reaper.source_extensions import (
    get_two_letter_ext,
    get_composition_extension,
    infer_two_letter_by_essence,
    tag_reaper_source_file,
    merge_reaper_sources,
)

role = infer_two_letter_by_essence(source_text)
tagged = tag_reaper_source_file("module.rpr", code=role)
artifact = merge_reaper_sources("a.ne.rpr", "b.ka.rpr", base_name="code")
assert artifact.output_path.name == "code.neka.rpr"
```

For any custom pair, declare it in a marker or classifier; the built-in examples are conventions, not a closed registry.

## Native C17 API and CLI

`include/reaper/source_extension.h` provides pair normalization, ordered pair composition and filename extraction. The native executable exposes:

```sh
reaper-c --compose-extension ne ka           # neka
reaper-c --extension-code code.neka.rpr      # neka
```

The native functions validate filenames and metadata only. They do not parse or execute source content.

## Verification boundary

Unit tests cover valid/invalid pairs, normalization, chain extraction, custom classification, ambiguity, collision handling, bounded source input, atomic output, ordering, provenance and no implicit execution. Actual source grammar verification is delegated to the canonical Reaper parser. C17 tests verify the native metadata boundary. This module does not claim complete cross-module semantic linking or native AOT support.
