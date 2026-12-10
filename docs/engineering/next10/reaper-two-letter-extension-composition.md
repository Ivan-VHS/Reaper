# NEXT-10 — Reaper two-letter semantic source tags

**Primary stream:** Language Engineering (`Ivan-VHS/Reaper`)  
**Goal:** represent semantic role pairs in tagged `.rpr` filenames and deterministically compose two tagged sources without changing grammar ownership.

| # | Stage / outcome | Dependency and evidence gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inspect syntax profiles, module loader, CLI, CMake and task policy | Existing `.rpr` suffix ownership and repository AGENTS/NEXT-10 read | Avoid conflating role tags with syntax modes | High | Verified |
| 2 | Freeze filename and composition invariants | Even-length ASCII chains, ordered concatenation, final `.rpr`, bounded code | Keep maximum chain length explicit | High | Verified |
| 3 | Implement native C17 pair/chain primitives | `ne + ka -> neka`; malformed names and bounds have deterministic status | No parser semantics in native helper | High | Implemented; C unit test passes locally |
| 4 | Implement Python essence assignment and filename API | Marker, injected classifier, rule set, strict tie/no-match failure | Avoid false certainty from lexical heuristics | High | Implemented; 5 helper test groups pass with parser stub |
| 5 | Implement safe tagging and source composition | Preserve bytes/order, canonical parser boundary, atomic destination, source hashes | Concatenation is not IR linking; same-dir requirement protects imports | Medium | Implemented; helper tests pass with parser stub |
| 6 | Integrate native API into the CLI and core target | `--compose-extension` and `--extension-code`; CMake target is linked and tested | Preserve existing command-line behavior | High | Implemented; needs full CMake/CTest |
| 7 | Export Python API and add native/Python regression coverage | Import from `reaper`; test through repository's real parser and CTest | Actual repo parser unavailable in local sandbox | Medium | Implemented; real-parser integration unverified |
| 8 | Document the role-tag contract and limitations | Examples, marker syntax, API, CLI, 2 MB bound and non-linker boundary | Do not market concatenation as full linker | High | Implemented |
| 9 | Run repository CI, full Python suite and CMake/CTest | Clean checkout, supported Python matrix, C17 warning set | Remote CI may be required for complete evidence | Medium | Predicted |
| 10 | Review branch and open a focused PR | One task manifest, focused diff, CI state and branch provenance | Do not merge or claim release without checks | High | Predicted |

## Known / Inferred / Unknown

- **Known:** the final `.rpr` suffix selects the existing Reaper source profile; `ModuleLoader` resolves the final suffix and does not need to reinterpret inner role metadata.
- **Known:** native source uses C17 and CMake targets; the task manifest requires `c` plus the canonical language.
- **Inferred:** source concatenation is a useful first composition artifact when modules share a directory; it is not equivalent to symbol/IR linking.
- **Unknown:** full grammar validation and behavior parity until the helpers run inside the repository's complete Python environment and CI.
- **Unknown:** remote CI outcome and branch protection requirements until the pull request is opened.

## Reforecast note

The local C17 primitive tests passed. The Python helpers' five test groups passed against a deliberately minimal parser stub; this verifies helper behavior but not integration with Reaper's real parser. The next ready stages are full repository/CMake verification, then branch review and PR creation.
