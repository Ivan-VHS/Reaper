# Portfolio Application Modularization Standard v1

**Task:** `2027-01-01-application-modularization`  
**Coordinator:** Reaper portfolio control  
**Scope:** all 13 repositories registered in `portfolio-work-order.json`  
**Current phase:** inventory and canonical target mapping

## Product rule

The user keeps complete, coherent applications. Internal functions that are currently scattered across scripts, windows, sub-apps, helpers, duplicate services or parallel implementations are consolidated behind a small set of cohesive, owned modules.

This is not a reduction of user-facing capability. It is a reduction of duplicated internal authority and fragmented implementation. A large product may contain many modules; users should not have to assemble the product from tiny tools.

## Non-negotiable preservation

- Keep every existing supported user workflow available during migration.
- Preserve canonical API/ABI contracts, stable identifiers, schemas, serialized formats and integration boundaries.
- Preserve domain data, project files, media, assets, user settings, preferences, bookmarks, saved state, receipts and project history.
- Treat Git history and provenance as immutable evidence. Data conversion must be explicit, versioned, reversible and backed up.
- Do not silently change product ownership, privilege boundaries, real-time constraints or offline/local-first guarantees.
- A compatibility alias is a temporary route to the canonical implementation, not a second implementation.

## Canonical module model

Every manifest names one product boundary, its user-visible application surfaces, canonical entry points, internal modules, owned data, public contracts and implementation roots.

Each capability has one authoritative owner. Other modules use its public contract; they do not copy its data model, policy or implementation. UI surfaces, CLI commands, editors, service adapters and integrations are clients of the same canonical module APIs.

For operating-system/product families, related products remain separate where their lifecycle and target devices differ. In DAK, desktop DAK OS/Mora and mobile DAK Anthem remain independent OS products with only explicitly shared platform contracts. HopeYouRise remains a reusable game engine; consuming games remain separate applications.

## Compatibility and migration sequence

1. **Inventory and map:** enumerate current entry points, modules, callers, data stores, schemas, settings, serialized formats, generated files and historical records. Record the actual canonical source; do not guess at aliases.
2. **Consolidate module ownership:** choose one canonical implementation for each responsibility. Move behavior behind the module API without changing observable semantics.
3. **Add compatibility facades:** old names, command paths, import routes and serialized readers delegate to the canonical module. They must not fork behavior or create a second state store.
4. **Migrate callers and records:** update internal callers in controlled batches. Add versioned, idempotent, reversible data migrations. Keep the legacy read/entry route available until consumers have moved.
5. **Prove parity:** compare old and new behavior across normal, boundary, failure, restart/recovery, persistence and determinism cases. Verify API/ABI compatibility and project-history integrity.
6. **Retire legacy:** remove old implementation files, duplicate modules, stale launchers, redundant build targets and temporary facades only after the cleanup gate below passes.

## Final legacy-cleanup gate

A legacy path may be physically removed only when all applicable conditions are evidenced:

- A repository-wide caller/dependency search finds no active internal callers; generated references and dynamic/plugin entry points are also accounted for.
- Every known external consumer is migrated or covered by a published deprecation window and successor contract.
- Parity and regression tests pass for the replaced behavior, including failure and recovery paths.
- Canonical API/ABI, data, settings, project files and historical records are preserved and validated after migration.
- Rollback/recovery is tested; backup and migration receipts identify source and destination revisions.
- Documentation, examples, build graph, CI, packaging and release metadata no longer depend on the old path.
- The removal is recorded in the migration ledger with the deleted paths, successor module and verification evidence.

**Cleanup means deleting obsolete implementations and duplicate mechanisms, not deleting user data, historical evidence or supported product capabilities.** If a gate is incomplete, the old code remains behind the compatibility facade.

## Repository-specific module maps

Each repository carries its own `config/application-modules.v1.json` and `docs/APPLICATION_MODULARIZATION_V1.md`. They must be role-specific, not copied boilerplate. The JSON shape is defined by the canonical schema at [application-modules.v1.schema.json](https://github.com/Ivan-VHS/Reaper/blob/main/schemas/application-modules.v1.schema.json).

The portfolio work order remains the canonical 13-repository tracker. Every local `.portfolio/task.json` must name real deliverables; its prior value is retained under `.portfolio/history/` before being replaced.

## Completion semantics

An installed module map means the target boundaries and preservation gates have been recorded. It does **not** claim that source files have already been moved, all aliases have been discovered, parity has passed or legacy code has been deleted. Those are later migration phases and require separate verification evidence.

## Existing portfolio-record path compatibility

Some repositories have an older required local record at `config/.portfolio/task.json` in addition to the canonical portfolio record at `.portfolio/task.json`. Where that path exists, it is explicitly listed in the repository manifest as an active compatibility alias, its previous contents are archived under `config/.portfolio/history/`, and the current task data is mirrored so existing CI remains functional. Repositories without the old path (including Reaper) do not receive a fabricated alias. Retire this path only after every repository-local workflow and consumer reads the canonical root path and required checks prove the old path has no callers.
