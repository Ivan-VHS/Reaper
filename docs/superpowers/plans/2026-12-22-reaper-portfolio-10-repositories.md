# Reaper portfolio: ten-repository inventory

**Date:** 2026-12-22  
**Status:** implementation plan  
**Owner:** Ivan-VHS/Reaper  
**Primary workstream:** Domain & Integration Engineering  
**Primary repository:** Ivan-VHS/Reaper  
**Supporting repositories:** all nine peer repositories, read-only inventory inputs

## Goal

Bring the Reaper-owned portfolio contract and source inventory into agreement with the ten currently connected repositories. The main-branch recursive Git trees were inspected with `truncated=false`; counts use the extension allowlist already declared in `reaper_ecosystem/source_inventory.v1.json`.

## Architecture and boundaries

- Reaper remains the sole owner of the central portfolio contract and cross-repository inventory.
- Peer repositories remain independently owned and independently built.
- Kungen is registered as a karate-curriculum and safe-learning domain with `contract-only` maturity. This records its existing Reaper contract assets without implying that Kungen is a Reaper application or that the handbook is executable.
- Do not copy Reaper source trees, consolidate project implementations, change native ABIs, alter branch protection or merge automatically.
- Preserve each repository's product boundaries: DAK OS and boot, Pytyliki native mechanisms, VentuSample offline audio, OPlague read-only device evidence, Kaskad exact mathematics, Ynifed decision/federation archive, MEMENTO local-first records, SAM fail-closed merge policy, and Kungen karate documentation.

## Current inventory baseline

| Repository | Tracked | Recognized source | Reaper .rpr |
|---|---:|---:|---:|
| Reaper | 4,892 | 3,012 | 1,718 |
| DAK | 5,051 | 2,439 | 546 |
| Pytyliki | 1,709 | 775 | 123 |
| OPlague | 1,207 | 466 | 112 |
| VentuSample | 1,334 | 585 | 110 |
| Kaskad | 954 | 256 | 115 |
| Ynifed | 572 | 262 | 119 |
| MEMENTO | 458 | 179 | 101 |
| SAM | 508 | 231 | 108 |
| Kungen | 534 | 102 | 73 |
| **Total** | **17,219** | **8,307** | **3,125** |

These are tracked-blob extension counts, not counts of reviewed, compiled, migrated or production-ready program units.

## Implementation tasks

1. **Regression first:** update `tests/test_ecosystem_portfolio.py` to require ten repositories and the new source-inventory totals; verify Kungen's row and the per-repository language sums.
2. **Central Reaper contract:** update `reaper_ecosystem/portfolio_v1.rpr` to list all ten projects, enforce the ten-row portfolio, add a read-only repository-presence query and retain each domain's maturity boundary.
3. **Inventory snapshot:** refresh `reaper_ecosystem/source_inventory.v1.json` from the inspected recursive Git trees, add Kungen and update the snapshot date/totals.
4. **Executable fixture:** update `examples/ecosystem_portfolio_smoke.rpr` to assert ten rows, exact totals and Kungen registration.
5. **Thread reconstruction:** add `docs/ECOSYSTEM_RECONSTRUCTION_BACKLOG_V1.md` to consolidate durable requirements by repository and cross-repository initiative, with provenance limits and explicit ownership boundaries.
6. **Review and verification:** inspect the complete diff, run the focused portfolio test and smoke fixture through the reference runtime, then require the repository CI workflow to report the resulting branch/PR checks. Do not merge the PR or weaken branch protection.

## Acceptance criteria

- All ten known repositories appear exactly once in the central Reaper portfolio and JSON inventory.
- The reconstruction backlog separates retained conversation intent from verified implementation and names the owner of every workstream.
- Portfolio and inventory totals agree: 17,219 tracked blobs, 8,307 recognized source files and 3,125 Reaper `.rpr` files.
- Each inventory row's language counts sum to its recognized-source count; the Reaper language count equals the row's Reaper-file count.
- Kungen's maturity remains `contract-only`; its karate-domain ownership and editorial/safety boundaries are retained.
- The reference-runtime smoke fixture checks the ten-repository portfolio and produces its existing pass marker.
- Verification results are reported from fresh CI evidence; unavailable local execution is not described as a pass.

## Explicitly out of scope

- Bulk conversion or copying of all source code to Reaper.
- Removing Python/C/C++/Rust/Go/Swift implementations before differential parity and target evidence.
- Turning Kungen into a software runtime or authoring unsafe training instructions.
- Audio real-time callbacks, driver writes, privileged DAK operations, force-push or immediate GitHub merges.
- Claiming that all prior chat history has been reconstructed verbatim; this change uses the retained conversation context and current repository contracts.
