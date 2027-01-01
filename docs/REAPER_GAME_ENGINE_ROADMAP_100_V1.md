# Reaper game-engine integration roadmap — migrated to System Core

**Canonical Reaper architecture:** `.architecture/system-core.v1.json`  
**Owning subsystem:** `game-integration-policy`  
**Compatibility source:** `backend/game_engine_roadmap_100.rpr`  
**Conformance test:** `tests/game_engine_roadmap_100.rpr`

The 0–100 catalog contains 101 records, ENG-000 through ENG-100. They are preserved in the canonical system-core manifest as ten capability-area groups under the dedicated `game-integration-policy` subsystem. Stable IDs, percentage position, title, category, target subsystem key, source owner, maturity, predecessor, acceptance criterion and original display marker are retained.

The numbered range is a stage coordinate, not a completion percentage. Maturity values such as `planned`, `specified`, `delegated`, `partial` and `reference_policy` remain unchanged. A Reaper policy entry is not evidence that a game engine, operating system, renderer, audio path or platform adapter has been implemented.

## Ownership boundary

Reaper owns the language-level integration contract, deterministic policy and stage dependency model. HopeYouRise owns the reusable game-engine runtime. A consuming game such as Potreby owns its game-specific rules and product experience. Pytyliki and platform hosts own only the qualified native mechanisms delegated to them.

The `.rpr` catalog remains as a compatibility surface while its current conformance tests depend on the stable stage API. System Core is the source of subsystem ownership and dependency direction. Future work belongs in the owning module with source and test evidence, not as another independent roadmap.
