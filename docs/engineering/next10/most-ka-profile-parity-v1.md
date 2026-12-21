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
| 3 | Complete МОСТ's Python alias map from its 102-entry manifest | All manifest spellings resolve to their canonical Reaper token; checked against the manifest | Parser support must not be inferred from lexical registration | High | Verified |
| 4 | Expand КА's exact Ukrainian alias registry to the same canonical token set and maturity classes | 102 unique exact spellings, same canonical token coverage, same 48/54 maturity split; static parity check passed | Ukrainian words may collide with identifiers; exact-match behavior remains explicit | Medium | Verified |
| 5 | Bring both profiles into the native C17 lexer and assert parity | C17 keyword and canonicalization tables match both manifests; static table check passed | Keep byte spans and existing lexer behavior intact | High | Verified |
| 6 | Bring KA TextMate highlighting to full registry parity | All KA aliases occur in the TextMate keyword expression; editor rendering still awaits CI/editor validation | TextMate word-boundary behavior for Unicode must be tested in editor | Medium | In progress |
| 7 | Add automated profile parity and regression coverage | Python tests and native C tests cover complete registries and equal IR for shared constructs; execution pending | Full parser support remains bounded by current Reaper grammar | High | In progress |
| 8 | Repair validator and wire parity validation into existing verification | Validator checks both registries, Python maps, C17 tables, and both TextMate grammars; verify script invokes it | Local/CI execution remains the final gate | High | In progress |
| 9 | Refresh profile specifications and examples | Both docs report current counts and identical capability boundaries; reviewed on branch | Documentation must not overclaim runtime/backend support | High | Verified |
| 10 | Review complete diff and run available checks | Static cross-file parity checks pass; full unit/native CI must pass before merge | GitHub connector does not execute local commands directly | Medium | In progress |

## Known / Inferred / Unknown

**Known**
- Canonical repository is `Ivan-VHS/Reaper`; default branch is protected.
- `language/most_keyword_aliases.json` contains 102 exact spellings: 48 marked `runtime`, 54 marked `lexical_reserved`.
- Python now contains 102 exact aliases in each profile, with the same canonical token and maturity sequence.
- The native C17 lexer contains 102 Russian and 102 Ukrainian mappings, and its keyword table includes both sets.
- VS Code KA highlighting now lists all 102 Ukrainian spellings.

**Inferred**
- The manifest's support state is the correct maturity contract to preserve for both surfaces.
- A one-for-one 102-entry Ukrainian mapping is preferable to silent transliteration or morphological guessing.

**Unknown**
- Whether GitHub Actions will pass on the resulting branch; source-level checks are not a substitute for executing the suite.
- Whether every 48 runtime-marked alias has an independent parser fixture; current tests verify the paired canonical surface and selected executable constructs.

## Scope boundaries

- Keep one Reaper parser, AST, semantic core, type system, IR and runtime.
- Keep Russian source words in МОСТ and Ukrainian source words in КА.
- Preserve `.most` and `.ka`; do not collapse file extensions or rewrite users' source.
- Exact spellings only: no stemming, inflection guessing, transliteration, or synonym inference.
- Reserved aliases remain lexer/editor support only until grammar and runtime tests prove more.
- Do not claim native compiler parity from lexer coverage alone.
