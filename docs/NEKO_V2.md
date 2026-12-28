# Reaper NEKO v2 — integrated universal container

**Status:** integrated Python package/runtime/CLI implementation; the existing C17 extension-code module and raw-join API remain backward compatible.

NEKO v2 is Reaper's two-stream, byte-preserving container. It accepts any two regular files without a format whitelist. It does not decode, transcode, decompress, interpret, or execute either payload. Both original byte streams are stored independently and can be recovered exactly.

## One NEKO namespace, two compatible operations

- reaper-neko compose and reaper.neko.compose_files(...) remain the legacy raw concatenation API. Their output remains bytes(A) + bytes(B) so existing projects do not break.
- reaper-neko pack and neko.pack(...) create the self-describing NEKO v2 container. This is the recommended operation when the output must retain both original streams, names, types, offsets, and integrity information.

Legacy extension-role composition (the .neka.rpr/two-letter Reaper code workflow) remains owned by the existing reaper.neko and C17 reaper_neko layer. NEKO v2 uses a separate four-character artifact extension resolver. These are related APIs under the same product name, not competing implementations.

## The 2+2 identity rule

The output suffix is exactly the first two normalized ASCII bytes of extension A followed by the first two normalized ASCII bytes of extension B. Order is significant; inputs are never sorted.

1. The extension is the suffix after the final dot in the basename.
2. ASCII uppercase is folded to lowercase.
3. Only [a-z0-9_] survives. Every other byte becomes _.
4. Short extensions are padded with _; a missing extension is represented by __.
5. .hidden uses hidden; a name without a dot and a trailing dot have no extension.

| Input A | Input B | Derived suffix |
|---|---|---|
| cover.jpg | song.mp3 | .jpmp |
| image.png | voice.wav | .pnwa |
| left.wav | right.wav | .wawa |
| source.c | header.h | .c_h_ |
| README | note.txt | .__tx |
| archive.tar.gz | index.json | .gzjs |

The four-character suffix is an origin hint, not a unique identifier. True source names, full original extensions, MIME hints, and SHA-256 digests are preserved in the index.

## Container v2 format

The layout is little-endian and has no time or random fields. MIME hints come from a source-controlled signature/extension table, never the host operating system's MIME database, so identical inputs with identical basenames produce byte-identical containers.

| Region | Contents |
|---|---|
| 96-byte header | NEKO v2 magic, version/header size, derived suffix, stream count, offsets and sizes, CRC32C fields |
| Variable index | Two 64-byte fixed records plus UTF-8 original basename, full extension and MIME hint |
| Payload A | Original bytes of the first input |
| Payload B | Original bytes of the second input |
| 40-byte footer | SHA-256 over header + index + both payloads, followed by NKEND002 |

Integrity and safety rules:

- Each payload has an independent SHA-256 digest.
- Header and index have CRC32C checks.
- The footer hashes every preceding container byte.
- Reader validates all offset/size arithmetic, index lengths, section boundaries, stream order, extension derivation, UTF-8 fields and safe extraction names before extraction.
- Copying and verification are chunked; payloads are not loaded into memory as a whole.
- A same-directory temporary file is sealed and fsynced before atomic publication. Existing targets are refused unless overwrite is explicitly requested.
- Input files are never mutated. Empty files and duplicate inputs are supported.
- MIME and compatibility classifications are advisory. Unknown pairs remain valid and are reported as DUAL_INSPECT.

## Reaper language API

The neko namespace is built into the reference interpreter and works in tree-walk and VM execution.

~~~rpr
make packed := neko.pack("cover.jpg", "song.mp3", "hybrid.jpmp")
make verified := neko.verify("hybrid.jpmp")
make report := neko.inspect("hybrid.jpmp")
make recovered := neko.unpack("hybrid.jpmp", "./recovered")
make suffix := neko.combine_extension("cover.jpg", "song.mp3")
~~~

Available members:

| Member | Contract |
|---|---|
| neko.pack(a, b) | Create combined.<2+2> beside input A and return a report |
| neko.pack(a, b, output) | Create the container at an explicit path; the suffix must match the derived suffix |
| neko.pack(a, b, output, overwrite) | Same operation with explicit overwrite policy |
| neko.verify(path) | Validate container, both payload hashes, header/index checks and footer; returns valid: true only on success |
| neko.inspect(path) | Return a full verified report: version, extension, advisory mode, stream names/types/offsets/sizes/digests |
| neko.unpack(path, directory) | Verify and atomically extract the two original payloads plus a manifest |
| neko.unpack(path, directory, overwrite) | Explicitly replace an existing destination directory |
| neko.extension(path) | Return the two-character normalized suffix fragment |
| neko.combine_extension(a, b) | Return the canonical 2+2 suffix derived from two paths |

All path arguments are explicit text values. The runtime exposes no generic filesystem object, shell execution, decoder, or arbitrary plugin loading through the neko namespace.

## Static language and editor integration

- The Reaper type checker recognizes the qualified namespace calls, validates their argument counts and path/flag types, and records file read/write effects for functions that use them.
- The effect analyzer and strict pure policy recognize `neko.pack`, `neko.verify`, `neko.inspect`, and `neko.unpack` as file operations. `neko.extension` and `neko.combine_extension` are pure name-resolution helpers.
- Pygments, Vim, and the browser editor highlight the `neko` namespace.

These declarations describe required effects; they do not grant host filesystem capabilities. Existing runtime and host policy remains responsible for actual access.

## CLI

~~~sh
reaper-neko pack cover.jpg song.mp3 -o hybrid.jpmp
reaper-neko verify hybrid.jpmp
reaper-neko inspect hybrid.jpmp
reaper-neko unpack hybrid.jpmp ./recovered
~~~

The pre-existing extension, combine-extension and compose CLI commands remain available for compatibility.

## Python API

~~~python
from reaper.neko_container import pack_files, verify_file, inspect_file, unpack_file

artifact = pack_files("cover.jpg", "song.mp3", "hybrid.jpmp")
verified = verify_file(artifact.path)
report = inspect_file(artifact.path)
recovered = unpack_file(artifact.path, "./recovered")
~~~

The same API is exported from reaper as neko_pack_files, neko_verify_file, neko_inspect_file, and neko_unpack_file.

## Verification coverage

tests/test_neko_container.py covers naming rules, arbitrary and duplicate input pairs, zero-length payloads, multi-chunk round trips, integrity failures, overwrite policy and output suffix validation. tests/test_neko_runtime.py exercises the built-ins through both interpreter engines. Existing tests/test_neko.py remains the compatibility suite for legacy behavior.

The NEKO v2 pack/verify/unpack data path is currently implemented in the Python reference package/runtime/CLI. The existing C17 NEKO extension-code API remains unchanged, but a separate native C17 API for the v2 container has not yet been wired into CMake. Native MOST syntax and a GUI media player/synchronized playback engine are also not part of this integration.

The container does not imply a media player. A future viewer can use the verified MIME hints and stream index to select a renderer. Until one is present, extraction and inspection remain fully usable.
