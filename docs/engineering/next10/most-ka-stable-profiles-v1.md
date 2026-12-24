# МОСТ / KA — NEXT-10 profile stabilization

**Outcome:** stable, separately selectable Russian `.most` and Ukrainian `.ka` surfaces over one Reaper semantic core.

## Known / inferred / unknown

- **Known:** Python already selects `.most` and `.ka`; KA has 22 active aliases (the historical Ukrainian lexical catalogue has 102 entries); МОСТ has 102 registry entries; C17 already stores both alias maps.
- **Known:** the previous runtime/reserved counts conflicted with the parser keyword set and the Python alias map did not contain all manifest entries.
- **Inferred:** legacy C lexer callers need a compatibility entry point while strict profile-aware calls select the source surface.
- **Unknown until CI:** the full native build and every integration consumer on the proposed commit.

## Ten-stage execution horizon

| # | Deliverable | Acceptance gate | State |
|---:|---|---|---|
| 1 | Inspect registries, parser, C lexer, editor grammar and CI | Source-of-truth paths and mismatches recorded | Verified |
| 2 | Freeze the 102 МОСТ aliases and support maturity | Runtime tokens are accepted by reference grammar; remaining entries are reserved | Implemented |
| 3 | Align Python МОСТ and KA profiles with their JSON registries | Exact mappings, extension selection, RU/UK locale and Unicode identifiers | Implemented |
| 4 | Add strict C17 profile and extension routing | `.most`, `.ka`, legacy `.rpr` and cross-profile rejection tests | Implemented |
| 5 | Align editor keyword metadata and feature registries | TextMate words and machine-readable counts match registries | Implemented |
| 6 | Prove profile IR/runtime equivalence | Positive, negative and semantic parity tests | Implemented |
| 7 | Validate both registries against Python and C17 | Validator passes on the proposed tree | Pending CI |
| 8 | Run focused Python and native C17 tests | Profile, lexer and HIR tests pass | Pending CI |
| 9 | Run full `make verify-all` | Full repository verification report passes | Pending CI |
| 10 | Review PR diff and merge after required checks | Clean diff and all required checks green | Pending CI |

## Compatibility and risk

The C `reaper_lex` entry point remains a legacy union for existing callers. New C callers should use `reaper_lex_for_extension` or `reaper_lex_with_profile`. Native C17 compiler support remains a separately gated subset; profile parity does not imply whole-language native backend parity.
