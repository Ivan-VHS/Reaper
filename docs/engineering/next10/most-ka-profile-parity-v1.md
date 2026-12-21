# МОСТ / КА — план выравнивания профилей Reaper

**Task:** `most-ka-profile-parity-v1`  
**Branch:** `feat/most-ka-profile-parity`  
**Primary workstream:** Language Engineering  
**Outcome:** МОСТ и КА принимают равный набор точных лексических псевдонимов и проходят одинаковые frontend/native/editor checks, сохраняя локальную лексику, локаль и расширения.

## Rolling NEXT-10 forecast

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect the two registries, Python profiles, C17 lexer, tests and editor grammars | Read authoritative source files and current branch head | Remote file APIs expose source but cannot execute local tests | High | Verified |
| 2 | Establish one parity contract and correct real registry counts | JSON manifests agree on canonical token coverage and support maturity; counts are derived from data | Existing docs and validator contain stale counts | High | Verified |
| 3 | Complete МОСТ's Python alias map from its 102-entry manifest | All manifest spellings resolve to their canonical Reaper token | Parser support must not be inferred from lexical registration | High | Ready |
| 4 | Expand КА's exact Ukrainian alias registry to the same canonical token set and maturity classes | 102 unique exact spellings, same canonical token coverage, same 48/54 maturity split | Ukrainian words may collide with identifiers; exact-match behavior remains explicit | Medium | Predicted |
| 5 | Bring both profiles into the native C17 lexer and assert parity | C17 keyword and canonicalization tables match both manifests | Keep byte spans and existing lexer behavior intact | High | Predicted |
| 6 | Bring KA TextMate highlighting to full registry parity | All KA aliases highlighted; canonical operators and types unchanged | TextMate word-boundary behavior for Unicode must be tested in editor | Medium | Predicted |
| 7 | Add automated profile parity and regression coverage | Python tests and native C tests cover complete registries and equal IR for shared constructs | Full parser support remains bounded by current Reaper grammar | High | Predicted |
| 8 | Repair validator and wire parity validation into existing verification | Validator checks registry, Python, C17 and TextMate sources; CI/verify script runs it | Existing validator assumes obsolete counts and a stale C formatting pattern | High | Predicted |
| 9 | Refresh profile specifications and examples | Both docs report current counts and identical capability boundaries | Documentation must not overclaim runtime/backend support | High | Predicted |
| 10 | Review complete diff and run available checks | Unit/native checks pass or blockers are explicitly recorded; no unverified parity claim | GitHub connector may not expose execution or CI dispatch | Medium | Predicted |

## Known / Inferred / Unknown

**Known**
- Canonical repository is `Ivan-VHS/Reaper`; default branch is protected.
- `language/most_keyword_aliases.json` contains 102 exact spellings: 48 marked `runtime`, 54 marked `lexical_reserved`.
- The current Python МОСТ map contains only 54 spellings; KA has 29.
- The native C17 lexer already carries a complete 102-entry Russian alias table and a 29-entry Ukrainian alias table.
- The VS Code KA grammar contains only the short Ukrainian vocabulary.

**Inferred**
- The manifest's support state is the correct maturity contract to preserve for both surfaces.
- A one-for-one 102-entry Ukrainian mapping is preferable to silent transliteration or morphological guessing.

**Unknown**
- Whether the connected GitHub interface permits running CI jobs or only reading repository state and writing commits.
- Whether every 48 runtime-marked alias has an independent parser fixture; current tests verify selected constructs and lexical behavior.

## Scope boundaries

- Keep one Reaper parser, AST, semantic core, type system, IR and runtime.
- Keep Russian source words in МОСТ and Ukrainian source words in КА.
- Preserve `.most` and `.ka`; do not collapse file extensions or rewrite users' source.
- Exact spellings only: no stemming, inflection guessing, transliteration, or synonym inference.
- Reserved aliases remain lexer/editor support only until grammar and runtime tests prove more.
- Do not claim native compiler parity from lexer coverage alone.
