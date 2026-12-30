# Reaper Markdown Corpus v1

This tool builds a lossless Markdown corpus plus an importable Reaper module.

Artifacts:
- markdown_documents.zip: exact original file bytes under documents/<path>, plus the manifest and generated module.
- manifest.json: per-document SHA-256, stable identity, byte/scalar/line counts, and the global Unicode index.
- markdown_corpus.rpr: document catalogue and queryable frequency table for every distinct Unicode letter and combining mark.

## Build and verify the 5,088-document corpus

Run:
    reaper-markdown-corpus build ./markdown-documents ./build/reaper-markdown-corpus
    reaper-markdown-corpus verify ./build/reaper-markdown-corpus

The default is an exact 5,088-document gate. A partial or broadened tree is rejected before artifacts are written. Tests or explicitly scoped corpora may pass --expected-documents N; verification offers --any-count for non-production bundles.

Import the generated file from Reaper:
    import "markdown_corpus.rpr" as corpus
    emit corpus["corpus_summary"]()
    emit corpus["letter_frequency"]("я")
    emit corpus["letter_document_frequency"]("я")
    emit corpus["letter_info"]("я")

## Unicode rules

The index counts Unicode General Category L* letters and M* combining marks as individual scalar values. It is case-sensitive and does not normalize, transliterate, stem, or case-fold. Latin A and Cyrillic А remain separate; decomposed e plus COMBINING DIAERESIS remains two entries. The index counts scalars, not grapheme clusters.

All other content—Markdown syntax, code blocks, punctuation, whitespace and emoji—remains byte-for-byte preserved in the ZIP. Markdown is data only and is never executed as Reaper source.

The scanner rejects invalid UTF-8, symlinked Markdown files/directories, incomplete directory walks, duplicate archive entries and path traversal. The verifier re-reads every archived document, recomputes its SHA-256 and Unicode statistics, and compares the generated .rpr file byte-for-byte. No words are added as reserved keywords; the corpus is exposed through Reaper's normal module loader.
