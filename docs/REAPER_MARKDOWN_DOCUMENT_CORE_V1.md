# Reaper Markdown Document Core v1

**Status:** C17 source implementation in this branch; CI verification pending.  
**Owner:** Reaper language and BUA native library.  
**Source API:** include/reaper/markdown.h.  
**Implementation:** src/markdown.c.  
**Reaper FFI adapter:** src/markdown_ffi.c and reaper/stdlib/markdown.rpr.

## 1. Purpose

Reaper needs a lossless document surface for programs, editors, indexing tools
and build pipelines without pretending that prose is executable source code.

The core accepts one UTF-8 document, validates it, counts Unicode scalar values
and physical lines, then scans source-ordered structural blocks. Each block
stores byte-accurate start/end offsets and one-based line positions. The original
document remains borrowed and read-only; no normalization, case folding,
rewriting, HTML conversion or lossy re-encoding occurs.

## 2. Preservation contract

- Every original UTF-8 byte, including punctuation, spaces and Markdown markers.
- Unicode scalar sequences exactly as supplied; no NFC/NFD or Cyrillic folding.
- LF, CRLF and CR line endings.
- Source spans for headings, paragraphs, lists, quotes, tables, fenced code,
  reference definitions, HTML starts and thematic breaks.
- Fenced code as one block, so headings inside examples are not headings.

The character metric is a Unicode code-point count. It is not a grapheme
cluster count, terminal-cell count or font-rendered width.

## 3. Bounds and errors

- Maximum document size: 64 MiB.
- Maximum blocks counted by the scalar FFI adapter: 1,048,576.
- Invalid UTF-8 is rejected at the first invalid byte.
- Embedded NUL is rejected because the public FFI uses NUL-terminated strings.
- Empty documents are valid and contain zero code points, lines and blocks.
- Block copies require enough space for the complete byte span plus NUL.
- The scanner does not allocate memory and does not take ownership of source.

## 4. Source API

reaper_markdown_open validates and creates a borrowed read-only document view.
reaper_markdown_next advances through source-ordered blocks and returns
REAPER_MARKDOWN_END at normal exhaustion. reaper_markdown_copy_block copies an
exact source slice when the supplied output capacity is sufficient.

This is a deterministic structural subset, not a claim of full CommonMark/GFM
conformance, a renderer, a syntax highlighter or a document rewriter. Constructs
not recognized by the scanner remain present in paragraph source spans.

## 5. Reaper integration

The static reaper_markdown library is linked into reaper_core and the
consumer-facing reaper_bua aggregate. The reaper_markdown_ffi shared library
exports a versioned scalar ABI for Reaper's existing opt-in ffi_open / ffi_bind
interface.

The standard-library wrappers live in reaper/stdlib/markdown.rpr. They do not
load a native library at import time: the caller supplies an already-open
handle. The runtime must be launched with --allow-native-ffi.

## 6. Corpus policy and verified inventory

Markdown remains canonical human-authored documentation and source material.
It is not converted wholesale into .rpr programs: headings and prose are data,
not executable instructions. The Document Core makes the source available to
Reaper without rewriting canonical files.

At the inspected revision, the Ivan-VHS/Reaper main tree contains 1,226
tracked .md files and no .mdx files. The requested 5,088-document source set is
not present in that tree snapshot. A larger corpus must be supplied or
identified by repository/branch before it can be verified and indexed.

## 7. Verification

Native tests cover byte-contiguous spans and exact copied slices, Unicode
code-point accounting, CRLF/LF, empty documents, malformed UTF-8, embedded NUL,
copy-capacity failures, headings, blank lines, fenced code, lists, tables,
thematic breaks and the scalar FFI contract.

This branch does not claim full CommonMark conformance or a successful full
repository build until its CI results are available.
