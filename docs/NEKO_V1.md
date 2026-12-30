# NEKO — universal extension composition and file joining

**Owner:** Reaper  
**Status:** Implemented in PR #1368. Focused Python and native C17 compatibility checks passed in isolated harnesses; the full Reaper CMake build, project-wide test suite and GitHub CI remain unverified.

NEKO is the single owner of two-letter extension-code normalization, code-chain validation, ordered code composition, filename extension classification, arbitrary file joining and its explicitly loaded add-on catalog. Legacy Reaper extension APIs remain compatibility adapters over NEKO. Domain-specific Reaper source checks may call NEKO, but they do not maintain a second extension-composition algorithm.

## Universal file operation

NEKO accepts two distinct regular files regardless of their contents, encoding, MIME type or original extensions. It streams the first file and then the second into one output. The resulting bytes are exactly:

    output = bytes(first) + bytes(second)

There is no inserted separator, header, text conversion or implicit execution. Empty files, text files, images, archives, executable files and other binary payloads follow the same byte-preserving path.

Example:

    reaper-neko compose image.png notes.txt --name merged
    # output=.../merged.pntx bytes=... extension=.pntx ...

The default output directory is the first input's directory; the default base name is combined. Use --output-dir and --name to choose another destination. Existing outputs are rejected unless --overwrite is supplied. Publication uses a same-directory temporary file and an atomic filesystem operation. Source files are never removed or modified.

Python API:

    from reaper.neko import compose_files
    artifact = compose_files("image.png", "notes.txt", output_name="merged")
    print(artifact.output_path)       # merged.pntx
    print(artifact.source_hashes)     # SHA-256 of both original inputs

## Extension-code rule

The final filename extension is used (for example, backup.tar.gz has extension gz). Its first two ASCII letters, lowercased, form the file's two-letter code. The output code is the first file's pair followed by the second file's pair, without sorting or deduplication:

| First file | Second file | Result |
|---|---|---|
| image.png → pn | notes.txt → tx | pntx |
| cover.jpeg → jp | archive.tar.gz → gz | jpgz |
| first.bin → bi | second.bin → bi | bibi |

A valid two-letter code is always produced. When an extension has fewer than two ASCII letters, has no ASCII letters, is non-ASCII, or is absent (including a dotfile such as .gitignore), a stable FNV-1a-derived lowercase pair fills the missing characters. This keeps arbitrary filenames usable without pretending that a two-letter namespace is collision-free: the 676 possible codes are labels, not unique identities. NEKO never overwrites an existing result by default, and the API returns SHA-256 provenance for both inputs.

Multi-dot names use their final suffix. A trailing dot and a dotfile have no extension. Extension matching is case-insensitive for ASCII letters.

## Shared ownership and compatibility

The C17 API in include/reaper/neko.h is the authoritative native implementation for code-pair normalization, chain validation, ordered composition, filename-derived pairs and legacy .rpr tag extraction.

- reaper.source_extensions preserves its existing Python API while delegating pair normalization, code-chain composition and .rpr extraction to reaper.neko.
- reaper_source_extension.h preserves the native Reaper CLI contract as a compatibility adapter over reaper_neko.
- reaper_file_extension_compose uses the NEKO ordered, open two-letter code space. The neural/composition module validator still owns its separate ne, ka and cp semantic-role constraints.
- reaper-neko is the general-purpose file operation. reaper-compose remains a Reaper-source-specific tool and does not claim arbitrary binary-file support.

For the self-describing, lossless indexed container (NEKO v2), use reaper-neko pack/verify/inspect/unpack and the Reaper neko.* namespace described in [NEKO v2](NEKO_V2.md). The older compose operation deliberately remains raw concatenation for compatibility.

The final extension does not change a file's bytes into a Reaper program. A merged binary file is an artifact, not automatically a valid source module, executable, archive or linked object.

## Limits and failure behavior

- Inputs must resolve to two distinct regular files.
- Streaming I/O avoids holding whole files in memory. An optional max_bytes guard can limit combined size; no default in-memory size cap is imposed.
- A non-positive chunk size, invalid path, read failure, output-directory failure, output collision or publication failure is reported as NekoError.
- Overwrite is explicit and cannot target either input.
- The temporary file is cleaned up on failure. Incomplete output is not published.
- Two-letter codes are not globally unique. A collision never authorizes silent replacement.

## Native API

reaper_neko_extension_pair("image.png", pair, sizeof pair) returns pn.

reaper_neko_compose_file_extension("image.png", "notes.txt", code, sizeof code) returns pntx.

reaper_neko_compose_codes("ne", "ka", code, sizeof code, &length) returns neka.

The native test target is reaper-neko-tests; the Python tests are tests/test_neko.py.


## NEKO polyglot add-on

The former standalone NEKA-27 catalog is now packaged as the **NEKO Polyglot Add-on**. Its registry, schema, reference epoch facade and catalog CLI are owned by NEKO; there is no independent NEKA executable or runtime.

```sh
reaper-neko addon validate
reaper-neko addon list --category language-adapter
reaper-neko addon show flow --json
```

The catalog contains 63 normalized module profiles. Its source workbook filename and worksheet names are retained solely as provenance. Catalog entries do not imply executable support: the 14 foreign adapter families remain `catalog-only`. The native C17 descriptor validator enforces the declared category/readiness contract. See [NEKO Polyglot Add-on](NEKO_POLYGLOT_ADDON_V1.md).
