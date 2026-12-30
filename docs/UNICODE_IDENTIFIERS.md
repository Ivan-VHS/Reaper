# Unicode identifiers in Reaper

**Unicode snapshot:** \`reaper-xid-snapshot-v1\`  
**Canonical grammar:** Reaper core v1; source spelling and semantics remain shared.

Reaper accepts Unicode identifiers only when the source profile explicitly enables them:

- \`.rpr\` remains ASCII-first for identifiers and keywords.
- \`.rpru\` selects the opt-in \`reaper-unicode\` profile: canonical Reaper keywords with Unicode identifiers.
- МОСТ (\`.most\`) and КА (\`.ka\`) retain their existing explicit Unicode identifier and exact keyword-alias profiles.

The identifier rule is identical across the Unicode-enabled reference profiles:

- The first scalar must belong to Unicode \`XID_Start\`, or be underscore (\`_\`).
- Subsequent scalars must belong to \`XID_Continue\`.
- The accepted ranges are frozen in \`reaper-xid-snapshot-v1\`; host locale and Python's runtime Unicode database do not change the language grammar.
- The original identifier spelling is preserved. Reaper does not silently normalize, transliterate, case-fold, stem, or infer spelling variants.
- Emoji, punctuation and combining marks at the first position are not identifier starts. Combining marks are allowed after a valid start when included in \`XID_Continue\`.

The \`.rpru\` profile changes identifier acceptance only. It does not add translated keywords, new operators, a new AST, or different runtime semantics. Its reference parser and Python execution paths share the canonical Reaper grammar. Native C17 lexer/parser and native AOT support for \`.rpru\` remain unclaimed until they pass the same strict profile and conformance gates.

The Python table lives in \`reaper/unicode_xid.py\`; the matching C17 table and decoder live in \`src/unicode_xid_ranges.h\`. Run \`python tools/validate_most_keywords.py\` to verify the existing МОСТ/КА alias tables. Run \`python tools/validate_markdown_unicode_profile.py\` to verify every unique XID character used by tracked Markdown documents against the \`.rpru\` lexer.
