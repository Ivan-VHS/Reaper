# Unicode identifiers in Reaper

МОСТ (`.most`) and КА (`.ka`) use one pinned Unicode identifier contract shared by the Python reference frontend and the native C17 lexer.

- The first scalar must belong to Unicode `XID_Start`, or be underscore (`_`).
- Subsequent scalars must belong to `XID_Continue`.
- The accepted ranges are frozen in snapshot `reaper-xid-snapshot-v1`; host locale and Python's runtime Unicode database do not change the language grammar.
- The original identifier spelling is preserved. Reaper does not silently normalize, transliterate, case-fold, stem, or infer spelling variants.
- Emoji, punctuation and combining marks at the first position are not identifier starts. Combining marks are allowed after a valid start when included in `XID_Continue`.
- The legacy C `reaper_lex()` entry point keeps its historical union/permissive UTF-8 behavior for compatibility. Strict routing for `.most` and `.ka` uses the pinned XID rules.

The Python table lives in `reaper/unicode_xid.py`; the matching C17 table and decoder live in `src/unicode_xid_ranges.h`. Run `python tools/validate_most_keywords.py` to verify that both Unicode tables remain identical alongside the МОСТ/КА alias registries.
